#include "TravelMode.h"
#include "Travel.h"
#include <cmath>
#include <algorithm>
namespace weekend
{
    constexpr double PI = 3.14159265358979323846;

    double geographicDistanceMeters(const GeoPoint& a, const GeoPoint& b)
    {
        constexpr double R = 6371000.0;
        double lat1 = a.latitude * PI / 180.0;
        double lon1 = a.longitude * PI / 180.0;
        double lat2 = b.latitude * PI / 180.0;
        double lon2 = b.longitude * PI / 180.0;
        double dLat = lat2 - lat1;
        double dLon = lon2 - lon1;
        double sinLat = sin(dLat / 2.0);
        double sinLon = sin(dLon / 2.0);
        return 2 * R * asin(sqrt(std::clamp(sinLat * sinLat + cos(lat1) * cos(lat2) * sinLon * sinLon, 0.0, 1.0)));
    }

    TravelCost estimateTravel(const GeoPoint& a, const GeoPoint& b, bool localTravel)
    {
        TravelCost res{};
        res.distanceMeters = geographicDistanceMeters(a, b);
        if (res.distanceMeters < 1e-6)
        {
            res.minutes = 0;
            return res;
        }
        // 作用域负责区分组内交通与个人通勤，保留原公共签名。
        (void)localTravel;
        TravelMode mode = TravelModeScope::current();
        res.minutes = travelMinutes(res.distanceMeters, mode);
        return res;
    }

}
