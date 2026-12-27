#pragma once

#include <SFML/Graphics.hpp>

class Player{
public:
    Player();
    void draw(sf::RenderWindow& window) const;
    void update(float deltatime);
    void takeDamage(int damage);
    [[nodiscard]] int getHealth() const { return health; }
    [[nodiscard]] sf::Vector2f getPosition() const;
private:
    sf::RectangleShape shape;
    float speed{300.f};
    float health{100.f};
};