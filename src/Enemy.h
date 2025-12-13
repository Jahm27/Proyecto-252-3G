#pragma once
#include <SFML/Graphics.hpp>

class Level;

class Enemy
{
public:
    Enemy();

    bool loadFromFile(const std::string &path);
    void setPosition(sf::Vector2f pos);

    void update(sf::Time dt, const Level &level);
    void draw(sf::RenderWindow &win) const;
    void setPositionTile(int tx, int ty);


    sf::FloatRect getBounds() const;

private:
    sf::Texture mTexture;
    sf::Sprite mSprite;

    float mSpeed = 90.f;
    int mDir = 1; // +1 right, -1 left

    enum class Mode
    {
        Walk,
        Climb
    };
    Mode mMode = Mode::Walk;

    int mClimbDir = 0; // -1 up, +1 down
    sf::Time mDecisionT = sf::Time::Zero;
    int mLadderTx = -1; // columna de escalera objetivo mientras sube/baja

    // ---- checks ----
    bool isOnPlatform(const Level &level) const;
    bool hasFloorAhead(const Level &level) const;

    bool onLadderColumn(const Level &level) const;

    // ---- ladder helpers ----
    // Busca una columna de escalera cercana (tx-1, tx, tx+1) en el rango vertical del sprite.
    // Si encuentra, guarda en outTx y retorna true.
    bool findNearbyLadderTx(const Level &level, int &outTx) const;

    // Alinea el enemigo al centro de la columna de escalera (usa mLadderTx si está seteado).
    void snapToLadderX(const Level &level);

    bool canContinueClimbing(const Level &level) const;
    bool platformAtFeet(const Level &level) const;
};
