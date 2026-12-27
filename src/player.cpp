#include "Player.hpp"
#include "World.hpp"
#include <algorithm>

Player::Player(){
    shape.setSize({50.0f, 50.0f});
    shape.setFillColor(sf::Color::Blue);
    shape.setPosition({400.0f, 300.0f});
    shape.setOrigin(shape.getSize() / 2.f);
}

void Player::draw(sf::RenderWindow& window) const{
    window.draw(shape);
}

void Player::update(float deltatime, const World& world)
{
    using Key = sf::Keyboard::Key;
    sf::Vector2f direction{};
    if (sf::Keyboard::isKeyPressed(Key::W)) direction.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(Key::S)) direction.y += 1.f;
    if (sf::Keyboard::isKeyPressed(Key::A)) direction.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(Key::D)) direction.x += 1.f;

    normal = {};
    moved = false;
    if (direction.lengthSquared() == 0.f) return;
    intent = direction.normalized();
    const auto motion = world.resolve(feet(), intent * speed * std::min(deltatime, 0.1f));
    normal = motion.normal;
    const auto before = getPosition();
    shape.move(motion.travel);
    moved = before != getPosition();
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
    return shape.getPosition();
}