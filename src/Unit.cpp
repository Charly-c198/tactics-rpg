#include "Unit.h"

Unit::Unit(UnitClass cls, Team team, Pos pos, int id)
    : id_(id), cls_(cls), team_(team), pos_(pos), tmpl_(getTemplate(cls)), hp_(tmpl_.hp) {}

void Unit::takeDamage(int dmg) {
    hp_ = std::max(0, hp_ - dmg);
}

void Unit::heal(int amount) {
    hp_ = std::min(tmpl_.hp, hp_ + amount);
}

void Unit::draw(sf::RenderWindow& window, bool selected, bool showHpBar, const sf::Font* font) const {
    float cx = pos_.x * CELL_SIZE + CELL_SIZE / 2.f;
    float cy = pos_.y * CELL_SIZE + CELL_SIZE / 2.f;

    // Selection highlight
    if (selected) {
        sf::RectangleShape sel({CELL_SIZE - 1.f, CELL_SIZE - 1.f});
        sel.setPosition(pos_.x * CELL_SIZE, pos_.y * CELL_SIZE);
        sel.setFillColor(sf::Color(255, 255, 100, 80));
        sel.setOutlineColor(sf::Color::Yellow);
        sel.setOutlineThickness(2);
        window.draw(sel);
    }

    // Unit circle — slightly bigger
    float radius = CELL_SIZE * 0.40f;
    sf::CircleShape circle(radius);
    circle.setOrigin(radius, radius);
    circle.setPosition(cx, cy);

    sf::Color c = tmpl_.color;
    if (moved_ && attacked_) c = sf::Color(c.r / 2, c.g / 2, c.b / 2);
    circle.setFillColor(c);

    // Team border
    circle.setOutlineColor(team_ == Team::Player ? sf::Color::White : sf::Color(200, 50, 50));
    circle.setOutlineThickness(selected ? 3.f : 2.f);
    window.draw(circle);

    // Class icon — larger and more detailed
    sf::Color iconColor = sf::Color::White;

    if (cls_ == UnitClass::Warrior) {
        // Sword blade
        sf::RectangleShape blade({4.f, radius * 1.6f});
        blade.setOrigin(2.f, radius * 0.8f);
        blade.setPosition(cx, cy - radius * 0.1f);
        blade.setFillColor(iconColor);
        window.draw(blade);
        // Blade tip (triangle)
        sf::ConvexShape tip;
        tip.setPointCount(3);
        tip.setPoint(0, {cx - 3.f, cy - radius * 0.8f});
        tip.setPoint(1, {cx, cy - radius * 1.1f});
        tip.setPoint(2, {cx + 3.f, cy - radius * 0.8f});
        tip.setFillColor(iconColor);
        window.draw(tip);
        // Cross guard
        sf::RectangleShape guard({radius * 1.0f, 4.f});
        guard.setOrigin(radius * 0.5f, 2.f);
        guard.setPosition(cx, cy + radius * 0.15f);
        guard.setFillColor(sf::Color(200, 180, 80));
        window.draw(guard);
        // Shield (left side)
        sf::CircleShape shield(radius * 0.25f);
        shield.setOrigin(radius * 0.25f, radius * 0.25f);
        shield.setPosition(cx - radius * 0.55f, cy + radius * 0.15f);
        shield.setFillColor(sf::Color(80, 80, 180));
        shield.setOutlineColor(sf::Color(200, 200, 200));
        shield.setOutlineThickness(1.5f);
        window.draw(shield);
    }
    else if (cls_ == UnitClass::Archer) {
        // Bow (arc made of small segments)
        float bowR = radius * 0.7f;
        for (int i = 0; i < 8; ++i) {
            float a1 = -70.f + i * 20.f;
            float a2 = a1 + 22.f;
            float r1 = a1 * 3.14159f / 180.f;
            float r2 = a2 * 3.14159f / 180.f;
            sf::ConvexShape seg;
            seg.setPointCount(4);
            seg.setPoint(0, {cx + bowR * std::cos(r1) - 1.f, cy + bowR * std::sin(r1)});
            seg.setPoint(1, {cx + bowR * std::cos(r1) + 1.f, cy + bowR * std::sin(r1)});
            seg.setPoint(2, {cx + bowR * std::cos(r2) + 1.f, cy + bowR * std::sin(r2)});
            seg.setPoint(3, {cx + bowR * std::cos(r2) - 1.f, cy + bowR * std::sin(r2)});
            seg.setFillColor(sf::Color(160, 100, 40));
            window.draw(seg);
        }
        // Bowstring
        sf::RectangleShape string({1.5f, radius * 1.2f});
        string.setOrigin(0.75f, radius * 0.6f);
        string.setPosition(cx - radius * 0.45f, cy);
        string.setFillColor(sf::Color(200, 200, 200));
        window.draw(string);
        // Arrow
        sf::RectangleShape arrow({radius * 1.0f, 2.5f});
        arrow.setOrigin(0.f, 1.25f);
        arrow.setPosition(cx - radius * 0.3f, cy);
        arrow.setFillColor(sf::Color(220, 200, 140));
        window.draw(arrow);
        // Arrowhead
        sf::ConvexShape head;
        head.setPointCount(3);
        head.setPoint(0, {cx + radius * 0.7f, cy - 4.f});
        head.setPoint(1, {cx + radius * 0.9f, cy});
        head.setPoint(2, {cx + radius * 0.7f, cy + 4.f});
        head.setFillColor(sf::Color(180, 180, 180));
        window.draw(head);
    }
    else if (cls_ == UnitClass::Mage) {
        // Central star (larger)
        sf::CircleShape star(radius * 0.3f, 5);
        star.setOrigin(radius * 0.3f, radius * 0.3f);
        star.setPosition(cx, cy + 2.f);
        star.setFillColor(sf::Color(255, 255, 200));
        window.draw(star);
        // Orb above star
        sf::CircleShape orb(radius * 0.15f);
        orb.setOrigin(radius * 0.15f, radius * 0.15f);
        orb.setPosition(cx, cy - radius * 0.5f);
        orb.setFillColor(sf::Color(200, 180, 255));
        orb.setOutlineColor(sf::Color::White);
        orb.setOutlineThickness(1.f);
        window.draw(orb);
        // Radiating lines
        for (int i = 0; i < 4; ++i) {
            float angle = i * 90.f * 3.14159f / 180.f;
            sf::RectangleShape ray({2.f, radius * 0.35f});
            ray.setOrigin(1.f, radius * 0.35f);
            ray.setPosition(cx + std::cos(angle) * radius * 0.4f,
                            cy + 2.f + std::sin(angle) * radius * 0.4f);
            ray.setRotation(-i * 90.f);
            ray.setFillColor(sf::Color(220, 200, 255, 180));
            window.draw(ray);
        }
    }
    else if (cls_ == UnitClass::Healer) {
        // Enclosing circle
        sf::CircleShape ring(radius * 0.55f);
        ring.setOrigin(radius * 0.55f, radius * 0.55f);
        ring.setPosition(cx, cy);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(sf::Color(255, 240, 200));
        ring.setOutlineThickness(2.f);
        window.draw(ring);
        // Bold plus/cross
        sf::RectangleShape h({radius * 1.0f, 5.f});
        h.setOrigin(radius * 0.5f, 2.5f);
        h.setPosition(cx, cy);
        h.setFillColor(sf::Color::White);
        window.draw(h);
        sf::RectangleShape v({5.f, radius * 1.0f});
        v.setOrigin(2.5f, radius * 0.5f);
        v.setPosition(cx, cy);
        v.setFillColor(sf::Color::White);
        window.draw(v);
    }

    // Class text label below the circle
    if (font && font->getInfo().family.empty() == false) {
        sf::Text label(str(tmpl_.iconChar), *font, 13);
        auto bounds = label.getLocalBounds();
        label.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
        label.setPosition(cx, cy + radius + 10.f);
        label.setFillColor(sf::Color::White);
        label.setOutlineColor(sf::Color(0, 0, 0, 200));
        label.setOutlineThickness(2.f);
        window.draw(label);
    }

    // HP bar
    if (showHpBar && hp_ < tmpl_.hp) {
        float barW = CELL_SIZE * 0.7f;
        float barH = 5.f;
        float barX = cx - barW / 2.f;
        float barY = cy + radius + 22.f;

        sf::RectangleShape bg({barW, barH});
        bg.setPosition(barX, barY);
        bg.setFillColor(sf::Color(40, 40, 40));
        window.draw(bg);

        float ratio = static_cast<float>(hp_) / tmpl_.hp;
        sf::RectangleShape fill({barW * ratio, barH});
        fill.setPosition(barX, barY);
        fill.setFillColor(ratio > 0.5f ? sf::Color::Green : (ratio > 0.25f ? sf::Color::Yellow : sf::Color::Red));
        window.draw(fill);
    }
}
