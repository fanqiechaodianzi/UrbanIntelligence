#pragma once

#include <memory>
#include <vector>

#include "Models.h"

namespace weekend {

class AvlSpatialIndex {
public:
    explicit AvlSpatialIndex(const std::vector<POI>& pois);
    ~AvlSpatialIndex();//10-13 30 以及类的访问权限是课内知识，可以提问

    std::vector<POIId> searchNearby(
        const GeoPoint& center, double radiusMeters) const;

private:
    struct Node;
    using NodePtr = std::unique_ptr<Node>;
    NodePtr root_;

    static int height(const NodePtr& node);
    static void updateHeight(Node& node);
    static int balanceFactor(const Node& node);
    static NodePtr rotateLeft(NodePtr node);
    static NodePtr rotateRight(NodePtr node);
    static NodePtr insert(NodePtr node, const POI& poi);//static是ai写的，后边全是变量种类＋变量

    static void collectNearby(
        const Node* node, const GeoPoint& center, double radiusMeters,
        double minLatitude, double maxLatitude, std::vector<POIId>& result);
};

} // namespace weekend
