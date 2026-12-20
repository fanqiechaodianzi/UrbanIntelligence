#include "RouteOptimizer.h"
#include "WeightedGraph.h"
#include <vector>
#include <algorithm>
#include <set>
#include <climits>

namespace weekend
{
    namespace
    {
        RouteDraft buildDraft(const std::vector<int>& idxes, const WeightedGraph& g, int mealIdx = -1)
        {
            RouteDraft d;
            for (size_t i = 0; i < idxes.size(); i++)
            {
                RouteStop s;
                s.poiId = g.getPOIId(idxes[i]);
                s.type = (i == mealIdx) ? StopType::Meal : StopType::Activity;
                if (i > 0)
                {
                    auto cost = g.getCost(idxes[i - 1], idxes[i]);
                    s.travelMinutesFromPrevious = cost.minutes;
                    s.distanceFromPreviousMeters = cost.distanceMeters;
                }
                d.stops.push_back(s);
            }
            return d;
        }

        std::vector<int> getMandatoryIndices(const UserRequest& req, const WeightedGraph& g)
        {
            std::vector<int> res;
            for (auto& id : req.mandatoryPOIIds)
            {
                int idx = g.getIndex(id);
                if (idx >= 0) res.push_back(idx);
            }
            return res;
        }

        std::vector<int> getRestaurantIndices(const std::vector<Candidate>& cand, const WeightedGraph& g)
        {
            std::vector<int> res;
            for (int i = 0; i < (int)cand.size(); i++)
            {
                if (cand[i].poi.category == POICategory::Restaurant)
                {
                    int idx = g.getIndex(cand[i].poi.id);
                    if (idx >= 0) res.push_back(idx);
                }
            }
            return res;
        }

        std::vector<int> nearestNeighbor(int start, const std::vector<int>& points, const WeightedGraph& g)
        {
            std::vector<int> route;
            std::set<int> remain(points.begin(), points.end());

            int cur = start;
            route.push_back(cur);
            remain.erase(cur);

            while (!remain.empty())
            {
                int bestNext = -1;
                int bestTime = INT_MAX;
                for (int next : remain)
                {
                    int t = g.getCost(cur, next).minutes;
                    if (t < bestTime)
                    {
                        bestTime = t;
                        bestNext = next;
                    }
                }
                if (bestNext == -1) break;
                route.push_back(bestNext);
                remain.erase(bestNext);
                cur = bestNext;
            }
            return route;
        }

        int totalTravelMinutes(const std::vector<int>& route, const WeightedGraph& g)
        {
            int total = 0;
            for (size_t i = 1; i < route.size(); i++)
            {
                total += g.getCost(route[i - 1], route[i]).minutes;
            }
            return total;
        }

        // 2-opt 路线优化：反转连续区间，降低总移动时间
        std::vector<int> twoOpt(std::vector<int> route, const WeightedGraph& g)
        {
            int n = (int)route.size();
            if (n <= 2) return route;

            bool improved = true;
            while (improved)
            {
                improved = false;
                for (int i = 0; i < n - 1; i++)
                {
                    for (int j = i + 1; j < n; j++)
                    {
                        std::vector<int> newRoute = route;
                        std::reverse(newRoute.begin() + i, newRoute.begin() + j + 1);

                        if (totalTravelMinutes(newRoute, g) < totalTravelMinutes(route, g))
                        {
                            route = newRoute;
                            improved = true;
                        }
                    }
                }
            }
            return route;
        }


    }

    PlanResult generatePlans(const UserRequest& req, const std::vector<Candidate>& candidates, const RouteEvaluator& evaluate)
    {
        PlanResult res;
        if (candidates.empty())
        {
            res.success = false;
            res.warnings.push_back("Candidate list is empty");
            return res;
        }
        WeightedGraph g(candidates);

        std::vector<PlanStyle> styles{ PlanStyle::Relaxed, PlanStyle::Balanced, PlanStyle::Explorer };
        auto mandatory = getMandatoryIndices(req, g);
        auto restaurants = getRestaurantIndices(candidates, g);
        bool needMeal = (req.mealTiming != MealTiming::None);

        for (auto st : styles)
        {
            int totalTake = 3;
            if (st == PlanStyle::Relaxed) totalTake = 2;
            if (st == PlanStyle::Explorer) totalTake = 4;

            std::optional<Plan> bestPlan;
            // 尝试从目标站数递减到必去站数；不能为了缩短路线删除必去地点。
            for (int take = totalTake; take >= 0 && !bestPlan; --take) {
                std::vector<int> basePoints = mandatory;
                for (int i = 0; i < (int)candidates.size() && (int)basePoints.size() < take; ++i) {
                    int idx = g.getIndex(candidates[i].poi.id);
                    if (idx < 0 || std::find(basePoints.begin(), basePoints.end(), idx) != basePoints.end()) continue;
                    if (candidates[i].poi.category == POICategory::Restaurant) continue;
                    basePoints.push_back(idx);
                }
                auto consider = [&](const std::vector<int>& route, int mealPos = -1) {
                    if (route.empty()) return;
                    auto opt = evaluate(buildDraft(route, g, mealPos), st);
                    if (opt && opt->feasible && (!bestPlan || opt->totalScore > bestPlan->totalScore)) bestPlan = std::move(opt);
                };
                if (needMeal) {
                    for (int rest : restaurants) {
                        auto activities = basePoints;
                        activities.erase(std::remove(activities.begin(), activities.end(), rest), activities.end());
                        if (!activities.empty()) activities = twoOpt(nearestNeighbor(activities.front(), activities, g), g);
                        // 餐厅在优化后插入，枚举合法位置，确保 2-opt 不破坏用餐约束。
                        for (std::size_t pos = 0; pos <= activities.size(); ++pos) {
                            if (req.mealTiming == MealTiming::First && pos != 0) continue;
                            if (req.mealTiming == MealTiming::Last && pos != activities.size()) continue;
                            if (req.mealTiming == MealTiming::Middle && (pos == 0 || pos == activities.size())) continue;
                            auto route = activities;
                            route.insert(route.begin() + pos, rest);
                            consider(route, static_cast<int>(pos));
                        }
                    }
                } else if (!basePoints.empty()) {
                    consider(twoOpt(nearestNeighbor(basePoints.front(), basePoints, g), g));
                }
            }

            if (bestPlan.has_value())
            {
                res.plans.push_back(*bestPlan);
            }
        }

        res.success = !res.plans.empty();
        if (!res.success)
        {
            res.warnings.push_back("No feasible route found");
        }
        return res;
    }
}
