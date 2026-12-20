// 成员5：行程构建
#pragma once

#include "Models.h"
#include "PlanValidator.h"

#include <optional>
#include <string>
#include <vector>

namespace weekend {



// 为候选路线安排时间、检查约束并评分。
// 可行时返回完整的 Plan，不可行时返回 std::nullopt。
std::optional<Plan> evaluateRoute(
    const UserRequest& request,
    const std::vector<Candidate>& candidates,
    const RouteDraft& route,
    PlanStyle style
);

} // namespace weekend
