#include <SFML/Graphics.hpp>

#include "Player.hpp"
#include "World.hpp"

int main()
{
    sf::RenderWindow window(
        sf::VideoMode({800, 600}),
        "My Game");

    // here we have worked with time
    window.setFramerateLimit(60);
    sf::Clock clock;

    // here we will create the camera
    sf::View camera = window.getDefaultView();

    // here we will intialise the classes of the various entities
    Player player;

    constexpr std::uint32_t WORLD_SEED = 42;

    World world(WORLD_SEED);

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        // here we will check for deltatime
        const float deltatime = clock.restart().asSeconds();

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape))
            window.close();

        if (!window.isOpen())
            break;

        player.update(deltatime);

        world.update(player.getPosition());

        camera.setCenter(player.getPosition());
        window.setView(camera);

        window.clear();

        world.draw(window);
        player.draw(window);

        window.display();
    }

    return 0;
}