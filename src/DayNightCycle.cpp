#include "DayNightCycle.hpp"
#include <cmath>

void DayNightCycle::update(float deltaTime)
{
    if (deltaTime <= 0.f || !std::isfinite(deltaTime))
        return;

    minutes += deltaTime * (minutesPerDay / secondsPerDay);
    if (minutes >= minutesPerDay) {
        currentDay += static_cast<std::uint64_t>(minutes / minutesPerDay);
        minutes = std::fmod(minutes, minutesPerDay);
    }
}

const char* DayNightCycle::phase() const
{
    if (isNight()) return "Night";
    if (hour() < 7) return "Sunrise";
    if (hour() >= 17) return "Sunset";
    return "Daytime";
}

sf::Color DayNightCycle::tint() const
{
    struct Stop { double hour; sf::Color color; };
    // Matching midnight colours keep the day boundary seamless.
    static const Stop stops[] = {
        { 0, {  8,  16,  54, 177}},
        { 4, { 14,  28,  73, 163}},
        { 5, { 71,  83, 142, 116}},
        { 6, {255, 158,  96,  68}},
        { 7, {255, 214, 150,   0}},
        {17, {255, 214, 150,   0}},
        {18, {255, 121,  52,  85}},
        {19, { 78,  54, 128, 119}},
        {20, { 26,  39,  92, 150}},
        {24, {  8,  16,  54, 177}}
    };
    const double now = minutes / 60.0;
    const Stop* previous = &stops[0];
    for (const auto& next : stops) {
        if (now < next.hour) {
            const double t = (now - previous->hour) / (next.hour - previous->hour);
            const double blend = t * t * (3.0 - 2.0 * t);
            const auto mix = [blend](int a, int b) {
                return static_cast<std::uint8_t>(std::lround(a + (b - a) * blend));
            };
            const auto a = previous->color;
            const auto b = next.color;
            return {mix(a.r,b.r), mix(a.g,b.g), mix(a.b,b.b), mix(a.a,b.a)};
        }
        previous = &next;
    }
    return stops[0].color;
}
