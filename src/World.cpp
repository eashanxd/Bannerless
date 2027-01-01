#include "Tools.hpp"
#include "Placement.hpp"
#include "World.hpp"
#include "Player.hpp"
#include <algorithm>
#include <cmath>

World::World(std::uint32_t seed)
    : terrainTexture("assets/tilesets/terrain.png"),
      vegetationTexture("assets/tilesets/vegetation.png"),
      worldSeed(seed),
      terrainGenerator(seed)
{
    terrainTexture.setSmooth(false);
    vegetationTexture.setSmooth(false);
}

World::RenderChunk::RenderChunk(
    int x,
    int y,
    const TerrainGenerator &generator)
    : data(x, y, generator)
{
    constexpr float s = TILE_SIZE * TILE_SCALE;
    constexpr float t = TILE_SIZE;

    mesh.resize(Chunk::SIZE * Chunk::SIZE * 6);

    for (int j = 0; j < Chunk::SIZE; ++j)
    {
        for (int i = 0; i < Chunk::SIZE; ++i)
        {
            const int id =
                static_cast<int>(data.getTile(i, j).getType());

            // Texture coordinates
            const float u = (id % TILESET_COLUMNS) * t;
            const float v = (id / TILESET_COLUMNS) * t;

            // World coordinates
            const float left = (x * Chunk::SIZE + i) * s;
            const float top = (y * Chunk::SIZE + j) * s;

            // Starting vertex index
            const auto k = 6 * (j * Chunk::SIZE + i);

            // First triangle
            mesh[k] = {
                {left, top},
                sf::Color::White,
                {u, v}};

            mesh[k + 1] = {
                {left + s, top},
                sf::Color::White,
                {u + t, v}};

            mesh[k + 2] = {
                {left, top + s},
                sf::Color::White,
                {u, v + t}};

            // Second triangle
            mesh[k + 3] = mesh[k + 2];
            mesh[k + 4] = mesh[k + 1];

            mesh[k + 5] = {
                {left + s, top + s},
                sf::Color::White,
                {u + t, v + t}};
        }
    }
}

World::Stats World::draw(sf::RenderWindow &window,
                         const Player& actor) const
{
    const sf::Vector2f player{actor.getPosition().x, actor.feetY()};
    Stats stats{};

    stats.loaded = chunks.size();

    constexpr float pixels = TILE_SIZE * TILE_SCALE;

    stats.tile = {
        static_cast<int>(std::floor(player.x / pixels)),
        static_cast<int>(std::floor(player.y / pixels))};

    stats.chunk = {
        static_cast<int>(std::floor(player.x / CHUNK_PIXELS)),
        static_cast<int>(std::floor(player.y / CHUNK_PIXELS))};

    stats.terrain = terrainAt(player);

    const auto &view = window.getView();

    const sf::FloatRect visible(
        view.getCenter() - view.getSize() / 2.f,
        view.getSize());

    sf::RenderStates states;
    states.texture = &terrainTexture;

    constexpr float size = CHUNK_PIXELS;

    for (const auto &[pos, chunk] : chunks)
    {
        const sf::FloatRect bounds(
            {pos.x * size, pos.y * size},
            {size, size});

        if (visible.findIntersection(bounds))
        {
            ++stats.visible;

            window.draw(chunk.mesh, states);

            ++stats.terrainDraws;
        }
    }


    sf::VertexArray ores(sf::PrimitiveType::Triangles);
    const auto lo=Building::cell(visible.position),hi=Building::cell(visible.position+visible.size);
    for(int y=lo.second;y<=hi.second;++y) for(int x=lo.first;x<=hi.first;++x) {
        Building::Cell c{x,y};
        const auto kind=deposit(c);
        if(kind!=Loot::Count) Loot::icon(ores,kind,Building::center(c),depositScale(c));
    }
    if(ores.getVertexCount()) window.draw(ores,sf::RenderStates(&Loot::sheet()));
    layout.render(window,visible);
    loot.draw(window);
    sf::Sprite sprite(vegetationTexture);

    constexpr int WIDTH = 32;
    constexpr int HEIGHT = 48;
    constexpr int COLUMNS = 4;

    sprite.setScale({float(TILE_SCALE), float(TILE_SCALE)});
    std::vector<const Vegetation*> plants;
    sprite.setOrigin({16.f, 48.f});

    for (const auto &[pos, chunk] : chunks)
    {
        for (const auto &plant : chunk.data.getVegetation())
        {
            sprite.setTextureRect({{0, 0}, {WIDTH, HEIGHT}});
            sprite.setPosition(plant.getPosition() * pixels);
            if (visible.findIntersection(sprite.getGlobalBounds()))
                plants.push_back(&plant);
        }
    }

    std::sort(plants.begin(), plants.end(), [](const auto* a, const auto* b) {
        const auto p = a->getPosition(), q = b->getPosition();
        return p.y == q.y ? p.x < q.x : p.y < q.y;
    });

    // Merge the player and nearby animals into the vegetation depth order.
    sf::Sprite bunny(rabbitTexture), deer(deerTexture);
    struct Actor { float y; const Animal* animal; bool predator=false; const Building::Object* object=nullptr; sf::Vector2f site{}; };
    std::vector<Actor> actors{{actor.feetY(), nullptr}};
    for (const auto& [c,object]: settlement.objects) {
        const auto site=Building::center(c);
        if (visible.findIntersection(Building::bounds(c)))
            actors.push_back({site.y+24,nullptr,false,&object,site});
    }
    if (tiger.active) actors.push_back({tiger.pos.y,nullptr,true});
    for (const auto& entry : chunks)
        for (const auto& animal : entry.second.animals) {
            const auto p = animal.position();
            if (visible.findIntersection(sf::FloatRect({p.x-34.f,p.y-70.f},{68.f,70.f}))) {
                actors.push_back({p.y, &animal});
                if (animal.isDeer()) ++stats.deer; else ++stats.rabbits;
            }
        }
    std::sort(actors.begin(), actors.end(), [](const Actor& a, const Actor& b) {
        return a.y < b.y;
    });
    auto next = actors.begin();
    auto drawNext = [&]() {
        if (next->animal) next->animal->draw(window, next->animal->isDeer() ? deer : bunny);
        else if (next->predator) tiger.draw(window);
        else if (next->object) Building::draw(window,*next->object,next->site);
        else actor.draw(window);
        ++next;
    };
    for (const auto* plant : plants)
    {
        const auto base = plant->getPosition() * pixels;
        while (next != actors.end() && next->y < base.y) drawNext();
        const int id = static_cast<int>(plant->getType());
        sprite.setTextureRect({{(id % COLUMNS) * WIDTH, (id / COLUMNS) * HEIGHT},
                               {WIDTH, HEIGHT}});
        sprite.setRotation(sf::degrees(0.f));
        if (plant->getType()==VegetationType::Oak) {
            auto it=oaks.find(oakKey(base));
            if (it!=oaks.end() && it->second.shake>0.f) {
                const float t=1.f-it->second.shake/0.25f;
                sprite.setRotation(sf::degrees(4.f*(1.f-t)*std::sin(12.56637f*t)));
            }
        }
        sprite.setPosition(base);
        window.draw(sprite);
        ++stats.plantDraws;
    }
    while (next != actors.end()) drawNext();
    drawApples(window);
    return stats;
}

void World::updateWildlife(float dt, const Player& player)
{
    const sf::Vector2f feet{player.getPosition().x, player.feetY()};
    for (auto& entry : chunks)
        for (auto& animal : entry.second.animals)
            animal.update(dt, *this, feet, player.isHidden());
}

void World::update(sf::Vector2f playerPosition)
{
    const int playerChunkX = static_cast<int>(
        std::floor(playerPosition.x / CHUNK_PIXELS));

    const int playerChunkY = static_cast<int>(
        std::floor(playerPosition.y / CHUNK_PIXELS));

    for (int y = playerChunkY - RENDER_DISTANCE;
         y <= playerChunkY + RENDER_DISTANCE; ++y)
    {
        for (int x = playerChunkX - RENDER_DISTANCE;
             x <= playerChunkX + RENDER_DISTANCE; ++x)
        {
            ChunkPosition position{x, y};

            auto [it, added] = chunks.try_emplace(position, x, y, terrainGenerator);
            if (!added) continue;

            // Each home chunk owns its animals. Recreate the same spawn sites on reload.
            auto& chunk = it->second;
            std::seed_seq key{worldSeed, unsigned(x), unsigned(y), 837u};
            std::mt19937 rng(key);
            auto itemSeed = rng;
            loot.load(chunk.data, itemSeed(), TILE_PIXELS);
            for(int i=0;i<Chunk::SIZE;++i) for(int j=0;j<Chunk::SIZE;++j) {
                auto change=harvest.find({x*Chunk::SIZE+i,y*Chunk::SIZE+j});
                if(change!=harvest.end()) applyHarvest(chunk,change->first,change->second);
            }
            const unsigned count = 1 + rng() % 2;
            for (int attempt = 0; attempt < 24 && chunk.animals.size() < count; ++attempt) {
                const int i = 3 + rng() % (Chunk::SIZE - 6);
                const int j = 3 + rng() % (Chunk::SIZE - 6);
                const auto tile = chunk.data.getTile(i,j).getType();
                if (tile != TileType::Grass && tile != TileType::Flowers &&
                    tile != TileType::PurpleFlowers) continue;
                const sf::Vector2f site{x * Chunk::SIZE + i + 0.5f, y * Chunk::SIZE + j + 0.5f};
                const auto& plants = chunk.data.getVegetation();
                if (std::any_of(plants.begin(), plants.end(), [&](const auto& plant) {
                    return (plant.getPosition() - site).lengthSquared() < 2.f;
                })) continue;
                const auto spawn = site * TILE_PIXELS;
                if (!chunk.animals.empty() &&
                    (chunk.animals.front().position() - spawn).lengthSquared() < 96.f*96.f) continue;
                chunk.animals.emplace_back(spawn, rng(), Animal::Species::Rabbit);
            }

            // A pair shares a small grazing area. Keep rabbit spawns independent.
            const bool starter = x == 0 && y == 0;
            if (!starter && rng() % 4 != 0) continue;
            std::optional<sf::Vector2f> first;
            for (int attempt = 0; attempt < 80; ++attempt) {
                const int i = 3 + rng() % (Chunk::SIZE - 6);
                const int j = 3 + rng() % (Chunk::SIZE - 6);
                const auto tile = chunk.data.getTile(i,j).getType();
                if (tile != TileType::Grass && tile != TileType::DryGrass &&
                    tile != TileType::Flowers && tile != TileType::PurpleFlowers) continue;
                const sf::Vector2f site{x * Chunk::SIZE + i + 0.5f, y * Chunk::SIZE + j + 0.5f};
                const auto spawn = site * TILE_PIXELS;
                if (first && (*first - spawn).lengthSquared() > 192.f * 192.f) continue;
                const auto& plants = chunk.data.getVegetation();
                if (std::any_of(plants.begin(), plants.end(), [&](const auto& plant) {
                    return (plant.getPosition() - site).lengthSquared() < 2.f;
                })) continue;
                if (std::any_of(chunk.animals.begin(), chunk.animals.end(), [&](const auto& a) {
                    return (a.position() - spawn).lengthSquared() < 80.f * 80.f;
                })) continue;
                chunk.animals.emplace_back(spawn, rng(), Animal::Species::Deer);
                if (first) break;
                first = spawn;
            }
        }
    }

    // Unload distant chunks
    for (auto it = chunks.begin(); it != chunks.end();)
    {
        const ChunkPosition &position = it->first;

        if (std::abs(position.x - playerChunkX) > RENDER_DISTANCE ||
            std::abs(position.y - playerChunkY) > RENDER_DISTANCE)
        {
            loot.unload(position.x, position.y);
            it = chunks.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

TileType World::terrainAt(sf::Vector2f point) const
{
    auto changed=harvest.find(Building::cell(point));
    if(changed!=harvest.end() && changed->second.mined) return TileType::Dirt;
    const int x = static_cast<int>(std::floor(point.x / TILE_PIXELS));
    const int y = static_cast<int>(std::floor(point.y / TILE_PIXELS));
    const int lx = (x % Chunk::SIZE + Chunk::SIZE) % Chunk::SIZE;
    const int ly = (y % Chunk::SIZE + Chunk::SIZE) % Chunk::SIZE;
    const auto chunk = chunks.find({(x-lx)/Chunk::SIZE, (y-ly)/Chunk::SIZE});
    if (chunk == chunks.end()) return terrainGenerator.getTileType(x, y);
    return chunk->second.data.getTile(lx, ly).getType();
}

bool World::hasBushCover(sf::Vector2f feet) const
{
    const auto point = feet / TILE_PIXELS;
    // A bush can extend into the next chunk.
    for (const auto& entry : chunks)
        for (const auto& plant : entry.second.data.getVegetation())
            if (plant.covers(point)) return true;
    return false;
}

Motion World::resolve(sf::FloatRect feet, sf::Vector2f delta) const
{
    std::vector<sf::FloatRect> nearby;
    for (const auto& item : chunks) {
        for (const auto& plant : item.second.data.getVegetation()) {
            if (plant.getType()==VegetationType::Bush) continue;
            const auto base = plant.getPosition() * TILE_PIXELS;
            if (std::abs(base.x - feet.position.x) > 64 + std::abs(delta.x) ||
                std::abs(base.y - feet.position.y) > 64 + std::abs(delta.y)) continue;
            nearby.push_back(Placement::trunk(plant.getType(),base,TILE_SCALE));
        }
    }
    for (const auto& entry:settlement.objects) {
        auto offset=Building::center(entry.first)-feet.position;
        if (std::abs(offset.x)<64+std::abs(delta.x) && std::abs(offset.y)<64+std::abs(delta.y))
            nearby.push_back(Building::bounds(entry.first));
    }
    const auto lo=Building::cell(feet.position+sf::Vector2f{std::min(0.f,delta.x),std::min(0.f,delta.y)});
    const auto hi=Building::cell(feet.position+feet.size+sf::Vector2f{std::max(0.f,delta.x),std::max(0.f,delta.y)});
    for(int y=lo.second;y<=hi.second;++y) for(int x=lo.first;x<=hi.first;++x)
        if(layout.blocked({x,y})) nearby.push_back(Building::bounds({x,y}));
    return slide(feet, delta, nearby);
}
const Vegetation* World::plantAt(sf::Vector2f cursor) const
{
    // Match the frontmost opaque vegetation pixel, not the empty atlas corners.
    const Vegetation* front=nullptr;
    sf::Vector2f base{};
    for (const auto& entry:chunks) {
        for (const auto& plant:entry.second.data.getVegetation()) {
            const auto p=plant.getPosition()*TILE_PIXELS;
            const auto local=(cursor-p)/float(TILE_SCALE)+sf::Vector2f{16,48};
            if (local.x<0 || local.x>=32 || local.y<0 || local.y>=48) continue;
            if (front && (p.y<base.y || (p.y==base.y && p.x<base.x))) continue;
            const unsigned id=static_cast<unsigned>(plant.getType());
            if (!plantMask.getPixel({(id%4)*32+unsigned(local.x),(id/4)*48+unsigned(local.y)}).a)
                continue;
            front=&plant;
            base=p;
        }
    }
    return front;
}

std::optional<sf::Vector2f> World::oakAt(sf::Vector2f cursor, sf::Vector2f feet) const {
    const auto* front=plantAt(cursor);
    if(!front) return std::nullopt;
    const auto base=front->getPosition()*TILE_PIXELS;
    if (front->getType()!=VegetationType::Oak ||
        (base-feet).lengthSquared()>84.f*84.f) return std::nullopt;
    return base;
}

sf::Vector2f World::landingPoint(sf::Vector2f base, sf::Vector2f feet) const
{
    const float side=feet.x<base.x ? 1.f : -1.f;
    const sf::Vector2f choices[]={{40*side,25},{-40*side,25},{0,44},
                                  {47*side,0},{-47*side,0},{0,22}};
    for (auto offset:choices) {
        const auto p=base+offset;
        if (Tile(terrainAt(p)).isWater() || hasBushCover(p)) continue;
        if (const auto* item=loot.nearest(p))
            if ((item->pos-p).lengthSquared()<24.f*24.f) continue;
        return p;
    }
    return base+sf::Vector2f{0,16};
}

bool World::oakReady(sf::Vector2f base) const
{
    const auto it=oaks.find(oakKey(base));
    return it==oaks.end() || it->second.cooldown<=0.0;
}

bool World::hitOak(sf::Vector2f cursor, sf::Vector2f feet)
{
    const auto target=oakAt(cursor,feet);
    if (!target) return false;
    auto& oak=oaks[oakKey(*target)];
    if (oak.cooldown>0.0) return false;
    oak.shake=0.25f;
    // Roll once per harvest. Subsequent hits use the same target.
    if (!oak.hitsLeft) oak.hitsLeft=std::uniform_int_distribution<int>(1,4)(oakRng);
    if (--oak.hitsLeft>0) return false;
    oak.cooldown=oakCooldownSeconds;
    const auto end=landingPoint(*target,feet);
    const auto start=*target+sf::Vector2f{end.x<target->x ? -21.f : 21.f,-94.f};
    apples.push_back({start,end});
    return true;
}

sf::Vector2f World::FallingApple::position() const
{
    if (age<fall) {
        const float t=age/fall;
        return {start.x+(end.x-start.x)*t, start.y+(end.y-start.y)*t*t};
    }
    const float t=std::min(1.f,(age-fall)/bounce);
    return end-sf::Vector2f{0,44.f*t*(1.f-t)};
}

void World::updateApples(float dt)
{
    for (auto it=oaks.begin();it!=oaks.end();) {
        auto& oak=it->second;
        oak.shake=std::max(0.f,oak.shake-dt);
        oak.cooldown=std::max(0.0,oak.cooldown-dt);
        if (!oak.hitsLeft && !oak.shake && !oak.cooldown) it=oaks.erase(it);
        else ++it;
    }
    for (auto it=apples.begin();it!=apples.end();) {
        it->age+=dt;
        // If the player respawned far away, wait for the landing chunk to reload.
        if (it->age>=FallingApple::fall+FallingApple::bounce &&
            loot.landApple(it->end,TILE_PIXELS)) it=apples.erase(it);
        else ++it;
    }
}

void World::drawApples(sf::RenderWindow& window) const
{
    if (apples.empty()) return;
    sf::VertexArray mesh(sf::PrimitiveType::Triangles);
    for (const auto& apple:apples)
        Loot::icon(mesh,Loot::Apple,apple.position(),3.f);
    window.draw(mesh,sf::RenderStates(&Loot::sheet()));
}


const char* World::siteError(Building::Cell c,const Player& actor,bool floor) const {
    const auto area=Building::bounds(c);
    if (!Placement::dry(terrainAt(Building::center(c)))) return "Water here";
    if (settlement.objects.count(c) || layout.barriers.count(c)) return "Already built here";
    if (loot.blocksBuilding(area,TILE_PIXELS)) return "Pick up stick or stone";
    for (const auto& entry:chunks)
        for (const auto& plant:entry.second.data.getVegetation())
            if (Placement::obstructs(plant,area,TILE_PIXELS))
                return plant.getType()==VegetationType::Bush ? "Bush here" : "Trunk here";
    if (!floor && occupied(c,actor)) return "Tile occupied";
    return nullptr;
}
bool World::occupied(Building::Cell c,const Player& actor) const {
    const auto area=Building::bounds(c);
    if (area.findIntersection(actor.feet())) return true;
    auto overlaps=[&](sf::Vector2f p) {
        return area.findIntersection(sf::FloatRect(p-sf::Vector2f{15,8},{30,8})).has_value();
    };
    if(tiger.active && overlaps(tiger.pos)) return true;
    for(const auto& entry:chunks)
        for(const auto& animal:entry.second.animals)
            if(overlaps(animal.position())) return true;
    return false;
}
void World::applyHarvest(RenderChunk& chunk,Building::Cell c,const Harvest& change) {
    if(change.cleared) chunk.data.clearPlant(Building::center(c)/TILE_PIXELS);
    if(!change.mined) return;
    const int i=c.first-chunk.data.getChunkX()*Chunk::SIZE;
    const int j=c.second-chunk.data.getChunkY()*Chunk::SIZE;
    const int start=6*(j*Chunk::SIZE+i);
    const int id=int(TileType::Dirt);
    const sf::Vector2f origin{float((id%TILESET_COLUMNS)*TILE_SIZE),float((id/TILESET_COLUMNS)*TILE_SIZE)};
    const auto offset=origin-chunk.mesh[start].texCoords;
    for(int k=0;k<6;++k) chunk.mesh[start+k].texCoords+=offset;
}

std::string World::useTool(int kind,sf::Vector2f cursor,sf::Vector2f feet,Loot::Bag& bag) {
    if(!Tools::equipped(kind) || bag.slots[bag.selected].kind!=kind) return "Equip a tool";
    if(kind==Loot::StoneSpear) {
        if(!tiger.active || (feet-tiger.pos).length()>112 ||
           (cursor-(tiger.pos-sf::Vector2f{0,24})).length()>55) return "Spear missed";
        const auto delta=tiger.pos-feet;
        if((resolve({feet-sf::Vector2f{3,6},{6,6}},delta).travel-delta).length()>1)
            return "Strike blocked";
        return tiger.strike() ? "Tiger defeated" : "Tiger hit";
    }
    const bool mining=kind==Loot::StonePickaxe;
    const bool knife=kind==Loot::StoneKnife;
    auto c=Building::cell(cursor);
    if(!mining) {
        auto plant=plantAt(cursor);
        if(!plant || (plant->getType()==VegetationType::Bush)!=knife)
            return knife?"Aim at a bush":"Aim at a tree";
        c=Building::cell(plant->getPosition()*TILE_PIXELS);
    }
    const auto p=Building::center(c);
    if((p-feet).length()>96) return "Move closer";
    if(layout.barriers.count(c) || layout.floors.count(c) || settlement.objects.count(c))
        return "Site covered";
    if(mining && !Tools::rock(terrainAt(p))) return "Aim at rocky ground";
    const int cx=int(std::floor(p.x/CHUNK_PIXELS)),cy=int(std::floor(p.y/CHUNK_PIXELS));
    auto chunk=chunks.find({cx,cy});
    if(chunk==chunks.end()) return "Move closer";
    auto& change=harvest[c];
    auto& hits=mining?change.strikes:change.chops;
    int needed=knife?1:mining?2:3;
    if(hits+1<needed) {
        ++hits;
        return std::string(mining?"Mining ":"Chopping ")+std::to_string(hits)+"/"+std::to_string(needed);
    }
    // The rock and its ore must fit together before the tile is depleted.
    auto next=bag;
    const auto extra=mining?deposit(c):knife?Loot::Count:Loot::Wood;
    if((extra!=Loot::Count && !next.add(extra)) ||
       !Tools::grant(next,knife?Loot::Berries:mining?Loot::Stone:Loot::Stick,knife?1:mining?2:4))
        return "Inventory full";
    bag=next;
    if(mining) change.mined=true;
    else {change.cleared=true; oaks.erase(oakKey(p));}
    applyHarvest(chunk->second,c,change);
    if(extra==Loot::IronOre) return "+2 Stone, +1 Iron ore";
    if(extra==Loot::Coal) return "+2 Stone, +1 Coal";
    return knife?"+1 Berry":mining?"+2 Stones":"+4 Sticks, +1 Log";
}

// Stable coordinate roll, shared by the renderer and the pickaxe.
Loot::Kind World::deposit(Building::Cell c) const {
    if(!Tools::oreHost(terrainAt(Building::center(c)))) return Loot::Count;
    std::uint32_t h=worldSeed ^ std::uint32_t(c.first)*0x9e3779b9u ^ std::uint32_t(c.second)*0x85ebca6bu;
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; h^=h>>16;
    const auto roll=h%100;
    return roll<5?Loot::IronOre:roll<12?Loot::Coal:Loot::Count;
}

// Loot icons are ten world pixels wide per scale unit. Keep the center fixed.
float World::depositScale(Building::Cell c) const {
    const auto it=harvest.find(c);
    if(it==harvest.end()) return 3.2f;
    if(it->second.mined) return 0.f;
    return it->second.strikes>0 ? 1.6f : 3.2f;
}
