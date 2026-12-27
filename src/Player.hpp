#pragma once

#include <SFML/Graphics.hpp>

class World;
class Player{
public:
    Player();
    void draw(sf::RenderWindow& window) const;
    void update(float deltatime, const World& world);
    sf::Vector2f facing() const { return intent; }
    sf::Vector2f contact() const { return normal; }
    bool walking() const { return moved; }
    sf::FloatRect feet() const {
        return {{getPosition().x - 12.f, feetY() - 12.f}, {24.f, 12.f}};
    }
    float feetY() const { return shape.getPosition().y + shape.getSize().y / 2.f; }
    void takeDamage(int damage);
    [[nodiscard]] int getHealth() const { return health; }
    [[nodiscard]] sf::Vector2f getPosition() const;
private:
    sf::RectangleShape shape;
    sf::Vector2f intent{0.f, 1.f}, normal{};
    bool moved{};
    float speed{300.f};
    int health{100};
};