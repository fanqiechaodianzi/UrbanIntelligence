// 成员5：请求读写实现
#include "RequestIO.h"
#include "POIRepository.h"

// Boost.JSON 的实现只在本文件引入一次。
#ifndef BOOST_JSON_NO_LIB
#define BOOST_JSON_NO_LIB
#endif
#ifndef BOOST_CONTAINER_NO_LIB
#define BOOST_CONTAINER_NO_LIB
#endif
#include <boost/json/src.hpp>

#include <cstddef>
#include <istream>
#include <iterator>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace weekend {
namespace {

namespace json = boost::json;

constexpr std::pair<std::string_view, RequestMode> kModes[] = {
    {"Single", RequestMode::Single}, {"Group", RequestMode::Group}
};
constexpr std::pair<std::string_view, MealTiming> kMealTimings[] = {
    {"None", MealTiming::None}, {"First", MealTiming::First},
    {"Middle", MealTiming::Middle}, {"Last", MealTiming::Last},
    {"Flexible", MealTiming::Flexible}
};
constexpr std::pair<std::string_view, InterestType> kInterests[] = {
    {"Food", InterestType::Food}, {"CafeBookstore", InterestType::CafeBookstore},
    {"Citywalk", InterestType::Citywalk}, {"Shopping", InterestType::Shopping},
    {"Nature", InterestType::Nature}, {"Culture", InterestType::Culture},
    {"Entertainment", InterestType::Entertainment}
};
constexpr std::pair<std::string_view, PlanStyle> kStyles[] = {
    {"Relaxed", PlanStyle::Relaxed}, {"Balanced", PlanStyle::Balanced},
    {"Explorer", PlanStyle::Explorer}
};
constexpr std::pair<std::string_view, StopType> kStopTypes[] = {
    {"Activity", StopType::Activity}, {"Meal", StopType::Meal}
};
constexpr std::pair<std::string_view, POICategory> kCategories[] = {
    {"Restaurant", POICategory::Restaurant}, {"Cafe", POICategory::Cafe},
    {"Bookstore", POICategory::Bookstore}, {"Shopping", POICategory::Shopping},
    {"Park", POICategory::Park}, {"Museum", POICategory::Museum},
    {"Entertainment", POICategory::Entertainment}, {"HistoricSite", POICategory::HistoricSite},
    {"ScenicSpot", POICategory::ScenicSpot}, {"Other", POICategory::Other}
};

[[noreturn]] void fieldError(const std::string& path, const std::string& reason)
{
    throw std::runtime_error("JSON 字段 " + path + " " + reason);
}

const json::object& asObject(const json::value& value, std::string_view path)
{
    if (!value.is_object()) {
        fieldError(std::string(path), "必须是对象。");
    }
    return value.as_object();
}

const json::array& asArray(const json::value& value, std::string_view path)
{
    if (!value.is_array()) {
        fieldError(std::string(path), "必须是数组。");
    }
    return value.as_array();
}

template <typename T>
T readScalar(const json::value& value, const std::string& path)
{
    if constexpr (std::is_same_v<T, std::string>) {
        if (value.is_string()) {
            const auto& text = value.as_string();
            return std::string(text.data(), text.size());
        }
        fieldError(path, "必须是字符串。");
    } else if constexpr (std::is_same_v<T, bool>) {
        if (value.is_bool()) {
            return value.as_bool();
        }
        fieldError(path, "必须是 true 或 false。");
    } else if constexpr (std::is_same_v<T, int>) {
        if (value.is_int64() && value.as_int64() >= std::numeric_limits<int>::min()
            && value.as_int64() <= std::numeric_limits<int>::max()) {
            return static_cast<int>(value.as_int64());
        }
        if (value.is_uint64() && value.as_uint64() <= std::numeric_limits<int>::max()) {
            return static_cast<int>(value.as_uint64());
        }
        fieldError(path, "必须是范围内的整数。");
    } else {
        static_assert(std::is_same_v<T, double>, "Unsupported JSON field type");
        if (value.is_double()) return value.as_double();
        if (value.is_int64()) return static_cast<double>(value.as_int64());
        if (value.is_uint64()) return static_cast<double>(value.as_uint64());
        fieldError(path, "必须是数字。");
    }
}

const json::value& required(const json::object& object, const char* name,
                            std::string_view prefix)
{
    if (const json::value* value = object.if_contains(name)) {
        return *value;
    }
    fieldError(std::string(prefix) + name, "缺失。");
}

template <typename T>
T requiredScalar(const json::object& object, const char* name, const std::string& prefix = {})
{
    return readScalar<T>(required(object, name, prefix), prefix + name);
}

template <typename T>
void readIfPresent(const json::object& object, const char* name, T& destination,
                   const std::string& prefix = {})
{
    if (const json::value* value = object.if_contains(name)) {
        destination = readScalar<T>(*value, prefix + name);
    }
}

template <typename Enum, std::size_t N>
Enum readEnum(const json::value& value, const std::string& path,
              const std::pair<std::string_view, Enum> (&names)[N])
{
    const auto text = readScalar<std::string>(value, path);
    for (const auto& entry : names) {
        if (entry.first == text) {
            return entry.second;
        }
    }
    fieldError(path, "的值无法识别：" + text);
}

template <typename Enum, std::size_t N>
std::string enumName(Enum code, const std::pair<std::string_view, Enum> (&names)[N])
{
    for (const auto& entry : names) {
        if (entry.second == code) {
            return std::string(entry.first);
        }
    }
    return "Unknown";
}

std::vector<POIId> readIds(const json::object& object, const char* name,
                          const std::string& prefix = {})
{
    std::vector<POIId> ids;
    const json::value* field = object.if_contains(name);
    if (!field) {
        return ids;
    }
    const std::string path = prefix + name;
    const auto& values = asArray(*field, path);
    ids.reserve(values.size());
    for (std::size_t i = 0; i < values.size(); ++i) {
        const std::string itemPath = path + "[" + std::to_string(i) + "]";
        std::string id = readScalar<std::string>(values[i], itemPath);
        if (id.empty()) {
            fieldError(itemPath, "的地点 ID 不能为空。");
        }
        ids.push_back(std::move(id));
    }
    return ids;
}

std::vector<InterestType> readInterests(const json::object& object, const char* name,
                                        const std::string& prefix = {})
{
    std::vector<InterestType> interests;
    const json::value* field = object.if_contains(name);
    if (!field) {
        return interests;
    }
    const std::string path = prefix + name;
    const auto& values = asArray(*field, path);
    interests.reserve(values.size());
    for (std::size_t i = 0; i < values.size(); ++i) {
        interests.push_back(readEnum(values[i], path + "[" + std::to_string(i) + "]",
                                     kInterests));
    }
    return interests;
}

MemberRequest readMember(const json::value& value, std::size_t index)
{
    const std::string path = "members[" + std::to_string(index) + "]";
    const std::string prefix = path + ".";
    const auto& object = asObject(value, path);

    MemberRequest member;
    member.memberId = requiredScalar<std::string>(object, "memberId", prefix);
    readIfPresent(object, "displayName", member.displayName, prefix);
    readIfPresent(object, "startLocationName", member.startLocationName, prefix);

    const auto& point = asObject(required(object, "startLocation", prefix),
                                 prefix + "startLocation");
    member.startLocation.latitude =
        requiredScalar<double>(point, "latitude", prefix + "startLocation.");
    member.startLocation.longitude =
        requiredScalar<double>(point, "longitude", prefix + "startLocation.");

    member.availableStartMinute = requiredScalar<int>(object, "availableStartMinute", prefix);
    member.availableEndMinute = requiredScalar<int>(object, "availableEndMinute", prefix);
    member.interests = readInterests(object, "interests", prefix);
    member.preferredPOIIds = readIds(object, "preferredPOIIds", prefix);
    readIfPresent(object, "returnToStart", member.returnToStart, prefix);
    return member;
}

json::object stopToJson(const PlanStop& stop, const POIRepository& repository)
{
    json::object result{
        {"poiId", stop.poiId},
        {"type", enumName(stop.type, kStopTypes)},
        {"arrivalMinute", stop.arrivalMinute},
        {"departureMinute", stop.departureMinute},
        {"stayMinutes", stop.stayMinutes},
        {"travelMinutesFromPrevious", stop.travelMinutesFromPrevious},
        {"distanceFromPreviousMeters", stop.distanceFromPreviousMeters}
    };
    if (const POI* poi = repository.findById(stop.poiId)) {
        result["poiName"] = poi->name;
        result["poiCategory"] = enumName(poi->category, kCategories);
        result["address"] = poi->address;
        result["location"] = json::object{
            {"latitude", poi->location.latitude}, {"longitude", poi->location.longitude}
        };
    }
    return result;
}

json::object planToJson(const Plan& plan, const POIRepository& repository)
{
    json::array stops;
    stops.reserve(plan.stops.size());
    for (const PlanStop& stop : plan.stops) {
        stops.emplace_back(stopToJson(stop, repository));
    }

    json::array members;
    members.reserve(plan.memberEvaluations.size());
    for (const MemberEvaluation& member : plan.memberEvaluations) {
        members.emplace_back(json::object{
            {"memberId", member.memberId},
            {"satisfactionScore", member.satisfactionScore},
            {"estimatedOutboundMinutes", member.estimatedOutboundMinutes},
            {"estimatedReturnMinutes", member.estimatedReturnMinutes}
        });
    }

    return json::object{
        {"style", enumName(plan.style, kStyles)},
        {"stops", std::move(stops)},
        {"startMinute", plan.startMinute},
        {"endMinute", plan.endMinute},
        {"totalTravelMinutes", plan.totalTravelMinutes},
        {"totalStayMinutes", plan.totalStayMinutes},
        {"bufferMinutes", plan.bufferMinutes},
        {"totalDurationMinutes", plan.totalDurationMinutes},
        {"totalScore", plan.totalScore},
        {"feasible", plan.feasible},
        {"unmetMandatoryPOIIds", json::value_from(plan.unmetMandatoryPOIIds)},
        {"memberEvaluations", std::move(members)},
        {"explanations", json::value_from(plan.explanations)}
    };
}

} // namespace

UserRequest readRequestJson(std::istream& input)
{
    TravelSettings unused;
    return readRequestJson(input,unused);
}

UserRequest readRequestJson(std::istream& input, TravelMode& travel)
{
    TravelSettings settings;
    auto result=readRequestJson(input,settings);
    travel=settings.group;
    return result;
}

UserRequest readRequestJson(std::istream& input, TravelSettings& travel)
{
    if (!input) {
        throw std::runtime_error("无法读取用户需求 JSON。");
    }
    std::string text{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    if (input.bad()) {
        throw std::runtime_error("读取用户需求 JSON 时发生错误。");
    }
    // 兼容 Windows 编辑器保存的带 BOM 的 UTF-8 文件。
    if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        text.erase(0, 3);
    }
    boost::system::error_code error;
    const json::value document = json::parse(text, error);
    if (error) {
        throw std::runtime_error("用户需求 JSON 格式有误：" + error.message());
    }
    const auto& object = asObject(document, "根节点");

    std::string travelName="Auto";
    readIfPresent(object, "travelMode", travelName);
    travel=TravelSettings(parseTravelMode(travelName));
    UserRequest request;
    request.mode = readEnum(required(object, "mode", ""), "mode", kModes);
    request.activityDate = requiredScalar<std::string>(object, "activityDate");
    readIfPresent(object, "windowStartMinute", request.windowStartMinute);
    readIfPresent(object, "windowEndMinute", request.windowEndMinute);
    if (const json::value* timing = object.if_contains("mealTiming")) {
        request.mealTiming = readEnum(*timing, "mealTiming", kMealTimings);
    }
    request.mandatoryPOIIds = readIds(object, "mandatoryPOIIds");
    request.excludedPOIIds = readIds(object, "excludedPOIIds");
    request.sharedInterests = readInterests(object, "sharedInterests");
    readIfPresent(object, "allowDiscovery", request.allowDiscovery);

    const auto& members = asArray(required(object, "members", ""), "members");
    request.members.reserve(members.size());
    for (std::size_t i = 0; i < members.size(); ++i) {
        request.members.push_back(readMember(members[i], i));
        const auto& member=members[i].as_object();
        if (member.contains("travelMode")) {
            auto mode=requiredScalar<std::string>(member,"travelMode");
            if (mode!="Follow")
                travel.personal.emplace(request.members.back().memberId,parseTravelMode(mode));
        }
    }
    return request;
}

void writeResultJson(std::ostream& output, const PlanResult& result,
                     const POIRepository& repository)
{
    json::array plans;
    plans.reserve(result.plans.size());
    for (const Plan& plan : result.plans) {
        plans.emplace_back(planToJson(plan, repository));
    }

    const json::object document{
        {"success", result.success},
        {"plans", std::move(plans)},
        {"warnings", json::value_from(result.warnings)}
    };
    output << json::serialize(document) << '\n';
    if (!output) {
        throw std::runtime_error("无法写入规划结果 JSON。");
    }
}

} // namespace weekend

