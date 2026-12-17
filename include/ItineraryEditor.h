// 成员5：行程编辑
#pragma once
#include "App.h"
#include "TravelMode.h"
#include "LinkedStack.h"
#include "DoublyLinkedList.h"

namespace weekend {
// 每个编辑器对应一个浏览器会话的一种出行模式。仓库和空间索引由主程序持有。
class ItineraryEditor {
    struct Snapshot {
        UserRequest request;
        PlanResult result;
        std::size_t active=0;
        TravelSettings travel;
        std::string form; // 仅用于恢复界面中“跟大家一起”等选项
    };
    const POIRepository& repo;
    const AvlSpatialIndex& index;
    Snapshot current;
    DoublyLinkedList<PlanStop> stops;
    LinkedStack<Snapshot> undoStack,redoStack;
    std::string reason;

    bool reject(std::string message);
    bool commit(Snapshot next);
    bool transfer(LinkedStack<Snapshot>& from,LinkedStack<Snapshot>& to);
    bool contains(const POIId& id) const;
    bool change(const POIId& id, const POIId* replacement);
public:
    ItineraryEditor(const POIRepository& r,const AvlSpatialIndex& tree):repo(r),index(tree) {}
    bool plan(const UserRequest&,PlanStyle preferred=PlanStyle::Balanced,std::string form={},
              TravelSettings travel={});
    TravelMode travelMode() const { return current.travel.group; }
    bool select(PlanStyle style);
    bool lock(const POIId& id);
    bool unlock(const POIId& id);
    bool remove(const POIId& id);
    bool replace(const POIId& id,const POIId& replacement);
    bool replan();
    bool undo() { return transfer(undoStack,redoStack); }
    bool redo() { return transfer(redoStack,undoStack); }
    bool canUndo() const { return !undoStack.empty(); }
    bool canRedo() const { return !redoStack.empty(); }
    const POIRepository& repository() const { return repo; }
    bool ready() const { return current.result.success; }
    const UserRequest& request() const { return current.request; }
    const std::string& form() const { return current.form; }
    const std::string& error() const { return reason; }
    std::size_t activeIndex() const { return current.active; }
    PlanStyle style() const;
    PlanResult result() const;
};
} // namespace weekend
