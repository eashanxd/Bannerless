#include "Player.hpp"
#include "World.hpp"
#include <algorithm>
#include <cmath>

Player::Player()
{
    sprite.setScale({1.5f, 1.5f});
    sprite.setOrigin({24.f, 46.f});
    animate(0.f);
}

void Player::animate(float dt)
{
    // Atlas pairs are mirrored: left/right, down-left/down-right, up-left/up-right.
    int row = intent.y < 0 ? 3 : 0;
    if (intent.x != 0.f)
    {
        const int leftRow = intent.y < 0 ? 6 : intent.y > 0 ? 4
                                                            : 1;
        row = leftRow + (intent.x > 0.f);
    }

    int column = 0;
    float lift = 0.f;
    if (jumpTime < jumpDuration)
    {
        const float t = jumpTime / jumpDuration;
        lift = 4.f * 38.f * t * (1.f - t);
        column = t < 0.14f ? 3 : t < 0.82f ? 5
                                           : 4;
        walkTime = 0.f;
    }
    else if (moved)
    {
        // Track a normalized cycle so switching speeds preserves the stride.
        walkTime = std::fmod(walkTime + dt * (submergedPixels ? wadingFactor : 1.f) / (running ? 0.28f : 0.44f), 1.f);
        constexpr int walk[] = {1, 0, 2, 0};
        constexpr int run[] = {3, 1, 4, 2};
        const int phase = static_cast<int>(walkTime * 4.f) % 4;
        column = running ? run[phase] : walk[phase];
    }
    else
    {
        walkTime = 0.f;
    }
    // Crop above the two transparent bottom rows. Sink only the artwork,
    // keeping the waterline at the feet and the camera on the ground.
    const int height = submergedPixels ? 46 - submergedPixels : 48;
    sprite.setTextureRect({{column * 48, row * 48}, {48, height}});
    sprite.setPosition({ground.x, feetY() - lift + submergedPixels * sprite.getScale().y});
}

void Player::draw(sf::RenderWindow &window) const
{
    if (drinkProgress()>0) {
        // Lean from the feet and take two small sips.
        auto pose=sprite;
        const float lean=std::sin(3.14159265f*drinkProgress())*
                         (10.f-3.f*std::cos(12.56637f*drinkProgress()));
        pose.setRotation(sf::degrees(intent.x<0 ? -lean : lean));
        window.draw(pose);
    } else window.draw(sprite);
}

void Player::update(float deltatime, const World &world)
{
    if (!alive()) return;
    using Key = sf::Keyboard::Key;
    sf::Vector2f direction{};
    if (sf::Keyboard::isKeyPressed(Key::W))
        direction.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(Key::S))
        direction.y += 1.f;
    if (sf::Keyboard::isKeyPressed(Key::A))
        direction.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(Key::D))
        direction.x += 1.f;

    const float dt = std::clamp(deltatime, 0.f, 0.1f);

    const bool space = sf::Keyboard::isKeyPressed(Key::Space);
    const bool launch = space && !spaceHeld && jumpTime >= jumpDuration &&
                        !exhausted && stamina >= jumpCost;
    if (launch)
    {
        jumpTime = 0.f;
        stamina -= jumpCost;
        regenTimer = regenDelay;
    }
    spaceHeld = space;
    const bool jumping = jumpTime < jumpDuration;
    jumpTime = std::min(jumpDuration, jumpTime + dt);

    normal = {};
    moved = false;
    running = false;
    if (direction.lengthSquared() > 0.f)
    {
        intent = direction.normalized();
        const bool shift = water.canSprint() && !exhausted && stamina > 0.f &&
                           (sf::Keyboard::isKeyPressed(Key::LShift) ||
                            sf::Keyboard::isKeyPressed(Key::RShift));
        const sf::Vector2f start{ground.x, feetY()};
        const bool overWater = Tile(world.terrainAt(start)).isWater();
        const float speed = (shift ? runSpeed : walkSpeed) * (overWater ? wadingFactor : 1.f);
        auto motion = world.resolve(feet(), intent * speed * dt);
        if (!jumping)
            blockWaterToPad(motion, start, World::TILE_PIXELS,
                            [&](sf::Vector2f p)
                            { return world.terrainAt(p); });
        normal = motion.normal;
        const auto before = ground;
        ground += motion.travel;
        moved = before != ground;
        running = moved && shift;
    }

    if (running)
    {
        stamina -= staminaDrain * dt;
        stamina = std::max(0.f, stamina);

        regenTimer = regenDelay;
    }
    else if (!launch)
    {
        const float recoveryTime = std::max(0.f, dt - regenTimer);
        regenTimer = std::max(0.f, regenTimer - dt);

        if (regenTimer <= 0.f)
        {
            stamina += staminaRegen * recoveryTime * water.recovery() * (hunger > 0.f ? 1.f : 0.5f);
            stamina = std::min(maxStamina, stamina);
        }
    }

    if (stamina <= 0.f)
    {
        exhausted = true;
    }
    else if (stamina >= recoveryThreshold)
    {
        exhausted = false;
    }

    // Keep starvation and dehydration on independent damage clocks.
    const int dehydration=water.tick(dt,moved,running);
    if (dehydration) health=std::max(0,health-dehydration);
    const float drain = running ? 0.28f : moved ? 0.14f : 0.06f;
    hunger = std::max(0.f, hunger - drain * dt);
    if (hunger <= 0.f)
    {
        healthTimer += dt;
        if (healthTimer >= 2.f) takeDamage(2);
    }
    else if (!moved && !jumping && water.value()>0 && hunger >= 60.f && health < 100)
    {
        healthTimer += dt;
        if (healthTimer >= 2.f)
        {
            ++health;
            healthTimer -= 2.f;
        }
    }
    else healthTimer = 0.f;

    const bool airborne = jumpTime < jumpDuration;
    const auto surface = world.terrainAt({ground.x, feetY()});
    submergedPixels = !airborne && Tile(surface).isWater() ? 14 : 0;

    hidden = !running && jumpTime >= jumpDuration &&
             world.hasBushCover({ground.x, feetY()});
    sprite.setColor(hidden ? sf::Color{255, 255, 255, 85} : sf::Color::White);
    animate(dt);
}
bool Player::nearWater(const World& world,sf::Vector2f cursor) const
{
    const auto offset=cursor-sf::Vector2f{ground.x,feetY()};
    constexpr float reach=World::TILE_PIXELS*1.75f;
    return alive() && offset.lengthSquared()<=reach*reach &&
           Tile(world.terrainAt(cursor)).isWater();
}

bool Player::drink(float dt,bool holding,Hydration::Source source)
{
    return water.drink(std::clamp(dt,0.f,0.1f),alive() && still() && holding,source);
}

void Player::eat(int slot)
{
    if (!alive() || hunger >= 100.f) return;
    if (slot == -1) slot = bag.food();
    if (!bag.edible(slot)) return;
    auto& food = bag.slots[slot];
    hunger = std::min(100.f, hunger + float(Loot::nutrition[food.kind]));
    food.removeOne();
    healthTimer = 0.f;
}

void Player::respawn()
{
    if (alive()) return;
    ground = {400.f, 300.f};
    intent = {0.f, 1.f};
    normal = {};
    health = 100;
    hunger = 100.f;
    water = {};
    stamina = maxStamina;
    healthTimer = regenTimer = walkTime = 0.f;
    jumpTime = jumpDuration;
    hidden = running = moved = exhausted = false;
    spaceHeld = true;
    submergedPixels = 0;
    sprite.setColor(sf::Color::White);
    animate(0.f);
}

void Player::takeDamage(int damage)
{
    if (damage <= 0)
        return;
    healthTimer = 0.f;
    health -= damage;
    if (health < 0)
    {
        health = 0;
    }
}

sf::Vector2f Player::getPosition() const
{
    return ground;
}