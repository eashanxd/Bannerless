#include <SFML/Graphics.hpp>

#include "Player.hpp"
#include "World.hpp"

#include <sstream>
#include <iomanip>
#include <cmath>

int main()
{
    sf::RenderWindow window(
        sf::VideoMode({1200, 900}),
        "My Game");

    // here we have worked with time
    window.setFramerateLimit(60);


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

    sf::RectangleShape panel({360.f, 232.f});
    panel.setPosition({10.f, 10.f});
    panel.setFillColor({12, 18, 27, 215});

    bool debug = false;

    window.setKeyRepeatEnabled(false);

    sf::Clock timer;
    unsigned frames = 0;
    float fps = 0.f;

    constexpr float TILE_PIXELS = World::TILE_PIXELS;

    sf::RectangleShape tileSelector({TILE_PIXELS, TILE_PIXELS});

    tileSelector.setFillColor(sf::Color::Transparent);
    tileSelector.setOutlineColor(sf::Color::White);
    tileSelector.setOutlineThickness(-2.f);

    world.update(player.getPosition());
    sf::Clock clock;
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

        player.update(deltatime, world);

        world.update(player.getPosition());

        camera.setCenter(player.getPosition());
        window.setView(camera);

        // here we are going to get the mouse position and convert it to world coordinates
        const sf::Vector2i mousePixel =
            sf::Mouse::getPosition(window);

        const sf::Vector2f mouseWorld =
            window.mapPixelToCoords(mousePixel);

        const int mouseTileX = static_cast<int>(
            std::floor(mouseWorld.x / TILE_PIXELS));

        const int mouseTileY = static_cast<int>(
            std::floor(mouseWorld.y / TILE_PIXELS));

        tileSelector.setPosition({mouseTileX * TILE_PIXELS,
                                  mouseTileY * TILE_PIXELS});

        // this is where we will start the world rendering
        window.clear();

        const auto stats = world.draw(window, player);
        ++frames;


        window.draw(tileSelector);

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
                << "Draws: ground " << stats.terrainDraws << " plants " << stats.plantDraws << "\n"
                << "Seed " << WORLD_SEED << "   " << "\n"
                << names[static_cast<int>(stats.terrain)] << "\n"
                << "Mouse Tile " << mouseTileX
                << ", " << mouseTileY << "\n"
                << "Hit normal " << player.contact().x << ", " << player.contact().y << "\n"
                << "Facing " << player.facing().x << ", " << player.facing().y;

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