#include "Player.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>

Player::Player(){
    sprite.setScale({1.5f, 1.5f});
    sprite.setOrigin({24.f, 46.f});
    animate(0.f);
}

void Player::animate(float dt)
{
    // Atlas pairs are mirrored: left/right, down-left/down-right, up-left/up-right.
    int row = intent.y < 0 ? 3 : 0;
    if (intent.x != 0.f) {
        const int leftRow = intent.y < 0 ? 6 : intent.y > 0 ? 4 : 1;
        row = leftRow + (intent.x > 0.f);
    }

    int column = 0;
    float lift = 0.f;
    if (jumpTime < jumpDuration) {
        const float t = jumpTime / jumpDuration;
        lift = 4.f * 38.f * t * (1.f - t);
        column = t < 0.14f ? 3 : t < 0.82f ? 5 : 4;
        walkTime = 0.f;
    } else if (moved) {
        // Track a normalized cycle so switching speeds preserves the stride.
        walkTime = std::fmod(walkTime + dt * (submergedPixels ? wadingFactor : 1.f) / (running ? 0.28f : 0.44f), 1.f);
        constexpr int walk[] = {1, 0, 2, 0};
        constexpr int run[] = {3, 1, 4, 2};
        const int phase = static_cast<int>(walkTime * 4.f) % 4;
        column = running ? run[phase] : walk[phase];
    } else {
        walkTime = 0.f;
    }
    // Crop above the two transparent bottom rows. Sink only the artwork,
    // keeping the waterline at the feet and the camera on the ground.
    const int height = submergedPixels ? 46 - submergedPixels : 48;
    sprite.setTextureRect({{column * 48, row * 48}, {48, height}});
    sprite.setPosition({ground.x, feetY() - lift + submergedPixels * sprite.getScale().y});
}

void Player::draw(sf::RenderWindow& window) const{
    window.draw(sprite);
}

void Player::update(float deltatime, const World& world)
{
    using Key = sf::Keyboard::Key;
    sf::Vector2f direction{};
    if (sf::Keyboard::isKeyPressed(Key::W)) direction.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(Key::S)) direction.y += 1.f;
    if (sf::Keyboard::isKeyPressed(Key::A)) direction.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(Key::D)) direction.x += 1.f;

    const float dt = std::clamp(deltatime, 0.f, 0.1f);

    const bool space = sf::Keyboard::isKeyPressed(Key::Space);
    if (space && !spaceHeld && jumpTime >= jumpDuration)
        jumpTime = 0.f;
    spaceHeld = space;
    const bool jumping = jumpTime < jumpDuration;
    jumpTime = std::min(jumpDuration, jumpTime + dt);

    normal = {};
    moved = false;
    running = false;
    if (direction.lengthSquared() > 0.f) {
        intent = direction.normalized();
        const bool shift = sf::Keyboard::isKeyPressed(Key::LShift) ||
                           sf::Keyboard::isKeyPressed(Key::RShift);
        const sf::Vector2f start{ground.x, feetY()};
        const bool overWater = Tile(world.terrainAt(start)).isWater();
        const float speed = (shift ? runSpeed : walkSpeed) * (overWater ? wadingFactor : 1.f);
        auto motion = world.resolve(feet(), intent * speed * dt);
        if (!jumping)
            blockWaterToPad(motion, start, World::TILE_PIXELS,
                            [&](sf::Vector2f p) { return world.terrainAt(p); });
        normal = motion.normal;
        const auto before = ground;
        ground += motion.travel;
        moved = before != ground;
        running = moved && shift;
    }
    const bool airborne = jumpTime < jumpDuration;
    const auto surface = world.terrainAt({ground.x, feetY()});
    submergedPixels = !airborne && Tile(surface).isWater() ? 14 : 0;

    hidden = !running && jumpTime >= jumpDuration &&
             world.hasBushCover({ground.x, feetY()});
    sprite.setColor(hidden ? sf::Color{255, 255, 255, 85} : sf::Color::White);
    animate(dt);
}
void Player::takeDamage(int damage){
    if (damage <= 0) return;
    health -= damage;
    if(health < 0){
        health = 0;
    }
}

sf::Vector2f Player::getPosition() const
{
    return ground;
}