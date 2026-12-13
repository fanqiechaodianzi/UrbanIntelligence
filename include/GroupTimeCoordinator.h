// 成员5：小组时间协调
#pragma once

#include "Models.h"

namespace weekend {

// 计算所有成员实际能够共同活动的时间范围
std::optional<int> setCommonWindow(
    const UserRequest& request,
    const GeoPoint& first,
    const GeoPoint& last,
    Plan& plan
);

} // namespace weekend
