// 成员5：行程编辑测试
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Session.h"
#include "RequestIO.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>
#include <algorithm>
using namespace weekend;

template<class F> void checkRangeError(F f) {
    try { f(); } catch(const std::out_of_range&) { return; }
    assert(false);
}
void testContainers() {
    DoublyLinkedList<int> l;
    assert(l.empty());
    checkRangeError([&]{ l.erase(0); });
    l.pushBack(3); l.insert(0,1); l.insert(1,2); l.pushBack(4);
    assert(l.toVector(true)==std::vector<int>({4,3,2,1}));
    l.move(3,0); l.move(1,3);
    assert(l.toVector()==std::vector<int>({4,2,3,1}));
    assert(l.find([](int x){return x==3;})==2);
    l.erase(1); l.erase(0); l.erase(1);
    assert(l.size()==1 && l.at(0)==3);
    l.clear(); l.pushBack(9); l.erase(0);
    assert(l.empty());
    LinkedStack<int> s;
    checkRangeError([&]{s.pop();});
    checkRangeError([&]{s.top();});
    s.push(1); s.push(2);
    assert(s.size()==2 && s.top()==2);
    s.pop(); assert(s.top()==1);
    s.clear(); assert(s.empty());
}
UserRequest read(const char* file) {
    std::ifstream f(file);
    return readRequestJson(f);
}
std::string snapshot(ItineraryEditor& e) {
    return executeCommand(e,R"({"op":"current"})");
}
bool visits(const ItineraryEditor& e,const std::string& id) {
    const auto result=e.result();
    for(const auto& stop:result.plans.at(e.activeIndex()).stops)
        if(stop.poiId==id) return true;
    return false;
}
int main() {
    testContainers();
    assert(travelMinutes(0,TravelMode::Car)==0);
    assert(travelMinutes(1000,TravelMode::Walk)==18);
    assert(travelMinutes(1000,TravelMode::Bike)==9);
    assert(travelMinutes(1000,TravelMode::Transit)==14);
    assert(travelMinutes(1000,TravelMode::Car)==8);
    assert(travelMinutes(1000,TravelMode::Auto)==18);
    POIRepository repo;
    repo.loadCSV("data/test_poi.csv");
    AvlSpatialIndex tree(repo.all());
    ItineraryEditor e(repo,tree);
    auto q=read("data/request.json");
    assert(!e.undo() && !e.redo() && !e.replan());
    assert(e.plan(q,PlanStyle::Balanced,R"({"date":"2026-12-19"})"));
    assert(!e.canUndo() && !e.canRedo() && visits(e,"demo:cafe"));
    auto initial=snapshot(e);
    ItineraryEditor alt(repo,tree);
    assert(alt.plan(q,PlanStyle::Balanced,"{}",TravelMode::Bike));
    assert(alt.plan(q,PlanStyle::Balanced,"{}",TravelMode::Car));
    assert(alt.undo() && alt.travelMode()==TravelMode::Bike);
    assert(alt.redo() && alt.travelMode()==TravelMode::Car);
    assert(alt.replan() && alt.travelMode()==TravelMode::Car);
    assert(TravelModeScope::current()==TravelMode::Auto && snapshot(e)==initial);
    assert(!e.remove("demo:cafe") && !e.replace("demo:cafe","demo:yard"));
    assert(snapshot(e)==initial);
    assert(e.unlock("demo:cafe"));
    assert(!e.replace("demo:cafe","demo:park"));
    assert(e.replace("demo:cafe","demo:yard"));
    assert(visits(e,"demo:yard") && !visits(e,"demo:cafe"));
    assert(!e.remove("demo:yard"));
    auto replaced=snapshot(e);
    assert(e.undo() && e.request().mandatoryPOIIds.empty());
    assert(e.undo() && e.request().mandatoryPOIIds==q.mandatoryPOIIds);
    assert(e.request().excludedPOIIds==q.excludedPOIIds && !e.canUndo());
    assert(!e.remove("demo:cafe") && e.canRedo());
    assert(e.redo() && e.redo() && !e.canRedo());
    assert(snapshot(e)==replaced);
    assert(e.undo() && e.lock("demo:cafe") && !e.canRedo());
    assert(e.replan() && visits(e,"demo:cafe") && !visits(e,"demo:museum"));
    assert(e.request().excludedPOIIds==q.excludedPOIIds);
    assert(e.unlock("demo:cafe") && e.remove("demo:cafe") && !visits(e,"demo:cafe"));
    assert(e.undo() && visits(e,"demo:cafe") && e.redo());
    auto previous=snapshot(e);
    auto g=read("data/group.json");
    assert(e.plan(g) && e.result().plans[0].memberEvaluations.size()==2);
    assert(e.undo() && e.request().mode==q.mode && e.canRedo());
    assert(e.redo());
    auto group=snapshot(e);
    g.members[1].startLocation={31.23,121.47};
    assert(!e.plan(g) && group==snapshot(e));
    g=read("data/group.json");
    g.members[0].availableEndMinute=750;
    assert(!e.plan(g) && group==snapshot(e));
    assert(executeCommand(e,"{").find("\"success\":false")!=std::string::npos);
    assert(group==snapshot(e) && group!=previous);
    // 只有一个地点可选，删除或另换路线必然失败。
    q.mandatoryPOIIds.clear();
    q.excludedPOIIds.clear();
    for(const auto& p:repo.all()) if(p.id!="demo:cafe") q.excludedPOIIds.push_back(p.id);
    assert(e.plan(q));
    auto only=snapshot(e);
    assert(!e.remove("demo:cafe") && !e.replan() && only==snapshot(e));
    assert(e.select(PlanStyle::Relaxed) && e.style()==PlanStyle::Relaxed);
    std::cout<<"PASS: list, stack, editor, history, rollback, group and session\n";
}
