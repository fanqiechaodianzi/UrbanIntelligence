//成员五负责
#pragma once

#include <cmath>
#include <unordered_map>
#include <utility>
#include <stdexcept>
#include <string>

namespace weekend {

// ==========================================
// 第一部分：定义交通方式
// ==========================================

enum class TravelMode
{
    Auto,       // 智能安排
    Walk,       // 步行
    Bike,       // 骑行
    Transit,    // 公共交通
    Car         // 打车或驾车
};

// 将字符串转换为交通方式枚举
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

    throw std::invalid_argument("无法识别出行方式。");
}

// 将枚举转换为字符串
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

    default:
        return "Auto";
    }
}

// ==========================================
// 第二部分：保存全组和个人交通方式
// ==========================================

struct TravelSettings
{
    // 全组交通方式
    TravelMode group;

    // 保存个人交通方式
    std::unordered_map<std::string, TravelMode> personal;

    // 构造函数，默认智能安排
    TravelSettings(TravelMode mode = TravelMode::Auto)
        : group(mode)
    {
    }

    // 根据成员ID查找交通方式
    TravelMode forMember(const std::string& id) const
    {
        const auto it = personal.find(id);

        // 如果没有单独设置，则使用全组交通方式
        return it == personal.end()
            ? group
            : it->second;
    }
};

// ==========================================
// 第三部分：管理当前使用的交通方式
// ==========================================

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

// ==========================================
// 第四部分：估算交通耗时
// ==========================================

inline int travelMinutes(
    double meters,
    TravelMode mode
)
{
    // 距离为0，不需要移动
    if (meters <= 0)
        return 0;

    // 智能选择交通方式
    if (mode == TravelMode::Auto)
    {
        mode = meters <= 1000
            ? TravelMode::Walk
            : meters <= 3000
                ? TravelMode::Bike
                : TravelMode::Transit;
    }

    // 默认步行速度
    double speed = 4.5;

    // 额外时间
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

    // 地理直线距离乘以1.3的绕行系数
    // 根据速度计算时间，向上取整
    return static_cast<int>(
        std::ceil(
            meters * 1.3 * 60 / (1000 * speed)
        )
    ) + extra;
}

} // namespace weekend
