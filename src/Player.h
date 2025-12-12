#pragma once
#include <SFML/Graphics.hpp>
#include <string>
class Level;
class Player {
public:
    Player();
    bool loadFromFile(const std::string& path);
    void handleInput();
    void update(sf::Time dt, const Level& level);
    void draw(sf::RenderWindow& window) const;
    void clampToWindow(const sf::RenderWindow& window);
    void setPosition(sf::Vector2f pos);
    sf::Vector2f getPosition() const;
    sf::FloatRect getBounds() const;

private:
    sf::Texture mTexture;
    sf::Sprite mSprite;
    sf::Vector2f mVelocity{0.f, 0.f};
    float mSpeed = 220.f;
};
