// 成员5：应用主控实现
#include "App.h"
#include "Recommendation.h"
#include "RouteOptimizer.h"
#include "ScheduleBuilder.h"

#include <array>
#include <algorithm>
#include <cmath>
#include <optional>
#include <set>
#include <utility>

namespace weekend {

namespace {

// ==========================================
// 1. 收集空间检索中心
// ==========================================

std::vector<GeoPoint> getSearchCenters(
    const UserRequest& request,
    const POIRepository& repository
) {
    std::vector<GeoPoint> centers;
    GeoPoint center{};
    // 各成员出发位置
    for (const auto& member : request.members) {
        centers.push_back(member.startLocation);
        center.latitude +=
            member.startLocation.latitude;
        center.longitude +=
            member.startLocation.longitude;
    }
    // 多人成员的地理中心
    if (!request.members.empty()) {
        center.latitude /=
            request.members.size();
        center.longitude /=
            request.members.size();
        centers.push_back(center);
    }
    // 必去地点也作为检索中心
    for (const auto& id : request.mandatoryPOIIds) {
        const POI* poi = repository.findById(id);
        if (poi != nullptr) {
            centers.push_back(poi->location);
        }
    }
    return centers;
}

// ==========================================
// 2. 收集候选地点
// ==========================================

std::vector<POI> collectCandidatePOIs(
    const UserRequest& request,
    const POIRepository& repository,
    const AvlSpatialIndex& spatialIndex,
    double radiusMeters
) {
    // 用于去重
    std::set<POIId> candidateIds;
    std::set<POIId> excludedIds(
        request.excludedPOIIds.begin(),
        request.excludedPOIIds.end()
    );
    auto centers = getSearchCenters(
        request,
        repository
    );
    // 调用成员2的 AVL 空间检索
    if (request.allowDiscovery) for (const auto& center : centers) {
        auto ids = spatialIndex.searchNearby(
            center,
            radiusMeters
        );
        candidateIds.insert(
            ids.begin(),
            ids.end()
        );
    }
    // 必去地点即使不在检索范围内，
    // 也必须加入候选集合
    for (const auto& id : request.mandatoryPOIIds) {
        candidateIds.insert(id);
    }
    // 个人希望去的地点作为额外候选
    for (const auto& member : request.members) {
        for (const auto& id : member.preferredPOIIds) {
            candidateIds.insert(id);
        }
    }
    std::vector<POI> candidates;
    for (const auto& id : candidateIds) {
        if (excludedIds.count(id)) {
            continue;
        }
        // 调用成员1的哈希查找
        const POI* poi = repository.findById(id);
        if (poi != nullptr) {
            candidates.push_back(*poi);
        }
    }
    return candidates;
}

// ==========================================
// 3. 方案类型转换为数组下标
// ==========================================

int styleIndex(PlanStyle style) {
    switch (style) {
        case PlanStyle::Relaxed:
            return 0;
        case PlanStyle::Balanced:
            return 1;
        case PlanStyle::Explorer:
            return 2;
    }
    return -1;
}

} // 匿名命名空间

// ==========================================
// 4. 系统统一规划入口
// ==========================================

PlanResult runPlanning(
    const UserRequest& request,
    const POIRepository& repository,
    const AvlSpatialIndex& spatialIndex
) {
    PlanResult result;
    // --------------------------------------
    // Step 1：用户需求合法性检查
    // --------------------------------------
    auto errors = validateRequest(request);
    if (!errors.empty()) {
        result.warnings = errors;
        return result;
    }
    // 检查必去地点是否真实存在
    for (const auto& id : request.mandatoryPOIIds) {
        if (repository.findById(id) == nullptr) {
            result.warnings.push_back(
                "必去地点不存在：" + id
            );
            return result;
        }
    }
    // --------------------------------------
    // Step 2：设置初始搜索范围
    // --------------------------------------
    // V1采用逐步扩大范围的方式
    const std::vector<double> radii = {
        3000.0,
        6000.0,
        12000.0
    };
    const int topKPerCategory = 8;
    // 分别保存三种风格下找到的最好方案
    std::array<std::optional<Plan>, 3> bestPlans;
    std::vector<std::string> lastWarnings;
    // --------------------------------------
    // Step 3：检索与规划
    // --------------------------------------
    for (double radius : radii) {
        // 成员1 + 成员2
        auto nearbyPOIs = collectCandidatePOIs(
            request,
            repository,
            spatialIndex,
            radius
        );
        if (nearbyPOIs.empty()) {
            continue;
        }
        // 成员3：兴趣评价与Top-K筛选
        auto candidates = rankCandidates(
            request,
            nearbyPOIs,
            topKPerCategory
        );
        if (candidates.empty()) {
            continue;
        }
        // ----------------------------------
        // 成员5：提供路线评价函数
        // ----------------------------------
        RouteEvaluator evaluator =
            [&request, &candidates](
                const RouteDraft& route,
                PlanStyle style
            ) -> std::optional<Plan> {
                return evaluateRoute(
                    request,
                    candidates,
                    route,
                    style
                );
            };
        // ----------------------------------
        // 成员4：路线生成与优化
        // 内部反复调用成员5的评价函数
        // ----------------------------------
        PlanResult trial = generatePlans(
            request,
            candidates,
            evaluator
        );
        lastWarnings = trial.warnings;
        // 保存各风格的最优已找到方案
        for (auto& plan : trial.plans) {
            if (!plan.feasible || plan.stops.empty() || !std::isfinite(plan.totalScore)) {
                continue;
            }
            int index = styleIndex(plan.style);
            if (index < 0) {
                continue;
            }
            if (!bestPlans[index].has_value() ||
                plan.totalScore >
                bestPlans[index]->totalScore) {
                bestPlans[index] = std::move(plan);
            }
        }
        // 已找到三种风格的可行方案
        // V1停止扩大空间范围
        if (bestPlans[0].has_value() &&
            bestPlans[1].has_value() &&
            bestPlans[2].has_value()) {
            break;
        }
    }
    // --------------------------------------
    // Step 4：整理最终结果
    // --------------------------------------
    for (const auto& plan : bestPlans) {
        if (plan.has_value()) {
            result.plans.push_back(*plan);
        }
    }
    result.success = !result.plans.empty();
    if (!result.success) {
        result.warnings = lastWarnings;
        result.warnings.push_back(
            "当前搜索范围和计算限制下，"
            "未找到满足全部约束的行程。"
            "请尝试调整时间、必去地点或活动需求。"
        );
    } else if (result.plans.size() < 3) {
        result.warnings.push_back(
            "当前条件下仅找到部分风格的可行方案。"
        );
    }
    return result;
}

} // namespace weekend
