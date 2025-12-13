#include "Enemy.h"
#include "level.h"
#include <cmath>
#include <random>

// RNG global sencillo (para decisiones random)
static std::mt19937& rng()
{
    static std::mt19937 r{ std::random_device{}() };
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
}

sf::FloatRect Enemy::getBounds() const
{
    return mSprite.getGlobalBounds();
}

// ---------------- PLATFORM CHECKS (robustos) ----------------
bool Enemy::isOnPlatform(const Level& level) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();
    sf::Vector2f foot(b.left + b.width * 0.5f, b.top + b.height);

    int tx = int(foot.x) / Level::TILE;
    int tyFoot  = int(foot.y - 1.f) / Level::TILE;
    int tyBelow = int(foot.y + 1.f) / Level::TILE;

    return level.isPlatformAt(tx, tyFoot) || level.isPlatformAt(tx, tyBelow);
}

bool Enemy::hasFloorAhead(const Level& level) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();
    float aheadX = (mDir > 0) ? (b.left + b.width + 2.f) : (b.left - 2.f);
    float footY  = b.top + b.height;

    int tx = int(aheadX) / Level::TILE;
    int tyFoot  = int(footY - 1.f) / Level::TILE;
    int tyBelow = int(footY + 1.f) / Level::TILE;

    return level.isPlatformAt(tx, tyFoot) || level.isPlatformAt(tx, tyBelow);
}

// ---------------- LADDER HELPERS ----------------
bool Enemy::onLadderColumn(const Level& level) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();
    sf::Vector2f center(b.left + b.width * 0.5f, b.top + b.height * 0.5f);

    int tx = int(center.x) / Level::TILE;

    int tyTop    = int(b.top) / Level::TILE;
    int tyBottom = int(b.top + b.height - 1.f) / Level::TILE;

    for (int ty = tyTop - 1; ty <= tyBottom + 1; ++ty)
        if (level.isLadderAt(tx, ty)) return true;

    return false;
}

void Enemy::snapToLadderX(const Level& level)
{
    sf::FloatRect b = mSprite.getGlobalBounds();
    float centerX = b.left + b.width * 0.5f;
    int tx = int(centerX) / Level::TILE;

    float ladderX = level.ladderCenterX(tx);
    float newLeft = ladderX - (b.width * 0.5f);
    mSprite.setPosition(newLeft, b.top);
}

bool Enemy::platformAtFeet(const Level& level) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();
    sf::Vector2f foot(b.left + b.width * 0.5f, b.top + b.height);

    int tx = int(foot.x) / Level::TILE;
    int tyFoot  = int(foot.y - 1.f) / Level::TILE;
    int tyBelow = int(foot.y + 1.f) / Level::TILE;

    return level.isPlatformAt(tx, tyFoot) || level.isPlatformAt(tx, tyBelow);
}

bool Enemy::canContinueClimbing(const Level& level) const
{
    sf::FloatRect b = mSprite.getGlobalBounds();
    sf::Vector2f center(b.left + b.width * 0.5f, b.top + b.height * 0.5f);

    int tx = int(center.x) / Level::TILE;
    int ty = int(center.y) / Level::TILE;

    int nextTy = ty + (mClimbDir > 0 ? 1 : -1);

    return level.isLadderAt(tx, nextTy) || level.isLadderAt(tx, nextTy + 1);
}

// ---------------- UPDATE ----------------
void Enemy::update(sf::Time dt, const Level &level)
{
    float ds = dt.asSeconds();

    // cooldown para decidir usar escalera (evita que cambie de modo cada frame)
    mDecisionT -= dt;
    if (mDecisionT < sf::Time::Zero) mDecisionT = sf::Time::Zero;

    if (mMode == Mode::Walk)
    {
        if (!isOnPlatform(level))
            return;

        // si pisa una columna de escalera, a veces decide subir/bajar
        if (onLadderColumn(level) && mDecisionT == sf::Time::Zero)
        {
            std::uniform_real_distribution<float> p(0.f, 1.f);
            std::uniform_int_distribution<int> dirPick(0, 1);
            std::uniform_real_distribution<float> cooldown(0.6f, 1.4f);

            // 35% chance de entrar a la escalera
            if (p(rng()) < 0.35f)
            {
                mMode = Mode::Climb;
                mClimbDir = (dirPick(rng()) == 0) ? -1 : +1; // up/down
                snapToLadderX(level);
            }

            mDecisionT = sf::seconds(cooldown(rng()));
        }

        // caminar normal
        if (!hasFloorAhead(level))
            mDir *= -1;

        mSprite.move((mSpeed * mDir) * ds, 0.f);

        // flip visual
        mSprite.setScale(std::abs(mSprite.getScale().x) * (mDir > 0 ? 1.f : -1.f),
                         mSprite.getScale().y);
    }
    else // Mode::Climb
    {
        // mantener X centrado
        snapToLadderX(level);

        // si ya no hay escalera en esa dirección, vuelve a caminar
        if (!canContinueClimbing(level))
        {
            mMode = Mode::Walk;
            return;
        }

        // mover vertical
        mSprite.move(0.f, (mSpeed * mClimbDir) * ds);

        // si toca plataforma: chance de salir a caminar
        if (platformAtFeet(level))
        {
            std::uniform_real_distribution<float> p(0.f, 1.f);
            if (p(rng()) < 0.25f)
                mMode = Mode::Walk;
        }
    }
}

void Enemy::draw(sf::RenderWindow &win) const
{
    win.draw(mSprite);
}