#include <SFML/Graphics.hpp>

#include "Player.hpp"
#include "World.hpp"

#include <sstream>
#include <iomanip>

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

    // we here add the debugger console
    sf::Font font("C:/Windows/Fonts/consola.ttf");

    sf::Text text(font, "", 16);
    text.setPosition({20.f, 16.f});

    sf::RectangleShape panel({340.f, 164.f});
    panel.setPosition({10.f, 10.f});
    panel.setFillColor({12, 18, 27, 215});

    bool debug = false;

    window.setKeyRepeatEnabled(false);

    sf::Clock timer;
    unsigned frames = 0;
    float fps = 0.f;

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto *key =
                    event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::F3)
                {
                    debug = !debug;
                }
            }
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

        const auto stats = world.draw(
            window, player.getPosition());
        player.draw(window);
        ++frames;

        if (timer.getElapsedTime().asSeconds() >= 0.5f)
        {
            fps = frames / timer.restart().asSeconds();
            frames = 0;
        }

        if (debug)
        {
            static constexpr const char *names[] = {
                "Grass",
                "Leaves",
                "Flowers",
                "Rocky Grass",
                "Forest Grass",
                "Purple Flowers",
                "Dry Grass",
                "Moss",
                "Dirt",
                "Dirt Path",
                "Rocky Dirt",
                "Mud",
                "Gravel",
                "Cracked Stone",
                "Mossy Stone",
                "Sand"};

            const auto p = player.getPosition();

            std::ostringstream out;

            out << std::fixed << std::setprecision(1)
                << "FPS " << fps
                << "   Frame " << deltatime * 1000 << " ms\n"
                << "World " << p.x << ", " << p.y << "\n"
                << "Tile  " << stats.tile.x
                << ", " << stats.tile.y << "\n"
                << "Chunk " << stats.chunk.x
                << ", " << stats.chunk.y << "\n"
                << "Loaded " << stats.loaded
                << "   Visible " << stats.visible << "\n"
                << "Terrain draws " << stats.draws << "\n"
                << "Seed " << WORLD_SEED << "   "
                << names[static_cast<int>(stats.terrain)];

            text.setString(out.str());

            window.setView(window.getDefaultView());

            window.draw(panel);
            window.draw(text);

            window.setView(camera);
        }

        window.display();
    }

    return 0;
}