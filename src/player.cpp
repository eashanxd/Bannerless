#include "Player.hpp"

Player::Player(){
    shape.setSize({50.0f, 50.0f});
    shape.setFillColor(sf::Color::Blue);
    shape.setPosition({400.0f, 300.0f});
    shape.setOrigin(shape.getSize() / 2.f);
}

void Player::draw(sf::RenderWindow& window) const{
    window.draw(shape);
}

void Player::update(float deltatime){
    if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)){
        shape.move({0.0f, -speed * deltatime});
    }
    if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)){
        shape.move({0.0f, speed * deltatime });
    }
    if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)){
        shape.move({-speed * deltatime, 0.0f});
    }
    if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)){
        shape.move({speed * deltatime, 0.0f});
    }
}

void Player::takeDamage(int damage){
    health -= damage;
    if(health < 0){
        health = 0;
    }
}

sf::Vector2f Player::getPosition() const
{
    return shape.getPosition();
}