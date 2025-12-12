#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <random>

#include "Level.h"
#include "Player.h"
#include "Ingredient.h"

class Game
{
public:
    Game();
    void run();

private:
    void processEvents();
    void update(sf::Time dt);
    void render();

    // 👇 DECLARACIÓN CORRECTA
    sf::Vector2i randomSpawnSpot(int tilesWide, int avoidTx, int avoidTy);
    sf::Font mFont;
    sf::Text mHud;
    int mScore = 0;

private:
    sf::RenderWindow mWindow;
    Level mLevel;
    Player mPlayer;

    std::vector<Ingredient> mIngredients;
    sf::Texture mIngredientTex;

    // 👇 RNG DEFINIDO
    std::mt19937 mRng;
};
