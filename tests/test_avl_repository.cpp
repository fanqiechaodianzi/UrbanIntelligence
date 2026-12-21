#include "AVLTree.h"
#include "POIRepository.h"
#include "Travel.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace weekend;

static void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

int main(int argc, char* argv[]) {
    try {
        const std::string path = argc > 1 ? argv[1] : "data/tianjin_poi.csv";
        POIRepository repository;
        repository.loadCSV(path);
        const auto& pois = repository.all();
        require(!pois.empty(), "No POIs loaded");

        std::set<POIId> ids;
        for (const POI& p : pois) {
            require(ids.insert(p.id).second, "Duplicate ID: " + p.id);
            const POI* found = repository.findById(p.id);
            require(found == &p, "Repository lookup mismatch: " + p.id);
        }

        const AvlSpatialIndex index(pois);
        const std::vector<GeoPoint> centers = {
            {39.10334, 117.16101}, pois.front().location,
            pois[pois.size() / 2].location
        };
        int cases = 0;
        for (const GeoPoint& center : centers) {
            for (double radius : {0.0, 500.0, 3000.0, 6000.0, 12000.0}) {
                std::vector<POIId> expected;
                for (const POI& p : pois) {
                    if (geographicDistanceMeters(center, p.location) <= radius)
                        expected.push_back(p.id);
                }
                auto actual = index.searchNearby(center, radius);
                for (const POIId& id : actual)
                    require(repository.findById(id) != nullptr, "Unknown returned ID: " + id);
                std::sort(expected.begin(), expected.end());
                std::sort(actual.begin(), actual.end());
                require(actual == expected, "AVL/scan mismatch at radius " + std::to_string(radius));
                ++cases;
            }
        }
        require(index.searchNearby({91.0, 117.0}, 3000.0).empty(), "Invalid latitude accepted");
        require(index.searchNearby({39.0, 181.0}, 3000.0).empty(), "Invalid longitude accepted");
        require(index.searchNearby(centers.front(), std::numeric_limits<double>::infinity()).empty(),
                "Infinite radius accepted");
        std::cout << "POIs loaded: " << pois.size() << '\n'
                  << "AVL/scan comparisons passed: " << cases << '\n'
                  << "Invalid input checks passed: 3\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << '\n';
        return 1;
    }
}
//联调测试test_avl_repository.cpp CSV上怎么证明成功 全篇ai补充的一个测试
