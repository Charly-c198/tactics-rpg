#pragma once
#include "Common.h"
#include "Map.h"
#include "Unit.h"

class Game {
public:
    Game();
    void run();
    void restart();

private:
    // SFML
    sf::RenderWindow window_;
    sf::Font font_;

    // Game objects
    Map map_;
    std::vector<std::unique_ptr<Unit>> units_;
    int nextUnitId_ = 0;

    // State
    GameState state_ = GameState::PlayerIdle;
    Unit* selectedUnit_ = nullptr;
    std::vector<Pos> moveRange_;
    std::vector<Pos> attackRange_;
    int currentTurn_ = 0;
    bool showHelp_ = false;

    // Animation
    struct AnimState {
        bool active = false;
        float timer = 0;
        float duration = 0.4f;
        Pos from, to;
        Unit* unit = nullptr;
        std::function<void()> onComplete;
    } anim_;

    // Message log
    struct Message {
        sf::String text;
        sf::Color color;
        float timer;  // seconds to display
    };
    std::vector<Message> messages_;

    // Enemy turn
    float enemyThinkTimer_ = 0;
    int enemyActionIndex_ = 0;
    struct EnemyAction {
        Unit* unit;
        Pos moveTarget;
        Unit* attackTarget;  // nullptr if just moving
    };
    std::vector<EnemyAction> enemyActions_;

    // Core loop
    void handleEvents();
    void update(float dt);
    void render();

    // Player actions
    void onMapClick(int gx, int gy);
    void selectUnit(Unit* unit);
    void deselectUnit();
    void showMoveRange(Unit* unit);
    void showAttackRange(Unit* unit);
    void moveUnit(Unit* unit, Pos target);
    void attackUnit(Unit* attacker, Unit* target);
    void endPlayerTurn();

    // Enemy AI
    void startEnemyTurn();
    void planEnemyActions();
    void executeNextEnemyAction();
    void endEnemyTurn();

    // Game flow
    void checkVictoryCondition();
    void startNewRound();
    Unit* getUnitAt(Pos pos) const;
    void addMessage(const sf::String& text, sf::Color color = sf::Color::White);

    // Turn order
    std::vector<Unit*> getTurnOrder() const;

    // UI
    void drawUI();
    void drawHelp();
    void drawGrid();
    void drawUnits();
};
