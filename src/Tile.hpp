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
    DeepWater = 17, // Skip the unused texture at index 16.
    LilyPad,
    FloatingLeaves,
};

class Tile
{
public:
    explicit Tile(TileType type = TileType::Grass);

    [[nodiscard]] TileType getType() const;
    [[nodiscard]] bool isWater() const;

private:
    TileType type;
};