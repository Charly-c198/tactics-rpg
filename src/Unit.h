#pragma once
#include "Common.h"

class Unit {
public:
    Unit(UnitClass cls, Team team, Pos pos, int id);

    int id() const { return id_; }
    Team team() const { return team_; }
    UnitClass unitClass() const { return cls_; }
    const std::string& name() const { return tmpl_.name; }
    const std::string& icon() const { return tmpl_.icon; }
    sf::Color color() const { return tmpl_.color; }

    Pos pos() const { return pos_; }
    void setPos(Pos p) { pos_ = p; }

    int hp() const { return hp_; }
    int maxHp() const { return tmpl_.hp; }
    int atk() const { return tmpl_.atk; }
    int def() const { return tmpl_.def; }
    int spd() const { return tmpl_.spd; }
    int mov() const { return tmpl_.mov; }
    int atkRange() const { return tmpl_.atkRange; }

    bool isAlive() const { return hp_ > 0; }
    bool hasMoved() const { return moved_; }
    bool hasAttacked() const { return attacked_; }

    void setMoved(bool v) { moved_ = v; }
    void setAttacked(bool v) { attacked_ = v; }
    void resetTurn() { moved_ = false; attacked_ = false; }

    void takeDamage(int dmg);
    void heal(int amount);

    void draw(sf::RenderWindow& window, bool selected = false, bool showHpBar = true, const sf::Font* font = nullptr) const;

private:
    int id_;
    UnitClass cls_;
    Team team_;
    Pos pos_;
    const UnitTemplate& tmpl_;
    int hp_;
    bool moved_ = false;
    bool attacked_ = false;
};
