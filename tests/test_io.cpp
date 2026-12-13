#include "RequestIO.h"
#include "POIRepository.h"
#include "ScheduleBuilder.h"
#include "Travel.h"
#include <boost/json.hpp>
#include <cassert>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace weekend;
namespace json = boost::json;

const POI* POIRepository::findById(const POIId& id) const
{
    static const POI cafe{"node:1", "咖啡馆\"北门\"", POICategory::Cafe, {39.12, 117.18}, ""};
    return id == cafe.id ? &cafe : nullptr;
}

TravelCost weekend::estimateTravel(const GeoPoint&, const GeoPoint&, bool)
{
    return {};
}

UserRequest read(const std::string& text)
{
    std::istringstream stream(text);
    return readRequestJson(stream);
}

bool rejects(const std::string& text, const char* message)
{
    try {
        read(text);
    } catch (const std::runtime_error& error) {
        return std::string(error.what()).find(message) != std::string::npos;
    }
    return false;
}

int main()
{
    const std::string basic = R"JSON({
      "mode":"Single",
      "activityDate":"2026-12-12",
      "members":[{
        "memberId":"A", "displayName":"用户A",
        "startLocation":{"latitude":39.12,"longitude":117.18},
        "availableStartMinute":780,"availableEndMinute":1020,
        "interests":["CafeBookstore"]
      }]
    })JSON";
    const UserRequest defaultRequest = read(basic);
    assert(defaultRequest.excludedPOIIds.empty());
    assert(defaultRequest.members[0].displayName == "用户A");
    assert(defaultRequest.members[0].interests[0] == InterestType::CafeBookstore);
    assert(defaultRequest.windowStartMinute == 0 && defaultRequest.windowEndMinute == 1440);
    assert(read("\xEF\xBB\xBF" + basic).members.size() == 1);
    auto group = json::parse(basic);
    group.as_object()["mode"] = "Group";
    auto& groupMembers = group.as_object().at("members").as_array();
    auto second = groupMembers.front();
    second.as_object()["memberId"] = "B";
    second.as_object()["returnToStart"] = true;
    second.as_object()["preferredPOIIds"] = json::array{"node:2"};
    groupMembers.push_back(second);
    const auto multi = read(json::serialize(group));
    assert(multi.mode == RequestMode::Group && multi.members.size() == 2);
    assert(multi.members[1].returnToStart && multi.members[1].preferredPOIIds[0] == "node:2");

    const std::string excluded = "{\"excludedPOIIds\":[\"node:1\"]," + basic.substr(1);
    const UserRequest withExclusion = read(excluded);
    assert(withExclusion.excludedPOIIds == std::vector<POIId>{"node:1"});
    assert(rejects("{\"excludedPOIIds\":[1]," + basic.substr(1), "excludedPOIIds[0]"));
    assert(rejects("{\"excludedPOIIds\":null," + basic.substr(1), "excludedPOIIds"));
    assert(rejects("{\"windowStartMinute\":4294967297," + basic.substr(1), "windowStartMinute"));
    assert(rejects("{\"windowStartMinute\":2.5," + basic.substr(1), "windowStartMinute"));
    assert(rejects(basic + "{}", "JSON"));
    auto unknown = basic;
    unknown.replace(unknown.find("Single"), 6, "Typo");
    assert(rejects(unknown, "mode"));

    const POIRepository repository;
    Candidate candidate;
    candidate.poi = *repository.findById("node:1");
    RouteDraft route;
    RouteStop routeStop;
    routeStop.poiId = "node:1";
    route.stops.push_back(routeStop);
    auto plan = evaluateRoute(defaultRequest, {candidate}, route, PlanStyle::Balanced);
    assert(plan && plan->stops[0].arrivalMinute == 780 && plan->stops[0].departureMinute == 825);
    assert(!evaluateRoute(withExclusion, {candidate}, route, PlanStyle::Balanced));

    PlanResult result;
    result.success = true;
    result.plans = {*plan};
    result.warnings = {"提示\n请核对"};
    std::ostringstream output;
    writeResultJson(output, result, repository);
    const auto doc = json::parse(output.str());
    const auto& root = doc.as_object();
    assert(root.at("success").as_bool());
    assert(root.at("warnings").as_array()[0].as_string() == "提示\n请核对");
    const auto& planJson = root.at("plans").as_array()[0].as_object();
    assert(planJson.at("style").as_string() == "Balanced");
    const auto& stop = planJson.at("stops").as_array()[0].as_object();
    assert(stop.at("poiName").as_string() == "咖啡馆\"北门\"");
    assert(stop.at("arrivalMinute").as_int64() == 780);
    assert(planJson.at("memberEvaluations").as_array().size() == 1);

    std::ostringstream failed;
    writeResultJson(failed, PlanResult{}, repository);
    const auto failedDoc = json::parse(failed.str());
    assert(!failedDoc.as_object().at("success").as_bool());
    assert(failedDoc.as_object().at("plans").as_array().empty());
    std::cout << "Passed request parsing, excluded POI through scheduling, and UTF-8 result checks.\n";
}
