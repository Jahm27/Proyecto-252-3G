#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
class Level {
public:
    static constexpr int TILE = 32;

    Level();

    void draw(sf::RenderWindow& win) const;

    bool isPlatformAt(int tx, int ty) const;
    bool isLadderAt(int tx, int ty) const;

    // Helpers using world position (pixels)
    bool onPlatform(sf::Vector2f worldPos) const;
    bool onLadder(sf::Vector2f worldPos) const;

    int width()  const { return mW; }
    int height() const { return mH; }
    float ladderCenterX(int tx) const;
private:
    int mW, mH;
    std::vector<std::string> mGrid; // 'P' platform, 'L' ladder, '.' empty

    // debug rendering
    sf::RectangleShape mCell;
};
