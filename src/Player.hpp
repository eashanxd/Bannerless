#pragma once

#include <SFML/Graphics.hpp>

class World;
class Player{
public:
    Player();
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;
    void draw(sf::RenderWindow& window) const;
    void update(float deltatime, const World& world);
    sf::Vector2f facing() const { return intent; }
    sf::Vector2f contact() const { return normal; }
    [[nodiscard]] bool isHidden() const { return hidden; }
    bool walking() const { return moved; }
    sf::FloatRect feet() const {
        return {{getPosition().x - 12.f, feetY() - 12.f}, {24.f, 12.f}};
    }
    float feetY() const { return getPosition().y + 25.f; }
    void takeDamage(int damage);
    [[nodiscard]] int getHealth() const { return health; }
    [[nodiscard]] sf::Vector2f getPosition() const;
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
    int health{100};
};