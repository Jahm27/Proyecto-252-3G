#include "Enemy.h"
#include "level.h"
#include <cmath>
#include <random>


Enemy::Enemy() {}

bool Enemy::loadFromFile(const std::string &path)
{
    if (!mTexture.loadFromFile(path))
        return false;

    mSprite.setTexture(mTexture);

    // escala a 1 tile (32x32)
    const float target = 32.f;
    sf::Vector2u s = mTexture.getSize();
    if (s.x > 0 && s.y > 0)
    {
        mSprite.setScale(target / s.x, target / s.y);
    }
    return true;
}

void Enemy::setPosition(sf::Vector2f pos)
{
    mSprite.setPosition(pos);
}

sf::FloatRect Enemy::getBounds() const
{
    return mSprite.getGlobalBounds();
}

bool Enemy::isOnPlatform(const Level& level) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();

    sf::Vector2f foot(b.left + b.width * 0.5f, b.top + b.height);

    int tx = int(foot.x) / Level::TILE;

    // tile donde cae el pie (ligeramente arriba) y el de abajo
    int tyFoot  = int(foot.y - 1.f) / Level::TILE;
    int tyBelow = int(foot.y + 1.f) / Level::TILE;

    return level.isPlatformAt(tx, tyFoot) || level.isPlatformAt(tx, tyBelow);
}

bool Enemy::hasFloorAhead(const Level& level) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();

    // punto adelante en X (según dirección)
    float aheadX = (mDir > 0) ? (b.left + b.width + 2.f) : (b.left - 2.f);
    float footY  = b.top + b.height;

    int tx = int(aheadX) / Level::TILE;

    int tyFoot  = int(footY - 1.f) / Level::TILE;
    int tyBelow = int(footY + 1.f) / Level::TILE;

    return level.isPlatformAt(tx, tyFoot) || level.isPlatformAt(tx, tyBelow);
}


void Enemy::update(sf::Time dt, const Level &level)
{
    // Si no está sobre plataforma, no camina (evita caer al vacío)
    if (!isOnPlatform(level))
        return;

    // si no hay piso adelante, se da la vuelta
    if (!hasFloorAhead(level))
        mDir *= -1;

    // mover
    mSprite.move((mSpeed * mDir) * dt.asSeconds(), 0.f);

    // si se salió y quedó sin piso, corrige y gira
    if (!hasFloorAhead(level))
        mDir *= -1;

    // flip visual opcional
    mSprite.setScale(std::abs(mSprite.getScale().x) * (mDir > 0 ? 1.f : -1.f),
                     mSprite.getScale().y);
}

void Enemy::draw(sf::RenderWindow &win) const
{
    win.draw(mSprite);
}
