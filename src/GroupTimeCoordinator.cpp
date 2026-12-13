// 成员5：小组时间协调实现
#include "GroupTimeCoordinator.h"
#include "Travel.h"
#include <algorithm>

namespace weekend {

// ==========================================
// 第一部分：辅助函数与常量
// ==========================================

namespace {

    // 一天共有1440分钟
    constexpr int kMinutesPerDay = 1440;

    // 判断通勤时间是否合法
    bool validCommute(int minutes)
    {
        return 0 <= minutes
            && minutes <= kMinutesPerDay;
    }

}

// ==========================================
// 第二部分：计算共同活动时间
// ==========================================

std::optional<int> setCommonWindow(
    const UserRequest& request,
    const GeoPoint& first,
    const GeoPoint& last,
    Plan& plan
)
{
    // --------------------------------------
    // Step 1：初始化
    // --------------------------------------

    // 清空之前的成员评价记录
    plan.memberEvaluations.clear();

    // 获取大家统一设置的出发时间
    int earliest = request.windowStartMinute;

    // 获取大家统一设置的最晚结束时间
    int latest = request.windowEndMinute;

    // --------------------------------------
    // Step 2：遍历所有成员
    // --------------------------------------

    for (const MemberRequest& member : request.members)
    {
        // ----------------------------------
        // Step 3：计算个人去程时间
        // ----------------------------------

        const int outbound = estimateTravel(
            member.startLocation,
            first,
            false
        ).minutes;

        // ----------------------------------
        // Step 4：计算个人返程时间
        // ----------------------------------

        const int returnMinutes = member.returnToStart
            ? estimateTravel(
                last,
                member.startLocation,
                false
              ).minutes
            : 0;

        // ----------------------------------
        // Step 5：检查通勤时间是否合法
        // ----------------------------------

        if (!validCommute(outbound)
            || !validCommute(returnMinutes))
        {
            return std::nullopt;
        }

        // ----------------------------------
        // Step 6：更新共同活动时间范围
        // ----------------------------------

        // 所有人到齐后才能开始活动
        earliest = std::max(
            earliest,
            member.availableStartMinute + outbound
        );

        // 必须为需要返程的成员预留时间
        latest = std::min(
            latest,
            member.availableEndMinute - returnMinutes
        );

        // ----------------------------------
        // Step 7：保存个人通勤信息
        // ----------------------------------

        MemberEvaluation evaluation;

        evaluation.memberId = member.memberId;

        evaluation.estimatedOutboundMinutes = outbound;

        evaluation.estimatedReturnMinutes = returnMinutes;

        // 插入成员评价顺序表
        plan.memberEvaluations.push_back(evaluation);
    }

    // --------------------------------------
    // Step 8：判断是否存在共同活动时间
    // --------------------------------------

    if (earliest >= latest)
    {
        return std::nullopt;
    }

    // --------------------------------------
    // Step 9：保存并返回计算结果
    // --------------------------------------

    // 保存实际活动开始时间
    plan.startMinute = earliest;

    // 返回最晚允许结束的时间
    return latest;
}

} // namespace weekend
