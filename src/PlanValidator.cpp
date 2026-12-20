// 成员5：输入和路线统一校验
#include "PlanValidator.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <unordered_set>
namespace weekend {
namespace {
constexpr int kMinutesPerDay = 1440;
constexpr std::size_t kCategoryCount = static_cast<std::size_t>(POICategory::Other) + 1;
bool validWindow(int start, int end)
{
    return 0 <= start && start < end && end <= kMinutesPerDay;
}

bool validPoint(const GeoPoint& point)
{
    return std::isfinite(point.latitude) && std::isfinite(point.longitude)
        && std::abs(point.latitude) <= 90.0
        && std::abs(point.longitude) <= 180.0;
}

bool validDate(const std::string& date)
{
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    for (std::size_t i = 0; i < date.size(); ++i) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) {
            return false;
        }
    }
    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    if (year == 0 || month < 1 || month > 12) {
        return false;
    }
    constexpr std::array<int, 12> days{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    const int maxDay = days[month - 1] + (month == 2 && leap ? 1 : 0);
    return day >= 1 && day <= maxDay;
}

bool validMealTiming(MealTiming timing)
{
    switch (timing) {
    case MealTiming::None:
    case MealTiming::First:
    case MealTiming::Middle:
    case MealTiming::Last:
    case MealTiming::Flexible:
        return true;
    }
    return false;
}

bool mealPositionAllowed(MealTiming timing, std::optional<std::size_t> position,
                         std::size_t count)
{
    if (!position) {
        return timing == MealTiming::None;
    }
    switch (timing) {
    case MealTiming::First: return *position == 0;
    case MealTiming::Middle: return *position > 0 && *position + 1 < count;
    case MealTiming::Last: return *position + 1 == count;
    case MealTiming::Flexible: return true;
    case MealTiming::None: return false;
    }
    return false;
}

bool validRoute(const UserRequest& request, const RouteDraft& route,
                const CandidateIndex& byId)
{
    if (route.stops.empty()) {
        return false;
    }
    const std::unordered_set<POIId> excluded(
        request.excludedPOIIds.begin(), request.excludedPOIIds.end());
    std::unordered_set<POIId> visited;
    std::optional<std::size_t> meal;
    for (std::size_t i = 0; i < route.stops.size(); ++i) {
        const RouteStop& stop = route.stops[i];
        const auto found = byId.find(stop.poiId);
        if (found == byId.end() || excluded.count(stop.poiId) != 0
            || !visited.insert(stop.poiId).second
            || stop.travelMinutesFromPrevious < 0
            || stop.travelMinutesFromPrevious > kMinutesPerDay
            || !std::isfinite(stop.distanceFromPreviousMeters)
            || stop.distanceFromPreviousMeters < 0.0) {
            return false;
        }
        const auto category = static_cast<std::size_t>(found->second->poi.category);
        if (category >= kCategoryCount || !validPoint(found->second->poi.location)) {
            return false;
        }
        if (i == 0 && (stop.travelMinutesFromPrevious != 0
                       || stop.distanceFromPreviousMeters != 0.0)) {
            return false;
        }
        if (stop.type == StopType::Meal) {
            if (meal || found->second->poi.category != POICategory::Restaurant) {
                return false;
            }
            meal = i;
        } else if (stop.type != StopType::Activity) {
            return false;
        }
    }
    for (const POIId& id : request.mandatoryPOIIds) {
        if (visited.count(id) == 0) {
            return false;
        }
    }
    return mealPositionAllowed(request.mealTiming, meal, route.stops.size());
}

} // namespace
std::vector<std::string> validateRequest(const UserRequest& request)
{
    std::vector<std::string> errors;
    const auto count = request.members.size();
    switch (request.mode) {
    case RequestMode::Single:
        if (count != 1) errors.push_back("单人模式需要恰好一名成员。");
        break;
    case RequestMode::Group:
        if (count < 2) errors.push_back("多人模式至少需要两名成员。");
        break;
    default:
        errors.push_back("无法识别使用模式。");
    }
    if (!validDate(request.activityDate)) {
        errors.push_back("活动日期必须是有效的 YYYY-MM-DD 日期。");
    }
    const bool validCommon = validWindow(request.windowStartMinute, request.windowEndMinute);
    if (!validCommon) {
        errors.push_back("共同活动时间必须在同一天内，且开始时间早于结束时间。");
    }
    if (!validMealTiming(request.mealTiming)) {
        errors.push_back("无法识别就餐安排。");
    }

    int earliest = request.windowStartMinute;
    int latest = request.windowEndMinute;
    bool allMemberWindowsValid = true;
    std::unordered_set<MemberId> memberIds;
    for (std::size_t i = 0; i < count; ++i) {
        const MemberRequest& member = request.members[i];
        const std::string label = "第 " + std::to_string(i + 1) + " 名成员";
        if (member.memberId.empty() || !memberIds.insert(member.memberId).second) {
            errors.push_back(label + "的 ID 为空或与其他成员重复。");
        }
        if (!validPoint(member.startLocation)) {
            errors.push_back(label + "的出发坐标无效。");
        }
        if (!validWindow(member.availableStartMinute, member.availableEndMinute)) {
            errors.push_back(label + "的可用时间范围无效。");
            allMemberWindowsValid = false;
        }
        earliest = std::max(earliest, member.availableStartMinute);
        latest = std::min(latest, member.availableEndMinute);
    }
    if (count != 0 && validCommon && allMemberWindowsValid && earliest >= latest) {
        errors.push_back("成员可用时间与活动时间范围没有共同交集。");
    }

    const std::unordered_set<POIId> excluded(
        request.excludedPOIIds.begin(), request.excludedPOIIds.end());
    std::unordered_set<POIId> mandatory;
    for (const POIId& id : request.mandatoryPOIIds) {
        if (id.empty()) {
            errors.push_back("必去地点 ID 不能为空。");
        } else if (!mandatory.insert(id).second) {
            errors.push_back("必去地点 ID 重复：" + id);
        } else if (excluded.count(id) != 0) {
            errors.push_back("同一地点同时被设为必去和排除：" + id);
        }
    }
    return errors;
}

std::string routeError(const UserRequest& request, const RouteDraft& route, const CandidateIndex& byId) {
    return validRoute(request, route, byId) ? std::string{} : "路线不满足地点、移动成本或就餐约束。";
}
} // namespace weekend
