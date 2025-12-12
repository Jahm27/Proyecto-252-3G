#include "Ingredient.h"
#include "level.h"

Ingredient::Ingredient(sf::Texture& tex, int tilesWide)
: mTilesWide(tilesWide)
{
    mSprite.setTexture(tex);

    // Escalar a (tilesWide*TILE) x (TILE)
    auto s = tex.getSize();
    if (s.x > 0 && s.y > 0) {
        mSprite.setScale((mTilesWide * float(Level::TILE)) / s.x,
                         (float(Level::TILE)) / s.y);
    }

    syncSpriteToTile();
}

void Ingredient::syncSpriteToTile()
{
    mSprite.setPosition(float(mTilePos.x * Level::TILE),
                        float(mTilePos.y * Level::TILE));
}

void Ingredient::setTilePos(sf::Vector2i tilePos)
{
    mTilePos = tilePos;
    mActive = true;
    syncSpriteToTile();
}

bool Ingredient::tryPopAt(int tx, int ty)
{
    if (!canPop()) return false;

    if (!mActive) return false;

    // Debe estar en la misma fila del ingrediente y dentro de su ancho
    if (ty != mTilePos.y) return false;
    if (tx < mTilePos.x || tx >= mTilePos.x + mTilesWide) return false;

    // POP: desactiva (no se dibuja), Game lo respawnea
    mActive = false;
    startCooldown();

    return true;
}

void Ingredient::draw(sf::RenderWindow& win) const
{
    if (!mActive) return;
    win.draw(mSprite);
}
void Ingredient::updateCooldown(sf::Time dt)
{
    if (mCooldown > sf::Time::Zero)
        mCooldown -= dt;
    if (mCooldown < sf::Time::Zero)
        mCooldown = sf::Time::Zero;
}

bool Ingredient::canPop() const
{
    return mCooldown == sf::Time::Zero;
}

void Ingredient::startCooldown()
{
    mCooldown = mCooldownMax;
}

