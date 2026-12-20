// 成员5：行程构建实现
#include "ScheduleBuilder.h"
#include "PlanValidator.h"
#include "GroupTimeCoordinator.h"
#include "Travel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace weekend {
namespace {

constexpr int kMealStayMinutes = 60;
constexpr int kMinimumStayMinutes = 20;
constexpr std::size_t kCategoryCount =
    static_cast<std::size_t>(POICategory::Other) + 1;


struct StyleSettings {
    int stayAdjustment;
    int bufferPercent;
    int maxBuffer;
    double coverageWeight;
    double interestWeight;
    double travelWeight;
    double varietyWeight;
    double fairnessWeight;
};

std::optional<StyleSettings> settingsFor(PlanStyle style)
{
    switch (style) {
    case PlanStyle::Relaxed:
        return StyleSettings{10, 10, 30, .15, .20, .35, .10, .20};
    case PlanStyle::Balanced:
        return StyleSettings{0, 7, 20, .20, .25, .20, .15, .20};
    case PlanStyle::Explorer:
        return StyleSettings{-10, 4, 12, .25, .25, .10, .25, .15};
    }
    return std::nullopt;
}

int defaultStay(POICategory category)
{
    switch (category) {
    case POICategory::Restaurant: return 60;
    case POICategory::Cafe: return 45;
    case POICategory::Bookstore: return 40;
    case POICategory::Shopping: return 60;
    case POICategory::Park: return 60;
    case POICategory::Museum: return 75;
    case POICategory::HistoricSite: return 30;
    default: return 45;
    }
}

bool buildTimeTable(const RouteDraft& route, const CandidateIndex& byId,
                    const StyleSettings& style, int latest, Plan& plan)
{
    int current = plan.startMinute;
    for (const RouteStop& stop : route.stops) {
        const auto category = byId.at(stop.poiId)->poi.category;
        const int stay = stop.type == StopType::Meal ? kMealStayMinutes
            : std::max(kMinimumStayMinutes, defaultStay(category) + style.stayAdjustment);
        const int travel = stop.travelMinutesFromPrevious;
        if (travel + stay > latest - current) {
            return false;
        }

        PlanStop scheduled;
        scheduled.poiId = stop.poiId;
        scheduled.type = stop.type;
        scheduled.arrivalMinute = current + travel;
        scheduled.departureMinute = scheduled.arrivalMinute + stay;
        scheduled.stayMinutes = stay;
        scheduled.travelMinutesFromPrevious = travel;
        scheduled.distanceFromPreviousMeters = stop.distanceFromPreviousMeters;
        plan.stops.push_back(scheduled);

        current = scheduled.departureMinute;
        plan.totalTravelMinutes += travel;
        plan.totalStayMinutes += stay;
    }

    // 机动时间随共同可用时长变化。行程接近上限时只保留实际有的余量。
    const int desiredBuffer = std::min(style.maxBuffer,
        (latest - plan.startMinute) * style.bufferPercent / 100);
    plan.bufferMinutes = std::min(desiredBuffer, latest - current);
    plan.endMinute = current + plan.bufferMinutes;
    plan.totalDurationMinutes = plan.totalTravelMinutes + plan.totalStayMinutes
        + plan.bufferMinutes;
    return true;
}

double percent(double value)
{
    return std::isfinite(value) ? std::clamp(value, 0.0, 100.0) : 0.0;
}

bool matchesInterest(InterestType interest, POICategory category)
{
    switch (interest) {
    case InterestType::Food: return category == POICategory::Restaurant;
    case InterestType::CafeBookstore:
        return category == POICategory::Cafe || category == POICategory::Bookstore;
    case InterestType::Citywalk:
        return category == POICategory::HistoricSite || category == POICategory::ScenicSpot
            || category == POICategory::Park;
    case InterestType::Shopping: return category == POICategory::Shopping;
    case InterestType::Nature:
        return category == POICategory::Park || category == POICategory::ScenicSpot;
    case InterestType::Culture:
        return category == POICategory::Museum || category == POICategory::HistoricSite;
    case InterestType::Entertainment: return category == POICategory::Entertainment;
    }
    return false;
}

using CategoryScores = std::array<double, kCategoryCount>;

double meanCategoryScore(const CategoryScores& scores)
{
    double sum = 0;
    int count = 0;
    for (const double score : scores) {
        if (score >= 0) {
            sum += score;
            ++count;
        }
    }
    return count == 0 ? 0.0 : sum / count;
}

double memberScore(const Candidate& candidate, const MemberId& memberId)
{
    for (const MemberPreferenceScore& entry : candidate.memberScores) {
        if (entry.memberId == memberId) {
            return percent(entry.score);
        }
    }
    // 若推荐模块尚未提供个人分，使用其地点综合分作为默认值。
    return percent(candidate.interestScore);
}

int distanceFromWindow(int minute, int start, int end)
{
    return std::max({0, start - minute, minute - end});
}

void scorePlan(const UserRequest& request, const CandidateIndex& byId,
               const StyleSettings& style, Plan& plan)
{
    std::unordered_set<InterestType> selected(request.sharedInterests.begin(),
                                             request.sharedInterests.end());
    for (const MemberRequest& member : request.members) {
        selected.insert(member.interests.begin(), member.interests.end());
    }
    std::unordered_set<InterestType> covered;
    CategoryScores categoryScores;
    categoryScores.fill(-1.0);
    std::vector<CategoryScores> personalScores(request.members.size(), categoryScores);
    std::size_t activityCount = 0;
    std::unordered_set<POICategory> activityCategories;
    int mealDistance = 0;
    for (const PlanStop& stop : plan.stops) {
        const Candidate& candidate = *byId.at(stop.poiId);
        const POICategory category = candidate.poi.category;
        const auto index = static_cast<std::size_t>(category);
        categoryScores[index] = std::max(categoryScores[index], percent(candidate.interestScore));
        for (std::size_t i = 0; i < request.members.size(); ++i) {
            double& score = personalScores[i][index];
            score = std::max(score, memberScore(candidate, request.members[i].memberId));
        }
        for (const InterestType interest : selected) {
            if (matchesInterest(interest, category)) {
                covered.insert(interest);
            }
        }
        if (stop.type == StopType::Activity) {
            ++activityCount;
            activityCategories.insert(category);
        } else {
            const int midpoint = stop.arrivalMinute + stop.stayMinutes / 2;
            const int lunch = distanceFromWindow(midpoint, 11 * 60 + 30, 13 * 60 + 30);
            const int dinner = distanceFromWindow(midpoint, 17 * 60 + 30, 19 * 60 + 30);
            mealDistance = std::min(lunch, dinner);
            plan.explanations.push_back(lunch <= dinner ? "本方案安排午餐。" : "本方案安排晚餐。");
        }
    }

    // 同类别只取最高分，重复安排同类地点不会累加满意度。
    double totalSatisfaction = 0.0;
    double minimumSatisfaction = 100.0;
    int longestCommute = 0;
    for (std::size_t i = 0; i < request.members.size(); ++i) {
        MemberEvaluation& evaluation = plan.memberEvaluations[i];
        evaluation.satisfactionScore = meanCategoryScore(personalScores[i]);
        totalSatisfaction += evaluation.satisfactionScore;
        minimumSatisfaction = std::min(minimumSatisfaction, evaluation.satisfactionScore);
        longestCommute = std::max(longestCommute,
            evaluation.estimatedOutboundMinutes + evaluation.estimatedReturnMinutes);
    }

    const double coverage = selected.empty() ? 50.0 : 100.0 * covered.size() / selected.size();
    const double interest = meanCategoryScore(categoryScores);
    const double travel = 100.0 * plan.totalStayMinutes
        / (plan.totalStayMinutes + plan.totalTravelMinutes);
    const double variety = percent((activityCount + activityCategories.size()) * 12.5);
    const double commuteScore = percent(100.0 - longestCommute * (100.0 / 120.0));
    const double fairness = .40 * (totalSatisfaction / request.members.size())
        + .35 * minimumSatisfaction + .25 * commuteScore;
    // 偏离常规就餐时段仅扣分，不作为拒绝路线的条件。
    const double mealPenalty = std::min(10.0, mealDistance / 9.0);
    plan.totalScore = percent(style.coverageWeight * coverage
        + style.interestWeight * interest + style.travelWeight * travel
        + style.varietyWeight * variety + style.fairnessWeight * fairness - mealPenalty);

    if (!selected.empty()) {
        plan.explanations.push_back("覆盖 " + std::to_string(covered.size()) + "/"
            + std::to_string(selected.size()) + " 项已选兴趣。");
    }
    plan.explanations.push_back("站点之间预计移动 " + std::to_string(plan.totalTravelMinutes)
        + " 分钟，预留 " + std::to_string(plan.bufferMinutes) + " 分钟机动时间。");
    if (mealDistance > 0) {
        plan.explanations.push_back("预计就餐时段偏离常规午餐或晚餐时间。");
    }
}

} // namespace

std::optional<Plan> evaluateRoute(const UserRequest& request,
                                  const std::vector<Candidate>& candidates,
                                  const RouteDraft& route, PlanStyle style)
{
    const auto settings = settingsFor(style);
    if (!settings || !validateRequest(request).empty()) {
        return std::nullopt;
    }

    CandidateIndex byId;
    byId.reserve(candidates.size());
    for (const Candidate& candidate : candidates) {
        byId.emplace(candidate.poi.id, &candidate);
    }
    if (!routeError(request, route, byId).empty()) {
        return std::nullopt;
    }

    Plan plan;
    plan.style = style;
    const GeoPoint& first = byId.at(route.stops.front().poiId)->poi.location;
    const GeoPoint& last = byId.at(route.stops.back().poiId)->poi.location;
    const auto latest = setCommonWindow(request, first, last, plan);
    if (!latest || !buildTimeTable(route, byId, *settings, *latest, plan)) {
        return std::nullopt;
    }

    scorePlan(request, byId, *settings, plan);
    plan.feasible = true;
    return plan;
}

} // namespace weekend

