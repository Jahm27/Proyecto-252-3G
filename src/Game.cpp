#include "Game.h"
#include <iostream>
#include <random>
#include <algorithm>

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

void Game::spawnFloatingText(const std::string &s, sf::Vector2f pos)
{
    FloatingText ft;
    ft.life = 0.8f;
    ft.maxLife = 0.8f;
    ft.vel = {0.f, -70.f};

    ft.text.setFont(mFont);
    ft.text.setCharacterSize(28);              // MÁS grande
    ft.text.setFillColor(sf::Color::Yellow);   // MÁS visible
    ft.text.setOutlineColor(sf::Color::Black); // borde para contraste
    ft.text.setOutlineThickness(2.f);
    ft.text.setString(s);

    sf::FloatRect r = ft.text.getLocalBounds();
    ft.text.setOrigin(r.left + r.width * 0.5f, r.top + r.height * 0.5f);

    ft.text.setPosition(pos);

    mFloating.push_back(ft);
}

// =================== MUSICA ===================
void Game::initMusic()
{
    // OJO: crea la carpeta assets/audio/ y mete bgm.ogg
    // Si usas WAV: cambia a "assets/audio/bgm.wav"
    if (!mBgm.openFromFile("assets/audio/bgm.ogg"))
    {
        std::cerr << "ERROR cargando musica assets/audio/bgm.ogg\n";
        mMusicLoaded = false;
        return;
    }

    mMusicLoaded = true;
    mBgm.setLoop(true);
    mBgm.setVolume(mBgmVolumePlaying);
    mBgm.play();
}

void Game::updateMusicState()
{
    if (!mMusicLoaded)
        return;

    // Si quieres que en GameOver baje el volumen (o lo pauses), aquí
    if (mGameOver)
    {
        mBgm.setVolume(mBgmVolumeGameOver);
        // Alternativa: pausar
        // if (mBgm.getStatus() == sf::Music::Playing) mBgm.pause();
    }
    else
    {
        mBgm.setVolume(mBgmVolumePlaying);
        // Alternativa: reanudar si estaba pausado
        if (mBgm.getStatus() != sf::Music::Playing)
            mBgm.play();
    }
}
// ==============================================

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

    mGameOverText.setFont(mFont);
    mGameOverText.setCharacterSize(48);
    mGameOverText.setFillColor(sf::Color::Red);
    mGameOverText.setString("GAME OVER\nPress R");
    sf::FloatRect r = mGameOverText.getLocalBounds();
    mGameOverText.setOrigin(r.left + r.width * 0.5f, r.top + r.height * 0.5f);
    mGameOverText.setPosition(400.f, 300.f); // centro de 800x600

    if (!mPlayer.loadFromFile("assets/textures/player.png"))
    {
        std::cerr << "ERROR cargando player.png\n";
    }

    mPlayer.setPosition({6.f * Level::TILE, 2.f * Level::TILE});
    mSpawnPos = {6.f * Level::TILE, 2.f * Level::TILE};
    mPlayer.setPosition(mSpawnPos);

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
            // 1) Score
            mScore += 100;
            if (ing.tryPopAt(ptx, pty))
            {
                mScore += 100;

                mHud.setString(
                    "SCORE: " + std::to_string(mScore) +
                    "   LIVES: " + std::to_string(mLives));

                ing.setTilePos(randomSpawnSpot(ing.tilesWide(), ptx, pty));
            }

            // 2) POP visual (+100 flotante)
            std::cout << "POP!\n";
            sf::FloatRect pb2 = mPlayer.getBounds();
            sf::Vector2f popPos(pb2.left + pb2.width * 0.5f, pb2.top + 10.f);
            spawnFloatingText("+100", popPos);

            // 3) Respawn del ingrediente
            ing.setTilePos(randomSpawnSpot(ing.tilesWide(), ptx, pty));
        }
    }

    // =========================
    // ENEMIES (4) - FIX REAL
    // =========================
    mEnemies.clear();
    mEnemies.resize(4);

    if (!mEnemies[0].loadFromFile("assets/textures/enemy1.png"))
        std::cerr << "ERROR cargando enemy1.png\n";
    if (!mEnemies[1].loadFromFile("assets/textures/enemy2.png"))
        std::cerr << "ERROR cargando enemy2.png\n";
    if (!mEnemies[2].loadFromFile("assets/textures/enemy1.png"))
        std::cerr << "ERROR cargando enemy1.png\n";
    if (!mEnemies[3].loadFromFile("assets/textures/enemy2.png"))
        std::cerr << "ERROR cargando enemy2.png\n";

    // Spawns alineados a plataformas (filas: 2,5,8,11,14)
    mEnemies[0].setPositionTile(4, 5);
    mEnemies[1].setPositionTile(16, 11);
    mEnemies[2].setPositionTile(2, 8);
    mEnemies[3].setPositionTile(20, 14);
    // =========================

    mLives = 3;
    mScore = 0;

    mHud.setString("SCORE: 0   LIVES: " + std::to_string(mLives));

    // ====== INICIAR MUSICA ======
    initMusic();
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
    // Mantener música “coherente” con el estado
    updateMusicState();

    if (mGameOver)
    {
        // reiniciar con R
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::R))
            resetGame();

        return; // no actualizar player/ingredientes
    }

    mPlayer.handleInput();
    mPlayer.update(dt, mLevel);
    mPlayer.clampToWindow(mWindow);
    updateInvuln(dt);

    // --- PLAYER FOOT TILE ---
    sf::FloatRect pb = mPlayer.getBounds();
    sf::Vector2f foot(pb.left + pb.width * 0.5f, pb.top + pb.height);

    int ptx = int(foot.x) / Level::TILE;
    int pty = int(foot.y + 1.f) / Level::TILE;

    // --- ENEMIES ---
    for (auto &e : mEnemies)
    {
        e.update(dt, mLevel);

        // colisión con player
        if (e.getBounds().intersects(mPlayer.getBounds()))
            killPlayer();
    }

    // --- POP + RESPAWN ---
    for (auto &ing : mIngredients)
    {
        ing.updateCooldown(dt);

        if (ing.tryPopAt(ptx, pty))
        {
            mScore += 100;
            mHud.setString(
                "SCORE: " + std::to_string(mScore) +
                "   LIVES: " + std::to_string(mLives));

            ing.setTilePos(randomSpawnSpot(ing.tilesWide(), ptx, pty));
        }
    }

    // --- UPDATE FLOATING TEXTS ---
    float ds = dt.asSeconds();
    for (auto &ft : mFloating)
    {
        ft.life -= ds;
        ft.text.move(ft.vel * ds);

        // Fade out
        float t = (ft.life <= 0.f) ? 0.f : (ft.life / ft.maxLife);
        sf::Color c = ft.text.getFillColor();
        c.a = static_cast<sf::Uint8>(255.f * t);
        ft.text.setFillColor(c);
    }

    // borrar los que ya murieron
    mFloating.erase(
        std::remove_if(mFloating.begin(), mFloating.end(),
                       [](const FloatingText &ft)
                       { return ft.life <= 0.f; }),
        mFloating.end());

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::K))
        killPlayer();
}

void Game::render()
{
    mWindow.clear(sf::Color(40, 40, 40));

    mLevel.draw(mWindow);

    for (auto &ing : mIngredients)
        ing.draw(mWindow);

    // DIBUJA PLAYER UNA SOLA VEZ (con parpadeo si invuln)
    if (!mInvuln)
    {
        mPlayer.draw(mWindow);
    }
    else
    {
        static bool blink = false;
        blink = !blink;
        if (blink)
            mPlayer.draw(mWindow);
    }

    for (auto &e : mEnemies)
        e.draw(mWindow);

    for (auto &ft : mFloating)
        mWindow.draw(ft.text);

    mWindow.draw(mHud);
    if (mGameOver)
        mWindow.draw(mGameOverText);

    mWindow.display();
}

void Game::killPlayer()
{
    // Si ya está en Game Over o invulnerable, no hacer nada
    if (mGameOver)
        return;
    if (mInvuln)
        return;

    // Quitar una vida
    mLives--;

    // ¿Se acabaron las vidas?
    if (mLives <= 0)
    {
        mLives = 0;
        mGameOver = true;

        // Actualiza HUD
        mHud.setString(
            "SCORE: " + std::to_string(mScore) +
            "   LIVES: " + std::to_string(mLives));

        return; // ❗ NO respawn, NO invulnerabilidad
    }

    // --- TODAVÍA HAY VIDAS: RESPAWN NORMAL ---
    mPlayer.setPosition(mSpawnPos);

    mInvuln = true;
    mInvulnLeft = sf::seconds(1.2f);

    // Actualiza HUD
    mHud.setString(
        "SCORE: " + std::to_string(mScore) +
        "   LIVES: " + std::to_string(mLives));
}

void Game::updateInvuln(sf::Time dt)
{
    if (!mInvuln)
        return;

    mInvulnLeft -= dt;
    if (mInvulnLeft <= sf::Time::Zero)
    {
        mInvuln = false;
        mInvulnLeft = sf::Time::Zero;
    }
}

void Game::resetGame()
{
    mScore = 0;
    mLives = 3;
    mGameOver = false;

    mInvuln = false;
    mInvulnLeft = sf::Time::Zero;

    mPlayer.setPosition(mSpawnPos);

    mHud.setString("SCORE: " + std::to_string(mScore) + "   LIVES: " + std::to_string(mLives));

    // respawnea ingredientes
    sf::FloatRect pb = mPlayer.getBounds();
    int ptx = int((pb.left + pb.width * 0.5f)) / Level::TILE;
    int pty = int((pb.top + pb.height) + 1.f) / Level::TILE;

    for (auto &ing : mIngredients)
        ing.setTilePos(randomSpawnSpot(ing.tilesWide(), ptx, pty));

    // Música normal otra vez
    updateMusicState();
}
