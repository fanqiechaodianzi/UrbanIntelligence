// 成员5：行程构建测试
#include "ScheduleBuilder.h"
#include "Travel.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace weekend;

TravelCost weekend::estimateTravel(const GeoPoint& a, const GeoPoint& b, bool localTravel)
{
    assert(!localTravel);
    const int minutes = static_cast<int>(std::abs(a.longitude - b.longitude) * 10.0);
    return {minutes * 100.0, minutes};
}

Candidate place(const char* id, POICategory category, double longitude)
{
    Candidate result;
    result.poi.id = id;
    result.poi.category = category;
    result.poi.location = {0, longitude};
    result.interestScore = 60.0;
    return result;
}

int main()
{
    UserRequest req;
    req.activityDate = "2024-02-29";
    req.windowStartMinute = 13 * 60;
    req.windowEndMinute = 17 * 60;
    MemberRequest a;
    a.memberId = "A";
    a.startLocation = {0, 1};
    a.availableStartMinute = 13 * 60;
    a.availableEndMinute = 17 * 60;
    a.interests = {InterestType::CafeBookstore};
    req.members = {a};
    const std::vector<Candidate> places = {
        place("cafe", POICategory::Cafe, 3),
        place("book", POICategory::Bookstore, 4),
        place("meal", POICategory::Restaurant, 5)
    };
    RouteDraft route;
    route.stops = {{"cafe"}, {"book", StopType::Activity, 15, 1100.0}};
    assert(validateRequest(req).empty());

    auto plan = evaluateRoute(req, places, route, PlanStyle::Balanced);
    assert(plan && plan->feasible);
    assert(plan->startMinute == 13 * 60 + 20);
    assert(plan->stops[0].departureMinute == 14 * 60 + 5);
    assert(plan->stops[1].arrivalMinute == 14 * 60 + 20);
    assert(plan->stops[1].departureMinute == 15 * 60);
    assert(plan->totalStayMinutes == 85 && plan->totalTravelMinutes == 15);
    assert(plan->bufferMinutes == 15 && plan->totalDurationMinutes == 115);
    assert(plan->endMinute == 15 * 60 + 15);
    assert(plan->memberEvaluations[0].estimatedOutboundMinutes == 20);
    assert(plan->memberEvaluations[0].estimatedReturnMinutes == 0);
    assert(plan->totalScore >= 0 && plan->totalScore <= 100);
    auto relaxed = evaluateRoute(req, places, route, PlanStyle::Relaxed);
    auto explorer = evaluateRoute(req, places, route, PlanStyle::Explorer);
    assert(relaxed && explorer && relaxed->totalStayMinutes == 105 && explorer->totalStayMinutes == 65);

    req.mode = RequestMode::Group;
    auto b = a;
    b.memberId = "B";
    b.startLocation.longitude = 0;
    b.availableStartMinute = 13 * 60 + 5;
    b.availableEndMinute = 15 * 60 + 50;
    b.returnToStart = true;
    req.members.push_back(b);
    assert(!evaluateRoute(req, places, route, PlanStyle::Balanced));
    req.members[1].availableEndMinute = 15 * 60 + 55;
    plan = evaluateRoute(req, places, route, PlanStyle::Balanced);
    assert(plan && plan->startMinute == 13 * 60 + 35);
    assert(plan->endMinute == 15 * 60 + 15 && plan->bufferMinutes == 0);
    assert(plan->memberEvaluations[1].estimatedOutboundMinutes == 30);
    assert(plan->memberEvaluations[1].estimatedReturnMinutes == 40);

    req.mode = RequestMode::Single;
    req.members = {a};
    RouteDraft mealFirst;
    mealFirst.stops = {{"meal", StopType::Meal}, {"cafe", StopType::Activity, 10, 900}};
    req.mealTiming = MealTiming::Last;
    assert(!evaluateRoute(req, places, mealFirst, PlanStyle::Balanced));
    assert(!evaluateRoute(req, places, route, PlanStyle::Balanced));
    req.mealTiming = MealTiming::First;
    assert(evaluateRoute(req, places, mealFirst, PlanStyle::Balanced));
    req.mealTiming = MealTiming::Middle;
    assert(!evaluateRoute(req, places, mealFirst, PlanStyle::Balanced));
    RouteDraft mealMiddle;
    mealMiddle.stops = {{"cafe"}, {"meal", StopType::Meal, 10, 900},
                        {"book", StopType::Activity, 10, 900}};
    assert(evaluateRoute(req, places, mealMiddle, PlanStyle::Balanced));
    req.mealTiming = MealTiming::None;
    assert(!evaluateRoute(req, places, mealMiddle, PlanStyle::Balanced));
    req.mandatoryPOIIds = {"meal"};
    assert(!evaluateRoute(req, places, route, PlanStyle::Balanced));
    req.excludedPOIIds = {"meal"};
    assert(!validateRequest(req).empty());
    req.mandatoryPOIIds.clear();
    req.excludedPOIIds = {"book"};
    assert(!evaluateRoute(req, places, route, PlanStyle::Balanced));
    req.excludedPOIIds.clear();
    auto invalidRoute = route;
    invalidRoute.stops[1].poiId = "cafe";
    assert(!evaluateRoute(req, places, invalidRoute, PlanStyle::Balanced));
    invalidRoute = route;
    invalidRoute.stops[1].travelMinutesFromPrevious = -1;
    assert(!evaluateRoute(req, places, invalidRoute, PlanStyle::Balanced));
    req.activityDate = "2026-02-29";
    assert(!validateRequest(req).empty());
    std::cout << "Passed schedule, return, scoring, meal and route constraint checks.\n";
}
