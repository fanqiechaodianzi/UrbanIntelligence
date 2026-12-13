// 成员5：行程编辑实现
#include "ItineraryEditor.h"
#include <algorithm>
#include <utility>

namespace weekend {
namespace {
bool has(const std::vector<POIId>& ids,const POIId& id) {
    return std::find(ids.begin(),ids.end(),id)!=ids.end();
}
std::size_t findStyle(const PlanResult& result,PlanStyle style) {
    for (std::size_t i=0; i<result.plans.size(); ++i)
        if (result.plans[i].style==style) return i;
    return result.plans.size();
}
bool visits(const Plan& p,const POIId& id) {
    return std::any_of(p.stops.begin(),p.stops.end(),[&](const PlanStop& s){ return s.poiId==id; });
}
void fill(DoublyLinkedList<PlanStop>& list,const Plan& plan) {
    for (const auto& s:plan.stops) list.pushBack(s);
}
}

bool ItineraryEditor::reject(std::string msg) {
    reason=std::move(msg);
    return false;
}
bool ItineraryEditor::contains(const POIId& id) const {
    return stops.find([&](const PlanStop& s){return s.poiId==id;})!=stops.size();
}
PlanStyle ItineraryEditor::style() const {
    return ready()? current.result.plans.at(current.active).style : PlanStyle::Balanced;
}
PlanResult ItineraryEditor::result() const {
    PlanResult copy=current.result;
    if (ready()) copy.plans.at(current.active).stops=stops.toVector();
    return copy;
}

// 先在临时对象完成分配，成功后才改动两个栈及当前链表。
bool ItineraryEditor::commit(Snapshot next) {
    DoublyLinkedList<PlanStop> fresh;
    fill(fresh,next.result.plans.at(next.active));
    if (ready()) undoStack.push(current);
    current=std::move(next);
    stops.swap(fresh);
    redoStack.clear();
    reason.clear();
    return true;
}
bool ItineraryEditor::transfer(LinkedStack<Snapshot>& from,LinkedStack<Snapshot>& to) {
    if (from.empty()) return reject("没有可恢复的历史记录。");
    Snapshot next=from.top();
    DoublyLinkedList<PlanStop> fresh;
    fill(fresh,next.result.plans.at(next.active));
    to.push(current);
    from.pop();
    current=std::move(next);
    stops.swap(fresh);
    reason.clear();
    return true;
}
bool ItineraryEditor::plan(const UserRequest& req,PlanStyle preferred,std::string form,TravelSettings travel) {
    TravelModeScope scope(travel);
    auto data=runPlanning(req,repo,index);
    if (!data.success || data.plans.empty())
        return reject(data.warnings.empty() ? "没有可行方案。" : data.warnings.back());
    auto active=findStyle(data,preferred);
    if (active==data.plans.size()) active=0;
    return commit({req,std::move(data),active,travel,std::move(form)});
}
bool ItineraryEditor::select(PlanStyle wanted) {
    auto i=findStyle(current.result,wanted);
    if (i==current.result.plans.size()) return reject("该节奏暂时没有可行方案。");
    DoublyLinkedList<PlanStop> fresh;
    fill(fresh,current.result.plans[i]);
    current.active=i;
    stops.swap(fresh);
    reason.clear();
    return true;
}
bool ItineraryEditor::lock(const POIId& id) {
    if (!contains(id)) return reject("行程中没有该站。");
    if (has(request().mandatoryPOIIds,id)) return reject("该站已经锁定。");
    // 锁定时保持当前站序与时间，去掉没有该站的备选方案。
    auto next=current;
    next.request.mandatoryPOIIds.push_back(id);
    auto& plans=next.result.plans;
    plans.erase(std::remove_if(plans.begin(),plans.end(),[&](const Plan& p){
        return !visits(p,id);
    }),plans.end());
    next.active=findStyle(next.result,style());
    return commit(std::move(next));
}
bool ItineraryEditor::unlock(const POIId& id) {
    auto next=current;
    auto& ids=next.request.mandatoryPOIIds;
    auto it=std::find(ids.begin(),ids.end(),id);
    if (it==ids.end()) return reject("该站没有锁定。");
    ids.erase(it);
    return commit(std::move(next));
}
bool ItineraryEditor::remove(const POIId& id) { return change(id,nullptr); }
bool ItineraryEditor::replace(const POIId& id,const POIId& replacement) {
    return change(id,&replacement);
}
bool ItineraryEditor::change(const POIId& id,const POIId* replacement) {
    auto pos=stops.find([&](const PlanStop& s){return s.poiId==id;});
    if (pos==stops.size()) return reject("找不到要编辑的站点。");
    auto req=request();
    if (has(req.mandatoryPOIIds,id)) return reject("请先解除必去约束。");
    req.excludedPOIIds.push_back(id);
    if (replacement) {
        const auto* before=repo.findById(id);
        const auto* after=repo.findById(*replacement);
        if (!before || !after || before->category!=after->category)
            return reject("请选择同一类别的地点。");
        if (contains(*replacement) || has(req.excludedPOIIds,*replacement))
            return reject("新地点已在行程中或已被排除。");
        req.mandatoryPOIIds.push_back(*replacement);
    }
    // 只在请求副本中修改约束，旧链表保留到规划成功。
    // 重新规划可能改变顺序，禁止沿用原来的到离时间。
    return plan(req,style(),current.form,current.travel);
}
bool ItineraryEditor::replan() {
    TravelModeScope scope(current.travel);
    if (!ready()) return reject("请先生成行程。");
    // 逐一暂避未锁定站点，得到不同路线后恢复原始硬约束。
    // 暂避不会变成用户永久排除的地点。
    for (const auto& stop:stops.toVector()) {
        auto req=request();
        if (has(req.mandatoryPOIIds,stop.poiId)) continue;
        req.excludedPOIIds.push_back(stop.poiId);
        auto data=runPlanning(req,repo,index);
        auto i=findStyle(data,style());
        if (data.success && i<data.plans.size())
            return commit({request(),std::move(data),i,current.travel,current.form});
    }
    return reject("当前节奏下找不到不同的可行路线。");
}
} // namespace weekend
