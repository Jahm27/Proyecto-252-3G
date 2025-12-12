#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/System/Time.hpp>

class Ingredient {
public:
    Ingredient(sf::Texture& tex, int tilesWide);

    void setTilePos(sf::Vector2i tilePos); // reposiciona (spawn)

    // Cooldown (anti pop infinito)
    void updateCooldown(sf::Time dt);

    // true si el player lo pisa -> pop (respawn lo hace Game)
    bool tryPopAt(int tx, int ty);

    void draw(sf::RenderWindow& win) const;

    int tilesWide() const { return mTilesWide; }
    sf::Vector2i tilePos() const { return mTilePos; }
    bool isActive() const { return mActive; }

private:
    void syncSpriteToTile();

    bool canPop() const;
    void startCooldown();

    sf::Sprite mSprite;
    sf::Vector2i mTilePos{0,0};
    int mTilesWide = 4;
    bool mActive = true;

    sf::Time mCooldown = sf::Time::Zero;
    sf::Time mCooldownMax = sf::milliseconds(250); // ajusta 150-400ms a gusto
};
