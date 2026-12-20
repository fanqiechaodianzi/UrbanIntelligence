#include "App.h"
#include "ItineraryEditor.h"
#include "PlanValidator.h"
#include "Travel.h"
#include <cassert>
#include <iostream>
#include <algorithm>
using namespace weekend;
UserRequest demoRequest() {
    UserRequest q;
    q.activityDate="2026-12-19"; q.windowStartMinute=780; q.windowEndMinute=1260;
    MemberRequest a; a.memberId="A"; a.startLocation={39.134,117.208};
    a.availableStartMinute=780; a.availableEndMinute=1260;
    a.interests={InterestType::CafeBookstore}; q.members.push_back(a);
    q.mandatoryPOIIds={"demo:cafe"}; q.excludedPOIIds={"demo:museum"};
    return q;
}
bool visits(const Plan& p,const POIId& id) {
    return std::any_of(p.stops.begin(),p.stops.end(),[&](const auto& s){return s.poiId==id;});
}
int main(){
    POIRepository repo; repo.loadCSV("data/test_poi.csv"); assert(repo.all().size()==18);
    AvlSpatialIndex tree(repo.all()); auto q=demoRequest();
    auto r=runPlanning(q,repo,tree); assert(r.success && r.plans.size()==3);
    for(const auto& p:r.plans) assert(visits(p,"demo:cafe") && !visits(p,"demo:museum"));
    // Transport mode scope and actual time estimation.
    auto a=repo.findById("demo:cafe")->location, b=repo.findById("demo:book")->location;
    {
        TravelModeScope walk(TravelMode::Walk);
        auto w=estimateTravel(a,b,true);
        {TravelModeScope bike(TravelMode::Bike); assert(estimateTravel(a,b,true).minutes==travelMinutes(w.distanceMeters,TravelMode::Bike));}
        assert(TravelModeScope::current()==TravelMode::Walk);
    }
    assert(TravelModeScope::current()==TravelMode::Auto);
    q.mode=RequestMode::Group; auto m=q.members.front(); m.memberId="B"; m.returnToStart=true; q.members.push_back(m);
    q.mandatoryPOIIds={"demo:cafe","demo:book"};
    TravelSettings settings(TravelMode::Bike); settings.personal["A"]=TravelMode::Walk; settings.personal["B"]=TravelMode::Car;
    {
        TravelModeScope scope(settings);
        auto result=runPlanning(q,repo,tree); assert(result.success);
        for(const auto& p:result.plans){
            auto first=repo.findById(p.stops.front().poiId)->location;
            auto last=repo.findById(p.stops.back().poiId)->location;
            for(std::size_t i=0;i<q.members.size();++i){
                auto& ev=p.memberEvaluations[i]; auto& mem=q.members[i];
                assert(ev.estimatedOutboundMinutes==travelMinutes(geographicDistanceMeters(mem.startLocation,first),settings.forMember(mem.memberId)));
                assert(ev.estimatedReturnMinutes==(mem.returnToStart?travelMinutes(geographicDistanceMeters(last,mem.startLocation),settings.forMember(mem.memberId)):0));
            }
            for(std::size_t i=1;i<p.stops.size();++i) assert(p.stops[i].travelMinutesFromPrevious==travelMinutes(p.stops[i].distanceFromPreviousMeters,TravelMode::Bike));
        }
    }
    for(auto timing:{MealTiming::First,MealTiming::Middle,MealTiming::Last}){
        auto meal=demoRequest(); meal.mealTiming=timing;
        auto result=runPlanning(meal,repo,tree); assert(result.success);
        for(const auto& p:result.plans){
            auto at=std::find_if(p.stops.begin(),p.stops.end(),[](auto& s){return s.type==StopType::Meal;});
            assert(at!=p.stops.end());
            if(timing==MealTiming::First) assert(at==p.stops.begin());
            if(timing==MealTiming::Middle) assert(at!=p.stops.begin() && at+1!=p.stops.end());
            if(timing==MealTiming::Last) assert(at+1==p.stops.end());
        }
    }
    ItineraryEditor editor(repo,tree);
    assert(editor.plan(demoRequest())); assert(!editor.remove("demo:cafe"));
    assert(editor.unlock("demo:cafe")); assert(editor.replace("demo:cafe","demo:yard"));
    auto edited=editor.result(); assert(edited.success);
    assert(editor.undo()); assert(editor.redo());
    // Real data loads and same planning chain runs.
    POIRepository actual; actual.loadCSV("data/tianjin_poi.csv"); assert(!actual.all().empty());
    AvlSpatialIndex actualTree(actual.all()); auto real=demoRequest(); real.mandatoryPOIIds.clear(); real.excludedPOIIds.clear();
    assert(runPlanning(real,actual,actualTree).success);
    std::cout<<"PASS: fixture, transport, group, meals, editor history, real POI planning ("<<actual.all().size()<<")\n";
}
