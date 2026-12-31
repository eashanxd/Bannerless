#include <SFML/Graphics.hpp>

#include "DayNightCycle.hpp"
#include "Player.hpp"
#include "World.hpp"
#include "InventoryUI.hpp"
#include "Minimap.hpp"
#include "WaterPrompt.hpp"

#include <sstream>
#include <iomanip>
#include <cmath>
#include <random>
#include <string>
#include <vector>

int main()
{
    sf::RenderWindow window(
        sf::VideoMode({1200, 900}),
        "BannerLess");

    // here we have worked with time
    window.setFramerateLimit(60);

    // here we will create the camera
    sf::View camera = window.getDefaultView();

    // here we will intialise the classes of the various entities
    Player player;
    DayNightCycle cycle;
    sf::RectangleShape lighting(window.getDefaultView().getSize());

    constexpr std::uint32_t WORLD_SEED = 42;

    World world(WORLD_SEED);
    Minimap minimap(WORLD_SEED);

    // we here add the debugger console
    sf::Font font("C:/Windows/Fonts/consola.ttf");

    sf::Text hiddenLabel(font, "Hidden", 17);
    hiddenLabel.setFillColor({203, 255, 162});
    hiddenLabel.setOutlineColor({18, 39, 24});
    hiddenLabel.setOutlineThickness(2.f);
    const auto bounds = hiddenLabel.getLocalBounds();
    hiddenLabel.setOrigin(bounds.position + bounds.size / 2.f);
    hiddenLabel.setPosition(window.getDefaultView().getCenter() - sf::Vector2f{0.f, 57.f});

    sf::Text text(font, "", 16);
    text.setPosition({20.f, 166.f});

    sf::RectangleShape panel({360.f, 262.f});
    panel.setPosition({10.f, 160.f});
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

    // One shared frame for the entire stats panel.
    sf::Texture frameTexture("assets/sprites/royal-stats.png");
    frameTexture.setSmooth(true);
    sf::Sprite statsFrame(frameTexture);
    statsFrame.setPosition({8.f, 3.f});
    const auto frameSize = frameTexture.getSize();
    statsFrame.setScale({360.f / frameSize.x, 160.f / frameSize.y});
    constexpr float barWidth = 200.f;
    constexpr float barHeight = 14.f;

    sf::RectangleShape staminaBackground({barWidth, barHeight});
    staminaBackground.setFillColor({69, 49, 42});

    sf::RectangleShape staminaBar({barWidth, barHeight});
    staminaBar.setFillColor({76, 209, 137});

    sf::Text label(font, "", 15);
    label.setOutlineThickness(2.f);
    const std::vector<std::string> pureRagebait{
        "Have you tried surviving?",
        "Skill issue.",
        "The tutorial was optional. Apparently, so was survival.",
        "You had one job.",
        "Natural selection working as intended.",
        "The difficulty is already on easy.",
        "Your survival streak was adorable.",
        "We genuinely didn't think you'd die here.",
        "Even the developers survived this part.",
        "Consider a different genre."
    };
    std::mt19937 deathRng{std::random_device{}()};
    std::uniform_int_distribution<std::size_t> roll(0, pureRagebait.size() - 1);
    std::size_t lastMessage = pureRagebait.size();
    sf::Text death(font, "", 34);
    auto chooseDeathMessage = [&]() {
        auto index = roll(deathRng);
        while (pureRagebait.size() > 1 && index == lastMessage)
            index = roll(deathRng);
        lastMessage = index;
        death.setString(pureRagebait[index]);
        const auto bounds = death.getLocalBounds();
        death.setOrigin(bounds.position + bounds.size / 2.f);
    };
    const auto center = window.getDefaultView().getCenter();
    death.setPosition(center - sf::Vector2f{0.f, 22.f});
    sf::Text respawnHint(font, "Press R to respawn", 20);
    respawnHint.setFillColor({247, 196, 106});
    const auto hintBounds = respawnHint.getLocalBounds();
    respawnHint.setOrigin(hintBounds.position + hintBounds.size / 2.f);
    respawnHint.setPosition(center + sf::Vector2f{0.f, 26.f});
    sf::RectangleShape shade(window.getDefaultView().getSize());
    shade.setFillColor({12, 9, 15, 180});

    auto feet = [&] { return sf::Vector2f{player.getPosition().x, player.feetY()}; };
    auto& bag = player.bag;
    std::string notice;
    sf::Clock messageTime;
    InventoryUI inventory;
    bool holdingDrink=false;
    auto mouseUI = [&](sf::Vector2i pixel) {
        return window.mapPixelToCoords(pixel,window.getDefaultView());
    };
    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

            if (event->is<sf::Event::FocusLost>()) holdingDrink=false;
            if (const auto* up=event->getIf<sf::Event::MouseButtonReleased>()) {
                if (up->button==sf::Mouse::Button::Right) {
                    holdingDrink=false;
                    player.drink(0,false);
                }
            }
            if (player.alive()) {
                if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
                    const bool shift = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
                                       sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
                    const auto point=mouseUI(click->position);
                    const bool menuWasOpen=inventory.open;
                    if (click->button==sf::Mouse::Button::Right && !menuWasOpen)
                        holdingDrink=player.nearWater(world,window.mapPixelToCoords(click->position,camera));
                    inventory.click(player,point,click->button,shift);
                    if (!menuWasOpen && !inventory.open && click->button==sf::Mouse::Button::Left) {
                        if (world.hitOak(window.mapPixelToCoords(click->position,camera),feet())) {
                            notice="Apple falling!";
                            messageTime.restart();
                        }
                    }
                }
            }
            if (const auto *key =
                    event->getIf<sf::Event::KeyPressed>())
            {
                using Key = sf::Keyboard::Key;
                if (key->code == Key::Escape) {
                    if (inventory.open) inventory.toggle();
                    continue;
                }
                if (player.alive() && !inventory.open && key->code == Key::M) {
                    minimap.visible=!minimap.visible;
                    continue;
                }
                if (player.alive() && key->code == Key::H) {
                    inventory.help();
                    notice.clear();
                    continue;
                }
                if (player.alive() && key->code == Key::Tab) {
                    inventory.toggle();
                    notice.clear();
                    continue;
                }
                if (inventory.helpOpen) continue;
                if (player.alive()) {
                    const Key keys[] = {Key::Num1,Key::Num2,Key::Num3,Key::Num4,Key::Num5,Key::Num6};
                    for (int i=0; i<Loot::Bag::bar; ++i)
                        if (key->code == keys[i]) { bag.selected=i; inventory.cancel(); }
                    if (!inventory.open && key->code == Key::E) {
                        if (bag.food()<0) {
                            notice="No food";
                            messageTime.restart();
                        } else if (player.getHunger()>=100.f) {
                            notice="Already full";
                            messageTime.restart();
                        } else player.eat();
                    }
                    if (!inventory.open && key->code == Key::F) {
                        if (const auto* item=world.loot.nearest(feet())) {
                            const int kind=item->kind;
                            notice=world.loot.take(bag,feet(),TILE_PIXELS)
                                ? std::string("+1 ")+Loot::names[kind] : "Inventory full";
                            messageTime.restart();
                        } else {
                            notice="Move closer to an item";
                            messageTime.restart();
                        }
                    }
                    if (key->code == Key::Q) {
                        const int slot=inventory.dropSlot(bag,mouseUI(sf::Mouse::getPosition(window)));
                        const int kind=bag.slots[slot].kind;
                        const auto target=feet()+player.facing()*44.f;
                        const bool blocked=Tile(world.terrainAt(target)).isWater() ||
                            world.hasBushCover(target) ||
                            (world.resolve(player.feet(),target-feet()).travel-(target-feet())).lengthSquared()>1.f;
                        if (bag.slots[slot].empty()) notice="Empty slot";
                        else if (blocked || !world.loot.drop(bag,slot,target,TILE_PIXELS))
                            notice="Face open ground";
                        else notice=std::string("Dropped ")+Loot::names[kind];
                        inventory.cancel();
                        messageTime.restart();
                    }
                }
                if (inventory.open) continue;
                if (key->code == sf::Keyboard::Key::R && !player.alive())
                {
                    player.respawn();
                    world.tiger = {};
                    death.setString("");
                    world.update(player.getPosition());
                }
                if (debug && key->code == sf::Keyboard::Key::F6)
                    player.takeDamage(25);
                if (key->code == sf::Keyboard::Key::F3)
                {
                    debug = !debug;
                }
            }
        }

        // here we will check for deltatime
        const float deltatime = clock.restart().asSeconds();


        if (!window.isOpen())
            break;

        // Only accelerate the world clock. Movement still uses real time.
        const bool fastTime = debug && window.hasFocus() &&
                              sf::Keyboard::isKeyPressed(sf::Keyboard::Key::F4);
        if (!inventory.open) {
            cycle.update(deltatime * (fastTime ? 60.f : 1.f));
            player.update(deltatime, world);
            world.update(player.getPosition());
            world.updateWildlife(deltatime, player);
            world.updateApples(deltatime);
            if (player.alive()) {
                auto clear = [&](sf::Vector2f from, sf::Vector2f to) {
                    for (float x : {-14.f,14.f})
                        for (float y : {-8.f,0.f}) {
                            auto tile=world.terrainAt(to+sf::Vector2f{x,y});
                            if (Tile(tile).isWater() || tile==TileType::LilyPad) return false;
                        }
                    sf::FloatRect paws{from-sf::Vector2f{14,8},{28,8}};
                    auto step=to-from;
                    if (step==sf::Vector2f{}) step={.01f,0};
                    return world.resolve(paws,step).normal==sf::Vector2f{};
                };
                world.tiger.populate(deltatime, feet(), WORLD_SEED,
                    [&](sf::Vector2f p) { return world.terrainAt(p)==TileType::ForestGrass; }, clear);
                int bite = world.tiger.update(deltatime, feet(), player.isHidden(), clear);
                if (bite) player.takeDamage(bite);
            }
        }

        camera.setCenter(player.getPosition());
        window.setView(camera);

        // here we are going to get the mouse position and convert it to world coordinates
        const sf::Vector2i mousePixel =
            sf::Mouse::getPosition(window);

        const sf::Vector2f mouseWorld =
            window.mapPixelToCoords(mousePixel);

        const bool waterTarget=!inventory.open && window.hasFocus() &&
                               player.nearWater(world,mouseWorld);
        if (!waterTarget || !player.still() ||
            !sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)) holdingDrink=false;
        const float beforeDrink=player.getThirst();
        const bool drank=player.drink(deltatime,holdingDrink);
        if (drank) {
            holdingDrink=false;
            notice="Thirst +"+std::to_string(int(std::round(player.getThirst()-beforeDrink)));
            messageTime.restart();
        }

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

        // Tint the world in screen coordinates, leaving the cursor and UI clear.
        window.setView(window.getDefaultView());
        lighting.setFillColor(cycle.tint());
        window.draw(lighting);
        if (player.isHidden())
            window.draw(hiddenLabel);
        window.setView(camera);
        const auto aimOak = player.alive() && !inventory.open
            ? world.oakAt(mouseWorld,feet()) : std::nullopt;
        if (!inventory.open && !aimOak) window.draw(tileSelector);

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
                "Sand",
                "Unused",
                "Deep water",
                "Lily pad",
                "Floating leaves"};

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
                << "   Visible " << stats.visible << " R " << stats.rabbits << " Deer " << stats.deer << "\n"
                << "Draws: ground " << stats.terrainDraws << " plants " << stats.plantDraws << "\n"
                << "Seed " << WORLD_SEED << "   " << "\n"
                << names[static_cast<int>(stats.terrain)] << "\n"
                << "Mouse Tile " << mouseTileX
                << ", " << mouseTileY << "\n"
                << "Hit normal " << player.contact().x << ", " << player.contact().y << "\n"
                << "Facing " << player.facing().x << ", " << player.facing().y << "\n"
                << "Day " << cycle.day() << "   " << std::setfill('0')
                << std::setw(2) << cycle.hour() << ":" << std::setw(2) << cycle.minute()
                << "   " << cycle.phase() << (fastTime ? "  60x" : "");

            text.setString(out.str());

            window.setView(window.getDefaultView());

            window.draw(panel);
            window.draw(text);

            window.setView(camera);
        }

        // Update stamina bar
        const float staminaRatio = player.getStamina() / player.getMaxStamina();

        // Draw HUD
        window.setView(window.getDefaultView());

        window.draw(statsFrame);
        if (player.alive() && !inventory.open)
            minimap.draw(window,world,feet(),player.facing(),font);
        sf::Text statName(font, "", 15);
        statName.setFillColor({255, 231, 180});
        auto drawMeter = [&](float y, float fraction, sf::Color color, const std::string& name)
        {
            staminaBackground.setPosition({36.f, y});
            staminaBar.setPosition({36.f, y});
            staminaBar.setSize({barWidth * fraction, barHeight});
            staminaBar.setFillColor(color);
            window.draw(staminaBackground);
            window.draw(staminaBar);
            statName.setPosition({249.f, y - 3.f});
            statName.setString(name);
            window.draw(statName);
        };
        drawMeter(37.f, player.getHealth() / 100.f, {224, 78, 83}, "Health");
        drawMeter(63.f, player.getHunger() / 100.f, {244, 186, 73},
                  "Hunger");
        const float thirst=player.getThirst();
        const auto waterColor=thirst<=10 ? sf::Color{244,75,70} :
                              thirst<=25 ? sf::Color{255,160,63} : sf::Color{84,188,249};
        drawMeter(89.f,thirst/100.f,waterColor,thirst<=0 ? "Dehydrated" : "Thirst");
        if (waterTarget && !drank && !aimOak && thirst<100.f)
            waterPrompt(window,font,player.drinkProgress(),player.still());
        drawMeter(115.f, staminaRatio, player.isExhausted() ? sf::Color{220, 70, 70}
                                                          : sf::Color{76, 209, 137},
                  player.isExhausted() ? "Exhausted" : "Stamina");
        if (player.alive()) {
            if (!inventory.open) {
                if (aimOak) {
                    label.setString(world.oakReady(*aimOak) ? "hit the oak" : "no apples yet");
                    const auto bounds=label.getLocalBounds();
                    label.setPosition(window.getDefaultView().getCenter()+
                                      sf::Vector2f{-bounds.size.x/2.f-bounds.position.x,78.f});
                    window.draw(label);
                }
                if (const auto* item=world.loot.nearest(feet())) {
                    label.setString(std::string("[F] Pick up ")+Loot::names[item->kind]);
                    label.setPosition(window.getDefaultView().getCenter()+sf::Vector2f{-84,50});
                    window.draw(label);
                }
            }
            inventory.draw(window,font,player,mouseUI(mousePixel),
                           messageTime.getElapsedTime().asSeconds()<1.3f ? notice : "");
        }
        if (!player.alive())
        {
            // Keep the same line until respawn clears it.
            if (death.getString().isEmpty()) chooseDeathMessage();
            window.draw(shade);
            window.draw(death);
            window.draw(respawnHint);
        }

        window.setView(camera);

        window.display();
    }

    return 0;
}
