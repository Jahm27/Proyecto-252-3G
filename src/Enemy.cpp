#include "Enemy.h"
#include "level.h"
#include <cmath>
#include <random>

// RNG global sencillo (para decisiones random)
static std::mt19937 &rng()
{
    static std::mt19937 r{std::random_device{}()};
    return r;
}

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

    // RESET de estado al spawnear
    mMode = Mode::Walk;
    mDir = 1;
    mClimbDir = 0;
    mLadderTx = -1;
    mDecisionT = sf::Time::Zero;
}

sf::FloatRect Enemy::getBounds() const
{
    return mSprite.getGlobalBounds();
}

// ---------------- PLATFORM CHECKS ----------------
bool Enemy::isOnPlatform(const Level &level) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();
    sf::Vector2f foot(b.left + b.width * 0.5f, b.top + b.height);

    int tx = int(foot.x) / Level::TILE;
    int tyFoot = int(foot.y - 1.f) / Level::TILE;
    int tyBelow = int(foot.y + 1.f) / Level::TILE;

    return level.isPlatformAt(tx, tyFoot) || level.isPlatformAt(tx, tyBelow);
}

bool Enemy::hasFloorAhead(const Level &level) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();
    float aheadX = (mDir > 0) ? (b.left + b.width + 2.f) : (b.left - 2.f);
    float footY = b.top + b.height;

    int tx = int(aheadX) / Level::TILE;
    int tyFoot = int(footY - 1.f) / Level::TILE;
    int tyBelow = int(footY + 1.f) / Level::TILE;

    return level.isPlatformAt(tx, tyFoot) || level.isPlatformAt(tx, tyBelow);
}

// ---------------- LADDER HELPERS ----------------
bool Enemy::platformAtFeet(const Level &level) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();
    sf::Vector2f foot(b.left + b.width * 0.5f, b.top + b.height);

    int tx = int(foot.x) / Level::TILE;
    int tyFoot = int(foot.y - 1.f) / Level::TILE;
    int tyBelow = int(foot.y + 1.f) / Level::TILE;

    return level.isPlatformAt(tx, tyFoot) || level.isPlatformAt(tx, tyBelow);
}

bool Enemy::findNearbyLadderTx(const Level &level, int &outTx) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();
    float cx = b.left + b.width * 0.5f;

    int txC = int(cx) / Level::TILE;
    int tyTop = int(b.top) / Level::TILE;
    int tyBottom = int(b.top + b.height - 1.f) / Level::TILE;

    int candidates[3] = {txC - 1, txC, txC + 1};

    for (int cxTx : candidates)
    {
        for (int ty = tyTop - 1; ty <= tyBottom + 1; ++ty)
        {
            if (level.isLadderAt(cxTx, ty))
            {
                outTx = cxTx;
                return true;
            }
        }
    }
    return false;
}

void Enemy::snapToLadderX(const Level &level)
{
    sf::FloatRect b = mSprite.getGlobalBounds();

    int tx = mLadderTx;
    if (tx < 0)
    {
        float centerX = b.left + b.width * 0.5f;
        tx = int(centerX) / Level::TILE;
    }

    float ladderX = level.ladderCenterX(tx);
    float newLeft = ladderX - (b.width * 0.5f);
    mSprite.setPosition(newLeft, b.top);
}

// ---------------- UPDATE ----------------
void Enemy::update(sf::Time dt, const Level &level)
{
    if (mMode == Mode::Climb && mClimbDir == 0)
        mMode = Mode::Walk;

    float ds = dt.asSeconds();

    mDecisionT -= dt;
    if (mDecisionT < sf::Time::Zero)
        mDecisionT = sf::Time::Zero;

    // ================= WALK =================
    if (mMode == Mode::Walk)
    {
        if (!isOnPlatform(level))
        {
            mSprite.move(0.f, 2.f);
            if (!isOnPlatform(level))
                return;
        }

        if (mDecisionT == sf::Time::Zero)
        {
            int ladderTx = -1;
            if (findNearbyLadderTx(level, ladderTx))
            {
                std::uniform_int_distribution<int> dirPick(0, 1);

                mMode = Mode::Climb;
                mClimbDir = (dirPick(rng()) == 0) ? -1 : +1;
                mLadderTx = ladderTx;

                snapToLadderX(level);
                mDecisionT = sf::seconds(0.15f);
            }
        }

        if (!hasFloorAhead(level))
            mDir *= -1;

        mSprite.move((mSpeed * mDir) * ds, 0.f);

        mSprite.setScale(std::abs(mSprite.getScale().x) * (mDir > 0 ? 1.f : -1.f),
                         mSprite.getScale().y);
    }
    // ================= CLIMB =================
    else
    {
        snapToLadderX(level);
        mSprite.move(0.f, (mSpeed * mClimbDir) * ds);

        // ==== AJUSTE PRO ====
        if (platformAtFeet(level))
        {
            mMode = Mode::Walk;
            mLadderTx = -1;

            // tu valor elegido
            mDecisionT = sf::seconds(0.6f);

            // PRO PUSH
            float push = (mClimbDir < 0) ? 12.f : 24.f;
            mSprite.move(float(mDir) * push, 0.f);

            mClimbDir = 0;
            return;
        }

        sf::FloatRect b = mSprite.getGlobalBounds();
        sf::Vector2f center(b.left + b.width * 0.5f, b.top + b.height * 0.5f);
        int ty = int(center.y) / Level::TILE;

        bool ladderHere =
            level.isLadderAt(mLadderTx, ty) ||
            level.isLadderAt(mLadderTx, ty - 1) ||
            level.isLadderAt(mLadderTx, ty + 1);

        if (!ladderHere)
        {
            mMode = Mode::Walk;
            mLadderTx = -1;
            mDecisionT = sf::seconds(0.6f);
            mClimbDir = 0;
            return;
        }
    }
}

void Enemy::draw(sf::RenderWindow &win) const
{
    win.draw(mSprite);
}

void Enemy::setPositionTile(int tx, int ty)
{
    auto b = mSprite.getGlobalBounds();
    float x = tx * Level::TILE + (Level::TILE - b.width) * 0.5f;
    float y = ty * Level::TILE + (Level::TILE - b.height);
    setPosition({x, y});
}
