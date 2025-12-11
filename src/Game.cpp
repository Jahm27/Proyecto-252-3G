#include "Game.h"

Game::Game()
    : mWindow(sf::VideoMode(800, 600), "BurgerTime Clone")
{
    mWindow.setFramerateLimit(60);
}

void Game::run()
{
    sf::Clock clock;
    while (mWindow.isOpen())
    {
        sf::Time deltaTime = clock.restart();
        processEvents();
        update(deltaTime);
        render();
    }
}

void Game::processEvents()
{
    sf::Event event;
    while (mWindow.pollEvent(event))
    {
        if (event.type == sf::Event::Closed)
        {
            mWindow.close();
        }
        // Aquí luego metemos input del jugador
    }
}

void Game::update(sf::Time deltaTime)
{
    // Aquí luego actualizamos Player, Enemies, etc.
}

void Game::render()
{
    mWindow.clear();
    // Aquí dibujamos todo: escenario, player, enemigos, HUD...
    mWindow.display();
}
