#pragma once
#include <SFML/Graphics.hpp>
#include <random>

class World;

class Animal {
public:
    enum class State { Rest, Wander, Flee };
    enum class Species { Rabbit, Deer };
    Animal(sf::Vector2f spawn, unsigned seed, Species species);
    bool isDeer() const { return kind == Species::Deer; }
    void update(float dt, const World& world, sf::Vector2f player, bool hidden);
    void draw(sf::RenderWindow& window, sf::Sprite& sprite) const;
    sf::Vector2f position() const { return pos; }
    State state() const { return mode; }

private:
    Species kind;
    float stride{};
    sf::Vector2f home, pos, direction{1.f, 0.f};
    std::minstd_rand random;
    State mode{State::Rest};
    float timer{}, hop{};
    bool left{};
};
