#include "GroupTimeCoordinator.h"
#include "Travel.h"
#include "TravelMode.h"
#include <algorithm>
namespace weekend {
namespace {
constexpr int kMinutesPerDay = 1440;
bool validCommute(int minutes)
{
    return 0 <= minutes && minutes <= kMinutesPerDay;
}


}
std::optional<int> setCommonWindow(const UserRequest& request,
                                   const GeoPoint& first, const GeoPoint& last,
                                   Plan& plan)
{
    plan.memberEvaluations.clear();
    int earliest = request.windowStartMinute;
    int latest = request.windowEndMinute;
    for (const MemberRequest& member : request.members) {
        // 个人方式只影响抵达首站及从末站返程，站间移动沿用全组方式。
        TravelModeScope commute(TravelModeScope::forMember(member.memberId));
        const int outbound = estimateTravel(member.startLocation, first, false).minutes;
        const int returnMinutes = member.returnToStart
            ? estimateTravel(last, member.startLocation, false).minutes : 0;
        if (!validCommute(outbound) || !validCommute(returnMinutes)) {
            return std::nullopt;
        }
        earliest = std::max(earliest, member.availableStartMinute + outbound);
        latest = std::min(latest, member.availableEndMinute - returnMinutes);
        MemberEvaluation evaluation;
        evaluation.memberId = member.memberId;
        evaluation.estimatedOutboundMinutes = outbound;
        evaluation.estimatedReturnMinutes = returnMinutes;
        plan.memberEvaluations.push_back(evaluation);
    }
    if (earliest >= latest) {
        return std::nullopt;
    }
    plan.startMinute = earliest;
    return latest;
}


} // namespace weekend
