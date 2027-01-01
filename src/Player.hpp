#pragma once
#include "Hydration.hpp"
#include "Inventory.hpp"

#include <SFML/Graphics.hpp>

class World;
class Player
{
public:
    Player();
    Player(const Player &) = delete;
    Player &operator=(const Player &) = delete;
    void draw(sf::RenderWindow &window) const;
    void update(float deltatime, const World &world);
    sf::Vector2f facing() const { return intent; }
    sf::Vector2f contact() const { return normal; }
    [[nodiscard]] bool isHidden() const { return hidden; }
    bool walking() const { return moved; }
    sf::FloatRect feet() const
    {
        return {{getPosition().x - 12.f, feetY() - 12.f}, {24.f, 12.f}};
    }
    float feetY() const { return getPosition().y + 25.f; }
    bool alive() const { return health > 0; }
    float getHunger() const { return hunger; }
    float getThirst() const { return water.value(); }
    float drinkProgress() const { return water.progress(); }
    bool still() const { return !moved && jumpTime>=jumpDuration; }
    bool nearWater(const World& world,sf::Vector2f cursor) const;
    bool drink(float dt,bool holding,Hydration::Source source);
    Loot::Bag bag;
    void eat(int slot = -1);
    const sf::Texture& portraitTexture() const { return texture; }
    void respawn();
    void takeDamage(int damage);
    [[nodiscard]] int getHealth() const { return health; }
    [[nodiscard]] sf::Vector2f getPosition() const;
    [[nodiscard]] float getStamina() const { return stamina; }
    [[nodiscard]] float getMaxStamina() const { return maxStamina; }
    [[nodiscard]] bool isExhausted() const { return exhausted; }

private:
    void animate(float dt);
    sf::Texture texture{"assets/sprites/player-motion.png"};
    sf::Sprite sprite{texture};
    float walkTime{};
    sf::Vector2f intent{0.f, 1.f}, normal{};
    static constexpr float wadingFactor = 0.70f;
    int submergedPixels{};
    bool hidden{};
    bool moved{};
    sf::Vector2f ground{400.f, 300.f};
    bool running{}, spaceHeld{};
    static constexpr float jumpDuration = 0.48f;
    float jumpTime{jumpDuration};
    static constexpr float walkSpeed = 210.f, runSpeed = 360.f;

    static constexpr float jumpCost = 15.f;
    Hydration water;
    float hunger{100.f}, healthTimer{};
    int health{100};
    float stamina{100.f};

    static constexpr float maxStamina = 100.f;
    static constexpr float staminaDrain = 12.f;
    static constexpr float staminaRegen = 18.f;
    static constexpr float regenDelay = 1.5f;
    bool exhausted{false};
    static constexpr float recoveryThreshold = 25.f;

    float regenTimer{0.f};
};