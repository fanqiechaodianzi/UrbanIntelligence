// 成员5：请求读写
#pragma once
#include "Models.h"
#include "TravelMode.h"
#include <iosfwd>
namespace weekend {
class POIRepository;
UserRequest readRequestJson(std::istream& input, TravelSettings& travel);
UserRequest readRequestJson(std::istream& input, TravelMode& travel);
UserRequest readRequestJson(std::istream& input);
void writeResultJson(std::ostream& output, const PlanResult& result, const POIRepository& repository);
}
