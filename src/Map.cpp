#include "Map.h"

Map::Map() {
    generateDefault();
}

void Map::generateDefault() {
    // Fill with grass
    for (int x = 0; x < GRID_W; ++x)
        for (int y = 0; y < GRID_H; ++y)
            grid_[x][y] = Terrain::Grass;

    // Forests
    for (auto [x, y] : std::vector<Pos>{{3,2},{4,2},{8,5},{9,5},{2,7},{3,7},{10,1},{10,2}})
        if (inBounds(x, y)) grid_[x][y] = Terrain::Forest;

    // Mountains
    for (auto [x, y] : std::vector<Pos>{{5,0},{6,0},{5,9},{6,9},{0,4},{11,5}})
        if (inBounds(x, y)) grid_[x][y] = Terrain::Mountain;

    // Water
    for (auto [x, y] : std::vector<Pos>{{5,4},{6,4},{5,5},{6,5}})
        if (inBounds(x, y)) grid_[x][y] = Terrain::Water;

    // Walls
    for (auto [x, y] : std::vector<Pos>{{2,4},{2,5},{9,4},{9,5}})
        if (inBounds(x, y)) grid_[x][y] = Terrain::Wall;
}

bool Map::inBounds(int x, int y) const {
    return x >= 0 && x < GRID_W && y >= 0 && y < GRID_H;
}

Terrain Map::getTerrain(int x, int y) const {
    if (!inBounds(x, y)) return Terrain::Wall;
    return grid_[x][y];
}

void Map::setTerrain(int x, int y, Terrain t) {
    if (inBounds(x, y)) grid_[x][y] = t;
}

bool Map::isPassable(int x, int y) const {
    return getMoveCost(x, y) > 0;
}

int Map::getMoveCost(int x, int y) const {
    auto& info = getTerrainInfo();
    auto it = info.find(getTerrain(x, y));
    return it != info.end() ? it->second.moveCost : 0;
}

float Map::getDefBonus(int x, int y) const {
    auto& info = getTerrainInfo();
    auto it = info.find(getTerrain(x, y));
    return it != info.end() ? it->second.defBonus : 0.0f;
}

std::vector<Pos> Map::getReachable(Pos start, int mov) const {
    std::vector<Pos> result;
    std::unordered_map<Pos, int> costMap;
    std::queue<Pos> q;

    q.push(start);
    costMap[start] = 0;

    while (!q.empty()) {
        Pos cur = q.front(); q.pop();
        int curCost = costMap[cur];

        if (cur != start) result.push_back(cur);

        constexpr int dx[] = {0, 0, 1, -1};
        constexpr int dy[] = {1, -1, 0, 0};

        for (int d = 0; d < 4; ++d) {
            Pos next{cur.x + dx[d], cur.y + dy[d]};
            if (!inBounds(next.x, next.y)) continue;
            int mc = getMoveCost(next.x, next.y);
            if (mc == 0) continue;
            int newCost = curCost + mc;
            if (newCost > mov) continue;
            auto it = costMap.find(next);
            if (it != costMap.end() && it->second <= newCost) continue;
            costMap[next] = newCost;
            q.push(next);
        }
    }
    return result;
}

std::vector<Pos> Map::getInRange(Pos center, int range) const {
    std::vector<Pos> result;
    for (int x = 0; x < GRID_W; ++x) {
        for (int y = 0; y < GRID_H; ++y) {
            int dist = std::abs(x - center.x) + std::abs(y - center.y);
            if (dist >= 1 && dist <= range) {
                result.push_back({x, y});
            }
        }
    }
    return result;
}

void Map::draw(sf::RenderWindow& window, const std::vector<Pos>& highlights,
               sf::Color highlightColor) const {
    auto& info = getTerrainInfo();

    // Draw terrain
    for (int x = 0; x < GRID_W; ++x) {
        for (int y = 0; y < GRID_H; ++y) {
            float px = static_cast<float>(x * CELL_SIZE);
            float py = static_cast<float>(y * CELL_SIZE);
            float sz = CELL_SIZE - 1.f;

            // Base fill
            sf::RectangleShape cell({sz, sz});
            cell.setPosition(px, py);
            auto it = info.find(grid_[x][y]);
            cell.setFillColor(it != info.end() ? it->second.color : sf::Color::White);
            window.draw(cell);

            // Terrain decorations
            switch (grid_[x][y]) {
                case Terrain::Grass: {
                    // Grass blades — thin dark green triangles
                    struct { float bx, by, h; } blades[] = {
                        {12, 50, 14}, {28, 44, 16}, {44, 48, 13}, {20, 28, 12}, {38, 22, 15}
                    };
                    for (auto& b : blades) {
                        sf::ConvexShape blade;
                        blade.setPointCount(3);
                        blade.setPoint(0, {px + b.bx, py + b.by});
                        blade.setPoint(1, {px + b.bx + 2.5f, py + b.by - b.h});
                        blade.setPoint(2, {px + b.bx + 5.f, py + b.by});
                        blade.setFillColor(sf::Color(50, 130, 40));
                        window.draw(blade);
                    }
                    break;
                }
                case Terrain::Forest: {
                    // Trees: trunk + canopy
                    struct { float tx, ty; } trees[] = {{16, 12}, {40, 36}, {24, 52}};
                    for (auto& t : trees) {
                        // Trunk
                        sf::RectangleShape trunk({4.f, 14.f});
                        trunk.setPosition(px + t.tx, py + t.ty + 10.f);
                        trunk.setFillColor(sf::Color(100, 70, 40));
                        window.draw(trunk);
                        // Canopy (triangle)
                        sf::ConvexShape canopy;
                        canopy.setPointCount(3);
                        canopy.setPoint(0, {px + t.tx - 8.f, py + t.ty + 14.f});
                        canopy.setPoint(1, {px + t.tx + 2.f, py + t.ty - 4.f});
                        canopy.setPoint(2, {px + t.tx + 12.f, py + t.ty + 14.f});
                        canopy.setFillColor(sf::Color(30, 100, 30));
                        window.draw(canopy);
                        // Highlight edge
                        sf::ConvexShape shine;
                        shine.setPointCount(3);
                        shine.setPoint(0, {px + t.tx - 4.f, py + t.ty + 10.f});
                        shine.setPoint(1, {px + t.tx + 2.f, py + t.ty - 2.f});
                        shine.setPoint(2, {px + t.tx + 4.f, py + t.ty + 10.f});
                        shine.setFillColor(sf::Color(60, 140, 50, 160));
                        window.draw(shine);
                    }
                    break;
                }
                case Terrain::Mountain: {
                    // Main peak
                    sf::ConvexShape peak;
                    peak.setPointCount(3);
                    peak.setPoint(0, {px + 4.f, py + sz - 4.f});
                    peak.setPoint(1, {px + sz / 2.f, py + 8.f});
                    peak.setPoint(2, {px + sz - 4.f, py + sz - 4.f});
                    peak.setFillColor(sf::Color(130, 110, 90));
                    window.draw(peak);
                    // Shadow side
                    sf::ConvexShape shadow;
                    shadow.setPointCount(3);
                    shadow.setPoint(0, {px + sz / 2.f, py + 8.f});
                    shadow.setPoint(1, {px + sz - 4.f, py + sz - 4.f});
                    shadow.setPoint(2, {px + sz / 2.f + 6.f, py + sz - 4.f});
                    shadow.setFillColor(sf::Color(90, 75, 60, 180));
                    window.draw(shadow);
                    // Snow cap
                    sf::ConvexShape snow;
                    snow.setPointCount(3);
                    snow.setPoint(0, {px + sz / 2.f - 10.f, py + 22.f});
                    snow.setPoint(1, {px + sz / 2.f, py + 8.f});
                    snow.setPoint(2, {px + sz / 2.f + 10.f, py + 22.f});
                    snow.setFillColor(sf::Color(240, 245, 255));
                    window.draw(snow);
                    break;
                }
                case Terrain::Water: {
                    // Wave lines
                    for (int row = 0; row < 3; ++row) {
                        float wy = py + 14.f + row * 18.f;
                        for (int seg = 0; seg < 6; ++seg) {
                            float wx = px + 4.f + seg * 10.f;
                            float off = ((seg + row) % 2 == 0) ? -2.f : 2.f;
                            sf::RectangleShape wave({8.f, 3.f});
                            wave.setPosition(wx, wy + off);
                            wave.setFillColor(sf::Color(120, 190, 255, 180));
                            window.draw(wave);
                        }
                    }
                    // Light highlight
                    sf::RectangleShape shine({18.f, 4.f});
                    shine.setPosition(px + 10.f, py + 8.f);
                    shine.setFillColor(sf::Color(200, 230, 255, 120));
                    window.draw(shine);
                    break;
                }
                case Terrain::Wall: {
                    // Brick pattern
                    float mortarW = 1.f;
                    sf::Color mortar(70, 70, 70);
                    sf::Color brick(120, 110, 105);
                    sf::Color brickLight(140, 130, 125);
                    for (int row = 0; row < 4; ++row) {
                        float ry = py + row * 16.f;
                        // Horizontal mortar line
                        sf::RectangleShape hline({sz, mortarW});
                        hline.setPosition(px, ry);
                        hline.setFillColor(mortar);
                        window.draw(hline);
                        // Vertical mortar lines (offset every other row)
                        float offset = (row % 2 == 0) ? 0.f : 16.f;
                        for (float vx = offset; vx < sz; vx += 32.f) {
                            sf::RectangleShape vline({mortarW, 15.f});
                            vline.setPosition(px + vx, ry + 1.f);
                            vline.setFillColor(mortar);
                            window.draw(vline);
                        }
                        // Brick highlight (top edge of each brick)
                        if (row % 2 == 0) {
                            sf::RectangleShape hl({14.f, 2.f});
                            hl.setPosition(px + 2.f, ry + 2.f);
                            hl.setFillColor(brickLight);
                            window.draw(hl);
                        }
                    }
                    break;
                }
            }

            // Grid lines
            sf::RectangleShape border({sz, sz});
            border.setPosition(px, py);
            border.setFillColor(sf::Color::Transparent);
            border.setOutlineColor(sf::Color(0, 0, 0, 40));
            border.setOutlineThickness(1);
            window.draw(border);
        }
    }

    // Draw highlights
    for (auto& p : highlights) {
        sf::RectangleShape hl({CELL_SIZE - 1.f, CELL_SIZE - 1.f});
        hl.setPosition(p.x * CELL_SIZE, p.y * CELL_SIZE);
        hl.setFillColor(highlightColor);
        window.draw(hl);
    }
}
