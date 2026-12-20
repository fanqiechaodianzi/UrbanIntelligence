#include "Session.h"
#include "RequestIO.h"
#include <boost/json.hpp>
#include <sstream>
#include <iterator>
#include <stdexcept>

namespace weekend {
namespace json = boost::json;
namespace {
std::string field(const json::object& o,const char* key) {
    const auto& s=o.at(key).as_string();
    return std::string(s.data(),s.size());
}
PlanStyle styleOf(const std::string& value) {
    if(value=="Balanced") return PlanStyle::Balanced;
    if(value=="Relaxed") return PlanStyle::Relaxed;
    if(value=="Explorer") return PlanStyle::Explorer;
    throw std::invalid_argument("无法识别行程节奏。");
}
std::string failure(const std::string& message) {
    return json::serialize(json::object{{"success",false},{"plans",json::array{}},
        {"warnings",json::array{message}}});
}
} // namespace

std::string catalogJson(const POIRepository& repo) {
    // 与 Models.h 中 POICategory 的声明顺序一致。
    const char* names[]={"Restaurant","Cafe","Bookstore","Shopping","Park","Museum",
                         "Entertainment","HistoricSite","ScenicSpot","Other"};
    json::array out;
    for(const auto& p:repo.all()) {
        const auto i=static_cast<std::size_t>(p.category);
        if(i>=std::size(names)) continue;
        out.emplace_back(json::object{{"id", p.id},{"name", p.name},{"category", names[i]},{"address", p.address},{"location", json::object{{"latitude", p.location.latitude},{"longitude", p.location.longitude}}}});
    }
    return json::serialize(out);
}

// 一条命令对应一个 JSON。所有编辑均调用同一份 C++ 状态。
std::string executeCommand(ItineraryEditor& editor,const std::string& command) {
    try {
        const auto doc=json::parse(command);
        const auto& o=doc.as_object();
        const auto op=field(o,"op");
        bool ok=false;
        if(op=="plan") {
            std::istringstream input(json::serialize(o.at("request")));
            const auto form=o.contains("form") ? json::serialize(o.at("form").as_object()) : "{}";
            TravelSettings travel;
            auto req=readRequestJson(input,travel);
            ok=editor.plan(req,editor.style(),form,travel);
        } else if(op=="select") ok=editor.select(styleOf(field(o,"style")));
        else if(op=="lock") ok=editor.lock(field(o,"id"));
        else if(op=="unlock") ok=editor.unlock(field(o,"id"));
        else if(op=="remove") ok=editor.remove(field(o,"id"));
        else if(op=="replace") ok=editor.replace(field(o,"id"),field(o,"replacement"));
        else if(op=="replan") ok=editor.replan();
        else if(op=="undo") ok=editor.undo();
        else if(op=="redo") ok=editor.redo();
        else if(op=="current") ok=editor.ready();
        else return failure("未知的编辑命令。");
        if(!ok) return failure(editor.error().empty() ? "请先生成方案。" : editor.error());

        std::ostringstream out;
        writeResultJson(out,editor.result(),editor.repository());
        auto data=json::parse(out.str());
        auto& reply=data.as_object();
        reply["activeIndex"]=editor.activeIndex();
        reply["canUndo"]=editor.canUndo();
        reply["canRedo"]=editor.canRedo();
        reply["form"]=editor.form().empty() ? json::object{} : json::parse(editor.form());
        auto& form=reply["form"].as_object();
        form["travelMode"]=travelModeName(editor.travelMode());
        form["must"]=json::value_from(editor.request().mandatoryPOIIds);
        form["skip"]=json::value_from(editor.request().excludedPOIIds);
        return json::serialize(data);
    } catch(const std::exception& e) {
        return failure(std::string("命令或参数无效，")+e.what());
    }
}
} // namespace weekend
