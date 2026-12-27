#pragma once

enum class TileType
{
    Grass,
    FallenLeaves,
    Flowers,
    RockyGrass,
    ForestGrass,
    PurpleFlowers,
    DryGrass,
    Moss,
    Dirt,
    DirtPath,
    RockyDirt,
    Mud,
    Gravel,
    CrackedStone,
    MossyStone,
    Sand,
    ShallowWater,
    DeepWater,
    LilyPad,
    FloatingLeaves,
};

class Tile
{
public:
    explicit Tile(TileType type = TileType::Grass);

    [[nodiscard]] TileType getType() const;
    [[nodiscard]] bool isWalkable() const;

private:
    TileType type;
};