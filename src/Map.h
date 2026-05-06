#pragma once
#include "Common.h"

class Map {
public:
    Map();

    Terrain getTerrain(int x, int y) const;
    void setTerrain(int x, int y, Terrain t);
    bool isPassable(int x, int y) const;
    int getMoveCost(int x, int y) const;
    float getDefBonus(int x, int y) const;
    bool inBounds(int x, int y) const;

    // BFS: returns all positions reachable within `mov` steps from `start`
    std::vector<Pos> getReachable(Pos start, int mov) const;

    // Returns all positions within `range` of `center` (for attack range)
    std::vector<Pos> getInRange(Pos center, int range) const;

    void draw(sf::RenderWindow& window, const std::vector<Pos>& highlights = {},
              sf::Color highlightColor = sf::Color::Transparent) const;

private:
    std::array<std::array<Terrain, GRID_H>, GRID_W> grid_;
    void generateDefault();
};
