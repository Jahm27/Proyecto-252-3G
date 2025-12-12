#include "Game.h"
#include <iostream>
#include <random>

sf::Vector2i Game::randomSpawnSpot(int tilesWide, int avoidTx, int avoidTy)
{
    // filas donde sabes que hay plataforma (según tu mGrid actual)
    static const int platformRows[] = {2, 5, 8, 11, 14};

    std::uniform_int_distribution<int> distRow(0, (int)(sizeof(platformRows) / sizeof(platformRows[0])) - 1);
    std::uniform_int_distribution<int> distX(0, mLevel.width() - tilesWide - 1);

    for (int tries = 0; tries < 2000; ++tries)
    {
        int y = platformRows[distRow(mRng)];
        int x = distX(mRng);

        bool ok = true;
        for (int i = 0; i < tilesWide; ++i)
        {
            if (!mLevel.isPlatformAt(x + i, y))
            {
                ok = false;
                break;
            }
        }
        if (!ok)
            continue;

        // evitar respawn encima del jugador
        if (y == avoidTy && avoidTx >= x && avoidTx < x + tilesWide)
            continue;

        return {x, y};
    }

    // fallback: spawnea seguro en una plataforma conocida
    return {1, 2};
}

Game::Game()
    : mWindow(sf::VideoMode(800, 600), "BurgerTime Clone")
{
    mWindow.setFramerateLimit(60);

    if (!mFont.loadFromFile("assets/fonts/arcade.otf"))
    {
        std::cerr << "ERROR cargando font assets/fonts/arcade.otf\n";
    }

    mHud.setFont(mFont);
    mHud.setCharacterSize(22);
    mHud.setFillColor(sf::Color::White);
    mHud.setPosition(10.f, 10.f);
    mHud.setString("SCORE: 0");

    if (!mPlayer.loadFromFile("assets/textures/player.png"))
    {
        std::cerr << "ERROR cargando player.png\n";
    }
    mPlayer.setPosition({6.f * Level::TILE, 2.f * Level::TILE});

    // --- INGREDIENTES ---
    if (!mIngredientTex.loadFromFile("assets/textures/ingredient.png"))
    {
        std::cerr << "ERROR cargando ingredient.png\n";
    }

    // RNG
    std::random_device rd;
    mRng.seed(rd());

    // Crea 3 ingredientes (ancho 2 tiles como tú los tenías)
    mIngredients.clear();
    mIngredients.emplace_back(mIngredientTex, 2);
    mIngredients.emplace_back(mIngredientTex, 2);
    mIngredients.emplace_back(mIngredientTex, 2);

    // Spawn inicial (evita el tile del jugador por seguridad)
    sf::FloatRect pb = mPlayer.getBounds();
    int ptx = int((pb.left + pb.width * 0.5f)) / Level::TILE;
    int pty = int((pb.top + pb.height) + 1.f) / Level::TILE;

    mIngredients[0].setTilePos({4, 5});
    mIngredients[1].setTilePos({9, 8});
    mIngredients[2].setTilePos({14, 11});

    for (auto &ing : mIngredients)
    {
        if (ing.tryPopAt(ptx, pty))
        {
            mScore += 100;
            mHud.setString("SCORE: " + std::to_string(mScore));

            ing.setTilePos(randomSpawnSpot(ing.tilesWide(), ptx, pty));
        }
    }
}

void Game::run()
{
    sf::Clock clock;
    while (mWindow.isOpen())
    {
        sf::Time dt = clock.restart();
        processEvents();
        update(dt);
        render();
    }
}

void Game::processEvents()
{
    sf::Event event;
    while (mWindow.pollEvent(event))
    {
        if (event.type == sf::Event::Closed)
            mWindow.close();
    }
}

void Game::update(sf::Time dt)
{
    mPlayer.handleInput();
    mPlayer.update(dt, mLevel);
    mPlayer.clampToWindow(mWindow);

    // --- PLAYER FOOT TILE ---
    sf::FloatRect pb = mPlayer.getBounds();
    sf::Vector2f foot(pb.left + pb.width * 0.5f, pb.top + pb.height);

    int ptx = int(foot.x) / Level::TILE;
    int pty = int(foot.y + 1.f) / Level::TILE;

    // --- POP + RESPAWN ---
    for (auto &ing : mIngredients)
    {
        ing.updateCooldown(dt);

        if (ing.tryPopAt(ptx, pty))
        {
            mScore += 100;
            mHud.setString("SCORE: " + std::to_string(mScore));
            ing.setTilePos(randomSpawnSpot(ing.tilesWide(), ptx, pty));
        }
    }
}

void Game::render()
{
    mWindow.clear(sf::Color(40, 40, 40));

    mLevel.draw(mWindow);

    for (auto &ing : mIngredients)
        ing.draw(mWindow);

    mPlayer.draw(mWindow);
    mWindow.draw(mHud);

    mWindow.display();
}
