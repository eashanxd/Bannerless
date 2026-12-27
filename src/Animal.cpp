#include "Animal.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>

Animal::Animal(sf::Vector2f spawn, unsigned seed, Species species)
    : kind(species), home(spawn), pos(spawn), random(seed)
{
    timer = 0.5f + (random() % 200) * 0.01f;
}

void Animal::update(float dt, const World& world, sf::Vector2f player, bool hidden)
{
    dt = std::clamp(dt, 0.f, 0.05f);
    timer -= dt;
    const auto away = pos - player;
    const float alert = isDeer() ? 235.f : 165.f;
    if (!hidden && away.lengthSquared() < alert * alert) {
        mode = State::Flee;
        timer = isDeer() ? 0.85f : 0.55f;
        if (away.lengthSquared() > 0.01f) direction = away.normalized();
    } else if (timer <= 0.f) {
        if (mode == State::Rest) {
            mode = State::Wander;
            timer = 0.55f + (random() % 110) * 0.01f;
            const float angle = (random() % 628) * 0.01f;
            direction = {std::cos(angle), std::sin(angle)};
            if ((home - pos).lengthSquared() > 150.f * 150.f)
                direction = (home - pos).normalized();
        } else {
            mode = State::Rest;
            timer = (isDeer() ? 2.5f : 1.f) + (random() % 220) * 0.01f;
        }
    }
    hop = 0.f;
    if (mode == State::Rest || dt == 0.f) return;

    const bool fleeing = mode == State::Flee;
    const float speed = isDeer() ? (fleeing ? 315.f : 42.f) : (fleeing ? 232.f : 58.f);
    const float distance = speed * dt;
    const float radius = isDeer() ? 15.f : 8.f;
    const sf::FloatRect feet{pos - sf::Vector2f{radius, 7.f}, {2.f * radius, 7.f}};
    // Try angled escape routes if the straight path hits a tree or pond.
    for (float angle : {0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f}) {
        const auto heading = direction.rotatedBy(sf::degrees(angle));
        const auto step = heading * distance;
        const auto next = pos + step;
        if ((next - home).lengthSquared() > 230.f * 230.f) continue;
        bool dry = true;
        for (float x : {-radius, radius})
            for (float y : {-7.f, 0.f}) {
                const auto t = world.terrainAt(next + sf::Vector2f{x,y});
                if (Tile(t).isWater() || t == TileType::LilyPad) dry = false;
            }
        if (!dry || world.resolve(feet, step).normal != sf::Vector2f{}) continue;
        pos = next;
        stride = std::fmod(stride + distance / 48.f, 1.f);
        direction = heading;
        if (std::abs(heading.x) > 0.05f) left = heading.x < 0;
        hop = std::abs(std::sin(timer * (fleeing ? 15.f : 8.f)));
        return;
    }
}

void Animal::draw(sf::RenderWindow& window, sf::Sprite& sprite) const
{
    if (isDeer()) {
        const int frame = mode == State::Rest ? (timer > 0.6f ? 0 : 1)
                                              : (stride < 0.5f ? 2 : 3);
        sprite.setTextureRect({{frame * 32, 0}, {32, 32}});
        sprite.setOrigin({15.f, 31.f});
        sprite.setScale({left ? -2.f : 2.f, 2.f});
        sprite.setPosition({pos.x, pos.y - hop * (mode == State::Flee ? 5.f : 1.f)});
        window.draw(sprite);
        return;
    }
    sprite.setTextureRect({{hop > 0.35f ? 16 : 0, 0}, {16, 16}});
    sprite.setOrigin({8.f, 15.f});
    sprite.setScale({left ? -2.f : 2.f, 2.f});
    sprite.setPosition({pos.x, pos.y - hop * 7.f});
    window.draw(sprite);
}
