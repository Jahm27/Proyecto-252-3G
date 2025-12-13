#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>   // <-- MUSICA
#include <vector>
#include <random>

#include "Level.h"
#include "Player.h"
#include "Ingredient.h"
#include "Enemy.h"

class Game
{
public:
    Game();
    void run();

private:
    void processEvents();
    void update(sf::Time dt);
    void render();

    // Música
    void initMusic();
    void updateMusicState(); // por si quieres bajar volumen en GameOver, etc.

    // 👇 DECLARACIÓN CORRECTA
    sf::Vector2i randomSpawnSpot(int tilesWide, int avoidTx, int avoidTy);

    sf::Font mFont;
    sf::Text mHud;
    int mScore = 0;

    struct FloatingText
    {
        sf::Text text;
        sf::Vector2f vel{0.f, -60.f}; // sube
        float life = 0.6f;            // segundos
        float maxLife = 0.6f;
    };

    std::vector<FloatingText> mFloating; // textos flotantes
    void spawnFloatingText(const std::string &s, sf::Vector2f pos);

    // --- LIVES / RESPAWN ---
    int mLives = 3;
    bool mInvuln = false;
    sf::Time mInvulnLeft = sf::Time::Zero;

    sf::Vector2f mSpawnPos; // dónde reaparece el chef

    void killPlayer();
    void updateInvuln(sf::Time dt);

    bool mGameOver = false;
    sf::Text mGameOverText;

    void resetGame();

    std::vector<Enemy> mEnemies;

private:
    sf::RenderWindow mWindow;
    Level mLevel;
    Player mPlayer;

    std::vector<Ingredient> mIngredients;
    sf::Texture mIngredientTex;

    // 👇 RNG DEFINIDO
    std::mt19937 mRng;

    // ============ MUSICA ============
    sf::Music mBgm;
    bool mMusicLoaded = false;
    float mBgmVolumePlaying = 35.f;
    float mBgmVolumeGameOver = 18.f;
};
