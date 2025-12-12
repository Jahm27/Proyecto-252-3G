#include "level.h"
float Level::ladderCenterX(int tx) const {
    return (tx * TILE) + (TILE * 0.5f);
}
Level::Level() : mW(25), mH(18) {
    // Simple test map (25x18). P=platform, L=ladder
   mGrid = {
    ".........................", // 0
    ".........................", // 1
    "PPPPPPPPPPPPPPPPPPPPPPPPP", // 2  plataforma full
    ".....L.........L.........", // 3  escaleras
    ".....L.........L.........", // 4
    "PPPPPPPPPPPPPPPPPPPPPPPPP", // 5
    "...............L....L....", // 6
    "...............L....L....", // 7
    "PPPPPPPPPPPPPPPPPPPPPPPPP", // 8
    ".....L.........L.........", // 9
    ".....L.........L.........", // 10
    "PPPPPPPPPPPPPPPPPPPPPPPPP", // 11
    "..........L....L....L....", // 12
    "..........L....L....L....", // 13
    "PPPPPPPPPPPPPPPPPPPPPPPPP", // 14 plataforma full
    ".........................", // 15
    ".........................", // 16
    ".........................", // 17
};


    mCell.setSize(sf::Vector2f((float)TILE, (float)TILE));
}

void Level::draw(sf::RenderWindow& win) const {
    for (int y = 0; y < mH; ++y) {
        for (int x = 0; x < mW; ++x) {
            char c = mGrid[y][x];
            if (c == '.') continue;

            sf::RectangleShape cell(sf::Vector2f((float)TILE, (float)TILE));
            cell.setPosition((float)(x * TILE), (float)(y * TILE));

            if (c == 'P') cell.setFillColor(sf::Color(100, 100, 255)); // platform
            if (c == 'L') cell.setFillColor(sf::Color(255, 200, 50));  // ladder

            win.draw(cell);
        }
    }
}

bool Level::isPlatformAt(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= mW || ty >= mH) return false;
    return mGrid[ty][tx] == 'P';
}

bool Level::isLadderAt(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= mW || ty >= mH) return false;
    return mGrid[ty][tx] == 'L';
}

bool Level::onPlatform(sf::Vector2f worldPos) const {
    int tx = (int)(worldPos.x) / TILE;
    int ty = (int)(worldPos.y) / TILE;
    return isPlatformAt(tx, ty);
}

bool Level::onLadder(sf::Vector2f worldPos) const {
    int tx = (int)(worldPos.x) / TILE;
    int ty = (int)(worldPos.y) / TILE;
    return isLadderAt(tx, ty);
}
