// 成员5：方案校验
#pragma once

#include "Models.h"
#include <unordered_map>

namespace weekend {

// 根据地点ID快速查找候选地点
using CandidateIndex =
    std::unordered_map<POIId, const Candidate*>;

// 检查用户输入是否合法
std::vector<std::string> validateRequest(
    const UserRequest& request
);

// 检查候选路线是否合法
// 返回空字符串表示检查通过
std::string routeError(
    const UserRequest& request,
    const RouteDraft& route,
    const CandidateIndex& byId
);

}
