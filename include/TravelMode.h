#pragma once
#include <cmath>
#include <utility>
#include <unordered_map>
#include <stdexcept>
#include <string>

namespace weekend {

    enum class TravelMode
    {
        Auto,
        Walk,
        Bike,
        Transit,
        Car
    };

    inline TravelMode parseTravelMode(const std::string& name)
    {
        if (name == "Auto")
            return TravelMode::Auto;
        if (name == "Walk")
            return TravelMode::Walk;
        if (name == "Bike")
            return TravelMode::Bike;
        if (name == "Transit")
            return TravelMode::Transit;
        if (name == "Car")
            return TravelMode::Car;
        throw std::invalid_argument("无法识别出行方式");
    }

    inline const char* travelModeName(TravelMode mode)
    {
        switch (mode)
        {
        case TravelMode::Walk:
            return "Walk";
        case TravelMode::Bike:
            return "Bike";
        case TravelMode::Transit:
            return "Transit";
        case TravelMode::Car:
            return "Car";
        case TravelMode::Auto:
            return "Auto";
        default:
            return "Auto";
        }
    }

    struct TravelSettings
    {
        TravelMode group;
        std::unordered_map<std::string, TravelMode> personal;

        TravelSettings(TravelMode mode = TravelMode::Auto)
            : group(mode)
        {
        }

        TravelMode forMember(const std::string& id) const
        {
            auto it = personal.find(id);
            return it == personal.end() ? group : it->second;
        }
    };

class TravelModeScope
{
private:

    inline static thread_local
        const TravelModeScope* active = nullptr;

    const TravelModeScope* previous;

    const TravelSettings settings;

public:

    explicit TravelModeScope(TravelSettings modes)
        : previous(active),
          settings(std::move(modes))
    {
        active = this;
    }

    // 离开当前作用域时恢复之前的交通方式
    ~TravelModeScope()
    {
        active = previous;
    }

    TravelModeScope(const TravelModeScope&) = delete;

    TravelModeScope& operator=(
        const TravelModeScope&
    ) = delete;

    // 获取当前交通方式
    static TravelMode current()
    {
        return active
            ? active->settings.group
            : TravelMode::Auto;
    }

    // 获取指定成员的交通方式
    static TravelMode forMember(const std::string& id)
    {
        return active
            ? active->settings.forMember(id)
            : TravelMode::Auto;
    }
};

    inline int travelMinutes(double meters, TravelMode mode)
    {
        if (meters <= 0)
            return 0;

        if (mode == TravelMode::Auto)
        {
            if (meters <= 1000)
                mode = TravelMode::Walk;
            else if (meters <= 3000)
                mode = TravelMode::Bike;
            else
                mode = TravelMode::Transit;
        }

        double speed = 4.5;
        int extra = 0;
        switch (mode)
        {
        case TravelMode::Bike:
            speed = 12;
            extra = 2;
            break;
        case TravelMode::Transit:
            speed = 20;
            extra = 10;
            break;
        case TravelMode::Car:
            speed = 30;
            extra = 5;
            break;
        default:
            break;
        }
        return static_cast<int>(std::ceil(meters * 1.3 * 60 / (1000 * speed))) + extra;
    }

}
