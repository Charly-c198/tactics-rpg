#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include <array>
#include <queue>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include <memory>
#include <functional>
#include <random>
#include <sstream>

// UTF-8 to sf::String helper (SFML on Windows interprets const char* as ANSI, not UTF-8)
inline sf::String str(const std::string& s) {
    std::basic_string<sf::Uint32> utf32;
    size_t i = 0;
    while (i < s.size()) {
        sf::Uint32 cp = 0;
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            cp = c; i += 1;
        } else if ((c & 0xE0) == 0xC0) {
            cp = (c & 0x1F) << 6;
            cp |= (static_cast<unsigned char>(s[i+1]) & 0x3F); i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            cp = (c & 0x0F) << 12;
            cp |= (static_cast<unsigned char>(s[i+1]) & 0x3F) << 6;
            cp |= (static_cast<unsigned char>(s[i+2]) & 0x3F); i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            cp = (c & 0x07) << 18;
            cp |= (static_cast<unsigned char>(s[i+1]) & 0x3F) << 12;
            cp |= (static_cast<unsigned char>(s[i+2]) & 0x3F) << 6;
            cp |= (static_cast<unsigned char>(s[i+3]) & 0x3F); i += 4;
        } else {
            i += 1;
        }
        utf32 += cp;
    }
    return sf::String(utf32.c_str());
}

// --- Constants ---
constexpr int GRID_W = 12;
constexpr int GRID_H = 10;
constexpr int CELL_SIZE = 64;
constexpr int WINDOW_W = GRID_W * CELL_SIZE + 280;  // extra space for UI panel
constexpr int WINDOW_H = GRID_H * CELL_SIZE;

// --- Enums ---
enum class Terrain { Grass, Forest, Mountain, Water, Wall };

enum class UnitClass { Warrior, Archer, Mage, Healer };

enum class Team { Player, Enemy };

enum class GameState {
    PlayerIdle,       // waiting for unit selection
    PlayerMove,       // showing move range, waiting for move target
    PlayerAttack,     // showing attack range, waiting for attack target
    PlayerActionMenu, // choose: attack / wait / skill
    EnemyTurn,        // AI is thinking
    Animating,        // animation in progress
    Victory,
    Defeat
};

// --- Terrain properties ---
struct TerrainInfo {
    int moveCost;     // 0 = impassable
    float defBonus;   // defense multiplier bonus
    sf::Color color;
};

inline const std::unordered_map<Terrain, TerrainInfo>& getTerrainInfo() {
    static const std::unordered_map<Terrain, TerrainInfo> info = {
        {Terrain::Grass,    {1, 0.0f, sf::Color(120, 200, 80)}},
        {Terrain::Forest,   {2, 0.2f, sf::Color(60, 140, 50)}},
        {Terrain::Mountain, {0, 0.4f, sf::Color(160, 140, 120)}},
        {Terrain::Water,    {0, 0.0f, sf::Color(80, 160, 220)}},
        {Terrain::Wall,     {0, 0.5f, sf::Color(100, 100, 100)}},
    };
    return info;
}

// --- Grid position ---
struct Pos {
    int x, y;
    bool operator==(const Pos& o) const { return x == o.x && y == o.y; }
    bool operator!=(const Pos& o) const { return !(*this == o); }
    bool operator<(const Pos& o) const { return x < o.x || (x == o.x && y < o.y); }
    int manhattan(const Pos& o) const { return std::abs(x - o.x) + std::abs(y - o.y); }
};

namespace std {
    template<> struct hash<Pos> {
        size_t operator()(const Pos& p) const {
            return std::hash<int>()(p.x) ^ (std::hash<int>()(p.y) << 16);
        }
    };
}

// --- Unit stats template ---
struct UnitTemplate {
    UnitClass cls;
    std::string name;
    int hp, atk, def, spd, mov, atkRange;
    sf::Color color;
    std::string icon;
    std::string iconChar;
};

inline const std::vector<UnitTemplate>& getUnitTemplates() {
    static const std::vector<UnitTemplate> templates = {
        {UnitClass::Warrior, "战士", 120, 18, 12, 5, 3, 1, sf::Color(220, 60, 60), "W", "战"},
        {UnitClass::Archer,  "弓箭手", 80, 22, 6, 7, 4, 3, sf::Color(60, 180, 60), "A", "弓"},
        {UnitClass::Mage,    "法师", 70, 28, 4, 6, 3, 2, sf::Color(100, 60, 220), "M", "法"},
        {UnitClass::Healer,  "治疗师", 65, 10, 5, 5, 3, 2, sf::Color(220, 180, 60), "H", "治"},
    };
    return templates;
}

inline const UnitTemplate& getTemplate(UnitClass cls) {
    for (auto& t : getUnitTemplates()) {
        if (t.cls == cls) return t;
    }
    return getUnitTemplates()[0];
}

// --- Damage formula ---
inline int calcDamage(int atk, int def, float terrainDefBonus, bool isCrit) {
    float base = std::max(1.0f, atk * 2.0f - def * (1.0f + terrainDefBonus));
    if (isCrit) base *= 1.5f;
    return static_cast<int>(base);
}
