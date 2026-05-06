#include "Game.h"
#include <iostream>

Game::Game() : window_(sf::VideoMode(WINDOW_W, WINDOW_H), "Tactics RPG") {
    window_.setFramerateLimit(60);

    // Load font
    bool fontLoaded = false;
    std::vector<std::string> fontPaths = {
        "font.ttf",
        "build/font.ttf",
        "D:/PythonProject/tactics-rpg/build/font.ttf",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/arial.ttf",
    };
    for (auto& path : fontPaths) {
        if (font_.loadFromFile(path)) {
            std::cout << "Font loaded: " << path << std::endl;
            fontLoaded = true;
            break;
        }
    }
    if (!fontLoaded) {
        std::cerr << "ERROR: Could not load any font!" << std::endl;
    }

    // Create player units
    auto createUnit = [&](UnitClass cls, Team team, Pos pos) {
        auto u = std::make_unique<Unit>(cls, team, pos, nextUnitId_++);
        units_.push_back(std::move(u));
    };

    createUnit(UnitClass::Warrior, Team::Player, {0, 8});
    createUnit(UnitClass::Archer,  Team::Player, {1, 9});
    createUnit(UnitClass::Mage,    Team::Player, {0, 9});
    createUnit(UnitClass::Healer,  Team::Player, {1, 8});

    // Create enemy units
    createUnit(UnitClass::Warrior, Team::Enemy, {11, 1});
    createUnit(UnitClass::Archer,  Team::Enemy, {10, 0});
    createUnit(UnitClass::Mage,    Team::Enemy, {11, 0});
    createUnit(UnitClass::Healer,  Team::Enemy, {10, 1});

    addMessage(str("战棋 RPG 开始！点击己方单位开始操作。"), sf::Color::Cyan);
}

void Game::restart() {
    units_.clear();
    nextUnitId_ = 0;
    map_ = Map();
    state_ = GameState::PlayerIdle;
    selectedUnit_ = nullptr;
    moveRange_.clear();
    attackRange_.clear();
    currentTurn_ = 0;
    anim_ = AnimState{};
    messages_.clear();
    enemyThinkTimer_ = 0;
    enemyActionIndex_ = 0;
    enemyActions_.clear();

    auto createUnit = [&](UnitClass cls, Team team, Pos pos) {
        auto u = std::make_unique<Unit>(cls, team, pos, nextUnitId_++);
        units_.push_back(std::move(u));
    };

    createUnit(UnitClass::Warrior, Team::Player, {0, 8});
    createUnit(UnitClass::Archer,  Team::Player, {1, 9});
    createUnit(UnitClass::Mage,    Team::Player, {0, 9});
    createUnit(UnitClass::Healer,  Team::Player, {1, 8});

    createUnit(UnitClass::Warrior, Team::Enemy, {11, 1});
    createUnit(UnitClass::Archer,  Team::Enemy, {10, 0});
    createUnit(UnitClass::Mage,    Team::Enemy, {11, 0});
    createUnit(UnitClass::Healer,  Team::Enemy, {10, 1});

    addMessage(str("游戏重新开始！"), sf::Color::Cyan);
}

void Game::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        float dt = clock.restart().asSeconds();
        handleEvents();
        update(dt);
        render();
    }
}

// ============================================================
// Event handling
// ============================================================
void Game::handleEvents() {
    sf::Event event;
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
            return;
        }

        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left) {
            int gx = event.mouseButton.x / CELL_SIZE;
            int gy = event.mouseButton.y / CELL_SIZE;
            if (gx >= 0 && gx < GRID_W && gy >= 0 && gy < GRID_H) {
                onMapClick(gx, gy);
            }
        }

        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Right) {
            if (state_ == GameState::PlayerMove || state_ == GameState::PlayerAttack) {
                deselectUnit();
            }
        }

        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::W) {
            if (state_ == GameState::PlayerMove && selectedUnit_) {
                selectedUnit_->setMoved(true);
                selectedUnit_->setAttacked(true);
                addMessage(str(selectedUnit_->name() + " 等待。"));
                deselectUnit();
            }
        }

        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::H) {
            showHelp_ = !showHelp_;
        }
    }
}

// ============================================================
// Update
// ============================================================
void Game::update(float dt) {
    for (auto it = messages_.begin(); it != messages_.end();) {
        it->timer -= dt;
        if (it->timer <= 0) it = messages_.erase(it);
        else ++it;
    }

    if (anim_.active) {
        anim_.timer += dt;
        if (anim_.timer >= anim_.duration) {
            anim_.active = false;
            if (anim_.unit) anim_.unit->setPos(anim_.to);
            if (anim_.onComplete) anim_.onComplete();
        }
    }

    if (state_ == GameState::EnemyTurn && !anim_.active) {
        enemyThinkTimer_ -= dt;
        if (enemyThinkTimer_ <= 0) {
            executeNextEnemyAction();
        }
    }
}

// ============================================================
// Render
// ============================================================
void Game::render() {
    window_.clear(sf::Color(30, 30, 40));

    std::vector<Pos> highlights;
    sf::Color hlColor = sf::Color::Transparent;

    if (state_ == GameState::PlayerMove) {
        highlights = moveRange_;
        hlColor = sf::Color(100, 150, 255, 100);
    } else if (state_ == GameState::PlayerAttack) {
        highlights = attackRange_;
        hlColor = sf::Color(255, 100, 100, 100);
    }

    map_.draw(window_, highlights, hlColor);

    for (auto& u : units_) {
        if (!u->isAlive()) continue;
        bool sel = (selectedUnit_ && selectedUnit_->id() == u->id());
        u->draw(window_, sel, true, &font_);
    }

    if (anim_.active && anim_.unit) {
        float t = anim_.timer / anim_.duration;
        float sx = anim_.from.x * CELL_SIZE + CELL_SIZE / 2.f;
        float sy = anim_.from.y * CELL_SIZE + CELL_SIZE / 2.f;
        float ex = anim_.to.x * CELL_SIZE + CELL_SIZE / 2.f;
        float ey = anim_.to.y * CELL_SIZE + CELL_SIZE / 2.f;

        sf::CircleShape marker(CELL_SIZE * 0.35f);
        marker.setOrigin(CELL_SIZE * 0.35f, CELL_SIZE * 0.35f);
        marker.setPosition(sx + (ex - sx) * t, sy + (ey - sy) * t);
        marker.setFillColor(anim_.unit->color());
        window_.draw(marker);
    }

    drawUI();
    if (showHelp_) drawHelp();
    window_.display();
}

// ============================================================
// UI
// ============================================================
void Game::drawUI() {
    float panelX = GRID_W * CELL_SIZE;

    sf::RectangleShape panel({280.f, static_cast<float>(WINDOW_H)});
    panel.setPosition(panelX, 0);
    panel.setFillColor(sf::Color(35, 35, 50));
    window_.draw(panel);

    if (!font_.getInfo().family.empty()) {
        // Title
        sf::Text title(str("战棋 RPG"), font_, 22);
        title.setPosition(panelX + 15, 10);
        title.setFillColor(sf::Color::White);
        window_.draw(title);

        // State
        sf::String stateStr;
        sf::Color stateColor = sf::Color::White;
        switch (state_) {
            case GameState::PlayerIdle:
                stateStr = str("回合: 玩家 - 选择单位");
                stateColor = sf::Color(100, 200, 255);
                break;
            case GameState::PlayerMove:
                stateStr = str("选择移动位置 (右键取消)");
                stateColor = sf::Color(100, 200, 255);
                break;
            case GameState::PlayerAttack:
                stateStr = str("选择攻击目标 (右键取消)");
                stateColor = sf::Color(255, 100, 100);
                break;
            case GameState::EnemyTurn:
                stateStr = str("敌方回合...");
                stateColor = sf::Color(255, 150, 100);
                break;
            case GameState::Victory:
                stateStr = str("胜利！按 R 重新开始");
                stateColor = sf::Color::Green;
                break;
            case GameState::Defeat:
                stateStr = str("失败...按 R 重新开始");
                stateColor = sf::Color::Red;
                break;
            default:
                stateStr = "";
        }
        sf::Text state(stateStr, font_, 14);
        state.setPosition(panelX + 15, 42);
        state.setFillColor(stateColor);
        window_.draw(state);

        // Selected unit info
        if (selectedUnit_) {
            float y = 80;
            sf::Text info(str("== " + selectedUnit_->name() + " =="), font_, 16);
            info.setPosition(panelX + 15, y);
            info.setFillColor(selectedUnit_->color());
            window_.draw(info);

            y += 28;
            std::vector<std::string> lines = {
                "HP: " + std::to_string(selectedUnit_->hp()) + "/" + std::to_string(selectedUnit_->maxHp()),
                "ATK: " + std::to_string(selectedUnit_->atk()),
                "DEF: " + std::to_string(selectedUnit_->def()),
                "SPD: " + std::to_string(selectedUnit_->spd()),
                "MOV: " + std::to_string(selectedUnit_->mov()),
                "Range: " + std::to_string(selectedUnit_->atkRange()),
            };
            for (auto& line : lines) {
                sf::Text t(str(line), font_, 13);
                t.setPosition(panelX + 20, y);
                t.setFillColor(sf::Color(200, 200, 200));
                window_.draw(t);
                y += 20;
            }

            // Terrain info
            y += 10;
            auto& ti = getTerrainInfo();
            auto it = ti.find(map_.getTerrain(selectedUnit_->pos().x, selectedUnit_->pos().y));
            if (it != ti.end()) {
                std::string terrainNames[] = {
                    "草地", "森林", "山地", "水域", "壁墙"
                };
                int idx = static_cast<int>(it->first);
                sf::Text tt(str("地形: " + terrainNames[idx] + " (防御+" +
                           std::to_string(static_cast<int>(it->second.defBonus * 100)) + "%)"), font_, 13);
                tt.setPosition(panelX + 20, y);
                tt.setFillColor(sf::Color(180, 180, 180));
                window_.draw(tt);
            }
        }

        // Controls help
        float helpY = WINDOW_H - 120;
        sf::Text helpTitle(str("操作说明:"), font_, 14);
        helpTitle.setPosition(panelX + 15, helpY);
        helpTitle.setFillColor(sf::Color(180, 180, 180));
        window_.draw(helpTitle);

        std::vector<std::string> helps = {
            "左键 - 选择/移动/攻击",
            "右键 - 取消选择",
            "W - 跳过当前单位",
            "R - 重新开始",
            "H - 游戏说明",
        };
        helpY += 22;
        for (auto& h : helps) {
            sf::Text ht(str(h), font_, 12);
            ht.setPosition(panelX + 20, helpY);
            ht.setFillColor(sf::Color(140, 140, 140));
            window_.draw(ht);
            helpY += 18;
        }
    }

    // Messages
    float msgY = WINDOW_H - 30;
    for (int i = static_cast<int>(messages_.size()) - 1; i >= 0 && msgY > WINDOW_H - 150; --i) {
        auto& msg = messages_[i];
        sf::RectangleShape bg({static_cast<float>(GRID_W * CELL_SIZE - 20), 22.f});
        bg.setPosition(10, msgY - 2);
        bg.setFillColor(sf::Color(0, 0, 0, 160));
        window_.draw(bg);

        if (!font_.getInfo().family.empty()) {
            sf::Text t(msg.text, font_, 13);
            t.setPosition(15, msgY);
            t.setFillColor(msg.color);
            window_.draw(t);
        }
        msgY -= 26;
    }
}

void Game::drawHelp() {
    if (font_.getInfo().family.empty()) return;

    // Semi-transparent overlay
    sf::RectangleShape overlay({static_cast<float>(WINDOW_W), static_cast<float>(WINDOW_H)});
    overlay.setPosition(0, 0);
    overlay.setFillColor(sf::Color(0, 0, 0, 200));
    window_.draw(overlay);

    // Help box
    float boxW = 680, boxH = 500;
    float boxX = (WINDOW_W - boxW) / 2.f;
    float boxY = (WINDOW_H - boxH) / 2.f;
    sf::RectangleShape box({boxW, boxH});
    box.setPosition(boxX, boxY);
    box.setFillColor(sf::Color(30, 30, 50));
    box.setOutlineThickness(2);
    box.setOutlineColor(sf::Color(100, 150, 255));
    window_.draw(box);

    float x = boxX + 30, y = boxY + 20;

    // Title
    sf::Text title(str("战棋 RPG - 游戏说明"), font_, 22);
    title.setPosition(x, y);
    title.setFillColor(sf::Color(100, 200, 255));
    window_.draw(title);
    y += 40;

    // Sections
    auto section = [&](const std::string& heading, const std::vector<std::string>& lines) {
        sf::Text h(str(heading), font_, 16);
        h.setPosition(x, y);
        h.setFillColor(sf::Color(255, 220, 100));
        window_.draw(h);
        y += 24;
        for (auto& l : lines) {
            sf::Text t(str(l), font_, 13);
            t.setPosition(x + 15, y);
            t.setFillColor(sf::Color(200, 200, 200));
            window_.draw(t);
            y += 19;
        }
        y += 10;
    };

    section("【操作】", {
        "左键点击 - 选择己方单位 / 移动 / 攻击",
        "右键点击 - 取消当前选择",
        "W 键 - 跳过当前单位的行动",
        "R 键 - 重新开始游戏",
        "H 键 - 打开/关闭本说明",
    });

    section("【职业】", {
        "战士   - 高HP高防御，近战主力",
        "弓箭手 - 远程攻击，可从安全距离输出",
        "法师   - 高攻击力，远程法术伤害",
        "治疗师 - 可恢复友方单位HP",
    });

    section("【地形效果】", {
        "草地 - 无特殊效果",
        "森林 - 防御 +20%",
        "山地 - 防御 +40%，移动消耗大",
        "水域 / 墙壁 - 不可通过",
    });

    section("【战斗规则】", {
        "伤害 = 攻击力 * (1 + 0~20%随机) - 防御 * (1 + 地形加成)",
        "15% 概率暴击，伤害 x1.5",
        "攻击后若目标存活且在攻击范围内，会自动反击",
        "胜利条件：消灭所有敌方单位",
    });

    // Close hint
    sf::Text close(str("按 H 关闭"), font_, 14);
    close.setPosition(boxX + boxW - 100, boxY + boxH - 30);
    close.setFillColor(sf::Color(150, 150, 150));
    window_.draw(close);
}

// ============================================================
// Player actions
// ============================================================
void Game::onMapClick(int gx, int gy) {
    Pos clickPos{gx, gy};

    switch (state_) {
        case GameState::PlayerIdle: {
            Unit* u = getUnitAt(clickPos);
            if (u && u->team() == Team::Player && u->isAlive()) {
                selectUnit(u);
            }
            break;
        }
        case GameState::PlayerMove: {
            if (!selectedUnit_) break;
            if (clickPos == selectedUnit_->pos()) {
                deselectUnit();
                break;
            }
            Unit* other = getUnitAt(clickPos);
            if (other && other->team() == Team::Player && other != selectedUnit_) {
                deselectUnit();
                selectUnit(other);
                break;
            }
            bool inRange = false;
            for (auto& p : moveRange_) {
                if (p == clickPos) { inRange = true; break; }
            }
            if (inRange) {
                moveUnit(selectedUnit_, clickPos);
            }
            break;
        }
        case GameState::PlayerAttack: {
            if (!selectedUnit_) break;
            Unit* target = getUnitAt(clickPos);
            if (target && target->team() == Team::Enemy && target->isAlive()) {
                bool inRange = false;
                for (auto& p : attackRange_) {
                    if (p == clickPos) { inRange = true; break; }
                }
                if (inRange) {
                    attackUnit(selectedUnit_, target);
                }
            } else if (clickPos == selectedUnit_->pos()) {
                selectedUnit_->setAttacked(true);
                addMessage(str(selectedUnit_->name() + " 等待。"));
                deselectUnit();
            }
            break;
        }
        case GameState::Victory:
        case GameState::Defeat:
            break;
        default:
            break;
    }

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::R)) {
        restart();
    }
}

void Game::selectUnit(Unit* unit) {
    selectedUnit_ = unit;
    if (!unit->hasMoved()) {
        state_ = GameState::PlayerMove;
        showMoveRange(unit);
        addMessage(str("选中: " + unit->name() + "，选择移动目标。"), sf::Color(100, 200, 255));
    } else if (!unit->hasAttacked()) {
        state_ = GameState::PlayerAttack;
        showAttackRange(unit);
        addMessage(str("选中: " + unit->name() + "，选择攻击目标。"), sf::Color(255, 150, 100));
    }
}

void Game::deselectUnit() {
    selectedUnit_ = nullptr;
    moveRange_.clear();
    attackRange_.clear();
    state_ = GameState::PlayerIdle;

    bool allDone = true;
    for (auto& u : units_) {
        if (u->team() == Team::Player && u->isAlive() && (!u->hasMoved() || !u->hasAttacked())) {
            allDone = false;
            break;
        }
    }
    if (allDone) {
        endPlayerTurn();
    }
}

void Game::showMoveRange(Unit* unit) {
    moveRange_ = map_.getReachable(unit->pos(), unit->mov());
    attackRange_.clear();

    std::vector<Pos> filtered;
    for (auto& p : moveRange_) {
        Unit* occ = getUnitAt(p);
        if (!occ) filtered.push_back(p);
    }
    moveRange_ = filtered;
}

void Game::showAttackRange(Unit* unit) {
    attackRange_ = map_.getInRange(unit->pos(), unit->atkRange());
}

void Game::moveUnit(Unit* unit, Pos target) {
    Pos from = unit->pos();
    unit->setMoved(true);
    moveRange_.clear();

    anim_.active = true;
    anim_.timer = 0;
    anim_.duration = 0.3f;
    anim_.from = from;
    anim_.to = target;
    anim_.unit = unit;
    anim_.onComplete = [this, unit]() {
        unit->setPos(anim_.to);
        state_ = GameState::PlayerAttack;
        showAttackRange(unit);
        addMessage(str(unit->name() + " 移动完成，选择攻击目标。"), sf::Color(255, 150, 100));
    };
    state_ = GameState::Animating;
}

void Game::attackUnit(Unit* attacker, Unit* target) {
    float terrainDef = map_.getDefBonus(target->pos().x, target->pos().y);
    std::mt19937 rng(std::random_device{}());
    bool crit = std::uniform_int_distribution<int>(1, 100)(rng) <= 15;
    int dmg = calcDamage(attacker->atk(), target->def(), terrainDef, crit);

    target->takeDamage(dmg);
    attacker->setAttacked(true);

    std::string msg = attacker->name() + " 攻击 " + target->name() +
                      "，造成 " + std::to_string(dmg) + " 点伤害";
    if (crit) msg += " (暴击！)";
    addMessage(str(msg), sf::Color(255, 200, 100));

    if (target->isAlive() && target->pos().manhattan(attacker->pos()) <= target->atkRange()) {
        float atkTerrainDef = map_.getDefBonus(attacker->pos().x, attacker->pos().y);
        bool counterCrit = std::uniform_int_distribution<int>(1, 100)(rng) <= 10;
        int counterDmg = calcDamage(target->atk(), attacker->def(), atkTerrainDef, counterCrit);
        attacker->takeDamage(counterDmg);

        std::string counterMsg = target->name() + " 反击，造成 " + std::to_string(counterDmg) + " 点伤害";
        if (counterCrit) counterMsg += " (暴击！)";
        addMessage(str(counterMsg), sf::Color(255, 150, 150));
    }

    if (!target->isAlive()) addMessage(str(target->name() + " 被击败！"), sf::Color::Red);
    if (!attacker->isAlive()) addMessage(str(attacker->name() + " 被击败！"), sf::Color::Red);

    deselectUnit();
    checkVictoryCondition();
}

void Game::endPlayerTurn() {
    addMessage(str("玩家回合结束。"), sf::Color(200, 200, 200));
    startEnemyTurn();
}

// ============================================================
// Enemy AI
// ============================================================
void Game::startEnemyTurn() {
    state_ = GameState::EnemyTurn;
    addMessage(str("敌方回合开始..."), sf::Color(255, 150, 100));

    for (auto& u : units_) {
        if (u->team() == Team::Enemy && u->isAlive()) {
            u->resetTurn();
        }
    }

    planEnemyActions();
    enemyActionIndex_ = 0;
    enemyThinkTimer_ = 0.5f;
}

void Game::planEnemyActions() {
    enemyActions_.clear();

    for (auto& eu : units_) {
        if (eu->team() != Team::Enemy || !eu->isAlive()) continue;

        Unit* nearestPlayer = nullptr;
        int minDist = 999;
        for (auto& pu : units_) {
            if (pu->team() != Team::Player || !pu->isAlive()) continue;
            int dist = eu->pos().manhattan(pu->pos());
            if (dist < minDist) {
                minDist = dist;
                nearestPlayer = pu.get();
            }
        }

        if (!nearestPlayer) continue;

        EnemyAction action;
        action.unit = eu.get();
        action.attackTarget = nullptr;

        if (minDist <= eu->atkRange()) {
            action.moveTarget = eu->pos();
            action.attackTarget = nearestPlayer;
        } else {
            auto reachable = map_.getReachable(eu->pos(), eu->mov());
            std::vector<Pos> validMoves;
            for (auto& p : reachable) {
                if (!getUnitAt(p)) validMoves.push_back(p);
            }
            validMoves.push_back(eu->pos());

            Pos bestMove = eu->pos();
            int bestDist = minDist;
            for (auto& p : validMoves) {
                int dist = p.manhattan(nearestPlayer->pos());
                if (dist < bestDist) {
                    bestDist = dist;
                    bestMove = p;
                }
            }
            action.moveTarget = bestMove;

            if (bestDist <= eu->atkRange()) {
                action.attackTarget = nearestPlayer;
            }
        }

        enemyActions_.push_back(action);
    }
}

void Game::executeNextEnemyAction() {
    if (enemyActionIndex_ >= static_cast<int>(enemyActions_.size())) {
        endEnemyTurn();
        return;
    }

    auto& action = enemyActions_[enemyActionIndex_];
    enemyActionIndex_++;

    if (action.moveTarget != action.unit->pos()) {
        Pos from = action.unit->pos();
        action.unit->setMoved(true);

        anim_.active = true;
        anim_.timer = 0;
        anim_.duration = 0.3f;
        anim_.from = from;
        anim_.to = action.moveTarget;
        anim_.unit = action.unit;
        anim_.onComplete = [this, action]() {
            action.unit->setPos(anim_.to);
            if (action.attackTarget) {
                float terrainDef = map_.getDefBonus(action.attackTarget->pos().x, action.attackTarget->pos().y);
                std::mt19937 rng(std::random_device{}());
                bool crit = std::uniform_int_distribution<int>(1, 100)(rng) <= 10;
                int dmg = calcDamage(action.unit->atk(), action.attackTarget->def(), terrainDef, crit);
                action.attackTarget->takeDamage(dmg);

                std::string msg = action.unit->name() + " 攻击 " + action.attackTarget->name() +
                                  "，造成 " + std::to_string(dmg) + " 点伤害";
                if (crit) msg += " (暴击！)";
                addMessage(str(msg), sf::Color(255, 150, 100));

                if (!action.attackTarget->isAlive()) {
                    addMessage(str(action.attackTarget->name() + " 被击败！"), sf::Color::Red);
                }
            }
            enemyThinkTimer_ = 0.6f;
            checkVictoryCondition();
        };
    } else {
        if (action.attackTarget) {
            float terrainDef = map_.getDefBonus(action.attackTarget->pos().x, action.attackTarget->pos().y);
            std::mt19937 rng(std::random_device{}());
            bool crit = std::uniform_int_distribution<int>(1, 100)(rng) <= 10;
            int dmg = calcDamage(action.unit->atk(), action.attackTarget->def(), terrainDef, crit);
            action.attackTarget->takeDamage(dmg);

            std::string msg = action.unit->name() + " 攻击 " + action.attackTarget->name() +
                              "，造成 " + std::to_string(dmg) + " 点伤害";
            if (crit) msg += " (暴击！)";
            addMessage(str(msg), sf::Color(255, 150, 100));

            if (!action.attackTarget->isAlive()) {
                addMessage(str(action.attackTarget->name() + " 被击败！"), sf::Color::Red);
            }
        }
        enemyThinkTimer_ = 0.6f;
        checkVictoryCondition();
    }
}

void Game::endEnemyTurn() {
    addMessage(str("敌方回合结束。"), sf::Color(200, 200, 200));
    startNewRound();
}

// ============================================================
// Game flow
// ============================================================
void Game::checkVictoryCondition() {
    bool playerAlive = false, enemyAlive = false;
    for (auto& u : units_) {
        if (!u->isAlive()) continue;
        if (u->team() == Team::Player) playerAlive = true;
        if (u->team() == Team::Enemy) enemyAlive = true;
    }

    if (!enemyAlive) {
        state_ = GameState::Victory;
        addMessage(str("所有敌人被击败！胜利！"), sf::Color::Green);
    } else if (!playerAlive) {
        state_ = GameState::Defeat;
        addMessage(str("所有我方单位阵亡...失败..."), sf::Color::Red);
    }
}

void Game::startNewRound() {
    currentTurn_++;
    for (auto& u : units_) {
        if (u->isAlive()) u->resetTurn();
    }
    state_ = GameState::PlayerIdle;
    addMessage(str("第 " + std::to_string(currentTurn_ + 1) + " 回合开始！"), sf::Color::Cyan);
}

Unit* Game::getUnitAt(Pos pos) const {
    for (auto& u : units_) {
        if (u->isAlive() && u->pos() == pos) return u.get();
    }
    return nullptr;
}

void Game::addMessage(const sf::String& text, sf::Color color) {
    messages_.push_back({text, color, 4.0f});
    if (messages_.size() > 10) messages_.erase(messages_.begin());
}

std::vector<Unit*> Game::getTurnOrder() const {
    std::vector<Unit*> alive;
    for (auto& u : units_) {
        if (u->isAlive()) alive.push_back(u.get());
    }
    std::sort(alive.begin(), alive.end(), [](Unit* a, Unit* b) {
        return a->spd() > b->spd();
    });
    return alive;
}
