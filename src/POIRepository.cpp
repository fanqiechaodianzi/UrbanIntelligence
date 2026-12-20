#include "POIRepository.h"

#include "DataLoader.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

namespace weekend {

void POIRepository::loadCSV(const std::string& filename) {
    // 先在局部变量中完成读取与索引构建，成功后再整体替换，避免加载失败时破坏旧数据。
    std::vector<POI> newPois = detail::loadPOIsFromCSV(filename);
    HashTable<POIId, std::size_t> newIdToIndex;
    std::array<std::vector<POIId>, categoryCount_> newCategoryIndex{};

    for (std::size_t i = 0; i < newPois.size(); ++i) {
        const POI& poi = newPois[i];
        if (!newIdToIndex.insert(poi.id, i)) {
            // DataLoader 已经去重；这里保留二次防护，避免索引与线性表不一致。
            continue;
        }

        const std::size_t categoryIndex = static_cast<std::size_t>(poi.category);
        if (categoryIndex < categoryCount_) {
            newCategoryIndex[categoryIndex].push_back(poi.id);
        }
    }

    pois_ = std::move(newPois);
    idToIndex_ = std::move(newIdToIndex);
    categoryIndex_ = std::move(newCategoryIndex);
}

const std::vector<POI>& POIRepository::all() const {  // 【课内知识 START】顺序表：返回全部地点
    return pois_;
}  // 【课内知识 END】

const POI* POIRepository::findById(const POIId& id) const {
    const std::size_t* index = idToIndex_.find(id);
    if (index == nullptr || *index >= pois_.size()) return nullptr;
    return &pois_[*index];
}

bool POIRepository::containsCaseInsensitiveAscii(const std::string& text,  // 【课内知识 START】串的暴力匹配（BF）：逐位置尝试比较
                                                 const std::string& keyword) {
    if (keyword.empty()) return true;

    auto asciiLower = [](unsigned char ch) {
        return static_cast<unsigned char>(std::tolower(ch));
    };

    if (keyword.size() > text.size()) return false;
    for (std::size_t start = 0; start + keyword.size() <= text.size(); ++start) {
        bool matches = true;
        for (std::size_t offset = 0; offset < keyword.size(); ++offset) {
            if (asciiLower(static_cast<unsigned char>(text[start + offset])) !=
                asciiLower(static_cast<unsigned char>(keyword[offset]))) {
                matches = false;
                break;
            }
        }
        if (matches) return true;
    }
    return false;
}  // 【课内知识 END】

std::vector<POIId> POIRepository::findByName(const std::string& keyword) const {  // 【课内知识 START】顺序遍历：按名称搜索
    std::vector<POIId> result;
    if (keyword.empty()) return result;

    for (const POI& poi : pois_) {
        if (containsCaseInsensitiveAscii(poi.name, keyword)) {
            result.push_back(poi.id);
        }
    }
    return result;
}  // 【课内知识 END】

std::vector<POIId> POIRepository::findByCategory(POICategory category) const {  // 【课内知识 START】顺序表：按类别下标访问
    const std::size_t index = static_cast<std::size_t>(category);
    if (index >= categoryCount_) return {};
    return categoryIndex_[index];
}  // 【课内知识 END】

} // namespace weekend
