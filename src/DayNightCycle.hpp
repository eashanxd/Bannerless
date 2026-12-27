#pragma once

#include <cstdint>
#include <SFML/Graphics/Color.hpp>

class DayNightCycle {
public:
    void update(float deltaTime);
    const char* phase() const;
    sf::Color tint() const;

    std::uint64_t day() const { return currentDay; }
    int hour() const { return static_cast<int>(minutes) / 60; }
    int minute() const { return static_cast<int>(minutes) % 60; }
    bool isNight() const { return hour() >= 19 || hour() < 5; }

private:
    static constexpr double minutesPerDay = 24 * 60;
    static constexpr double secondsPerDay = 20 * 60;
    double minutes = 8 * 60; // Start at 08:00.
    std::uint64_t currentDay = 1;
};
