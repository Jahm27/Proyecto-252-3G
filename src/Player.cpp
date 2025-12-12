#include "player.h"
#include "level.h"
Player::Player()
{
    mSprite.setPosition(200.f, 200.f);
}

bool Player::loadFromFile(const std::string &path)
{
    if (!mTexture.loadFromFile(path))
        return false;

    mSprite.setTexture(mTexture);

    // Scale sprite to fit one tile (32x32)
    const float target = 32.f;
    sf::Vector2u s = mTexture.getSize();
    if (s.x > 0 && s.y > 0)
    {
        mSprite.setScale(target / s.x, target / s.y);
    }

    mSprite.setPosition(200.f, 200.f);
    return true;
}

void Player::handleInput()
{
    mVelocity = {0.f, 0.f};

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
        mVelocity.x -= mSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
        mVelocity.x += mSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::W))
        mVelocity.y -= mSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
        mVelocity.y += mSpeed;
}

void Player::update(sf::Time dt, const Level& level)
{
    sf::FloatRect b = mSprite.getGlobalBounds();

    auto toTileX = [&](float px){ return int(px) / Level::TILE; };
    auto toTileY = [&](float py){ return int(py) / Level::TILE; };

    // --- PROBES ---
    sf::Vector2f center(b.left + b.width * 0.5f, b.top + b.height * 0.5f);

    sf::Vector2f footC(b.left + b.width * 0.5f, b.top + b.height);
    sf::Vector2f footL(b.left + 2.f,            b.top + b.height);
    sf::Vector2f footR(b.left + b.width - 2.f,  b.top + b.height);

    int txC = toTileX(center.x);

    int txFC = toTileX(footC.x);
    int txFL = toTileX(footL.x);
    int txFR = toTileX(footR.x);

    // tile "en el pie" (ligeramente arriba)
    int tyFootC = toTileY(footC.y - 1.f);
    int tyFootL = toTileY(footL.y - 1.f);
    int tyFootR = toTileY(footR.y - 1.f);

    // tile "debajo del pie"
    int tyBelowC = toTileY(footC.y + 1.f);
    int tyBelowL = toTileY(footL.y + 1.f);
    int tyBelowR = toTileY(footR.y + 1.f);

    // --- Helpers ---
    auto platformAt = [&](int tx, int tyFoot, int tyBelow){
        return level.isPlatformAt(tx, tyFoot) || level.isPlatformAt(tx, tyBelow);
    };

    auto ladderInColumnRange = [&](int tx, int ty0, int ty1)
    {
        if (ty0 > ty1) std::swap(ty0, ty1);
        ty0 -= 1; ty1 += 1; // margen
        for (int ty = ty0; ty <= ty1; ++ty)
            if (level.isLadderAt(tx, ty)) return true;
        return false;
    };

    // --- Platform state (3 pies) ---
    bool onPlatform =
        platformAt(txFC, tyFootC, tyBelowC) ||
        platformAt(txFL, tyFootL, tyBelowL) ||
        platformAt(txFR, tyFootR, tyBelowR);

    // --- Ladder state (rango vertical del sprite) ---
    int tyTop    = int(b.top) / Level::TILE;
    int tyBottom = int(b.top + b.height - 1.f) / Level::TILE;

    bool onLadder = ladderInColumnRange(txC, tyTop, tyBottom);

    // --- INPUT INTENTS ---
    bool wantUp =
        sf::Keyboard::isKeyPressed(sf::Keyboard::W) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Up);

    bool wantDown =
        sf::Keyboard::isKeyPressed(sf::Keyboard::S) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Down);

    bool wantVertical = wantUp || wantDown;

    bool wantHorizontal =
        sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right);

    // --- LADDER CAPTURE (SNAP) ---
    if (!onLadder && wantVertical)
    {
        int tySnapTop = tyTop;
        int tySnapBottom = tyBottom;

        // si quieres subir, busca un poco más arriba
        if (wantUp)   { tySnapTop -= 2; tySnapBottom -= 1; }
        // si quieres bajar, busca un poco más abajo
        if (wantDown) { tySnapTop += 0; tySnapBottom += 2; }

        int candidates[3] = { txC - 1, txC, txC + 1 };

        for (int cx : candidates)
        {
            if (!ladderInColumnRange(cx, tySnapTop, tySnapBottom))
                continue;

            float ladderX = level.ladderCenterX(cx);
            float chefCenterX = b.left + b.width * 0.5f;
            float dist = std::abs(chefCenterX - ladderX);

            float capture = b.width * 0.75f; // permisivo

            if (dist <= capture)
            {
                float newLeft = ladderX - (b.width * 0.5f);
                mSprite.setPosition(newLeft, b.top);

                // refresca bounds y column
                b = mSprite.getGlobalBounds();
                txC = int(b.left + b.width * 0.5f) / Level::TILE;

                // recalcula ladder por rango ya alineado
                tyTop    = int(b.top) / Level::TILE;
                tyBottom = int(b.top + b.height - 1.f) / Level::TILE;
                onLadder = ladderInColumnRange(txC, tyTop, tyBottom);

                break;
            }
        }
    }

    // --- LADDER EXIT (sin teleport) ---
    if (onLadder && wantHorizontal)
    {
        int tyPlat = -1;

        auto hasPlatformRow = [&](int tx, int tyFoot, int tyBelow) {
            if (level.isPlatformAt(tx, tyFoot))  return tyFoot;
            if (level.isPlatformAt(tx, tyBelow)) return tyBelow;
            return -1;
        };

        tyPlat = hasPlatformRow(txFC, tyFootC, tyBelowC);
        if (tyPlat == -1) tyPlat = hasPlatformRow(txFL, tyFootL, tyBelowL);
        if (tyPlat == -1) tyPlat = hasPlatformRow(txFR, tyFootR, tyBelowR);

        if (tyPlat != -1)
        {
            float platformTopY = float(tyPlat * Level::TILE);
            float dy = platformTopY - footC.y;

            const float EXIT_TOL = 6.f;
            if (std::abs(dy) <= EXIT_TOL)
            {
                mSprite.setPosition(mSprite.getPosition().x, platformTopY - b.height);
                onLadder = false;
            }
        }
    }

    // --- MOVEMENT RULES (tu estilo original) ---
    if (!onPlatform) mVelocity.x = 0.f;
    if (!onLadder)   mVelocity.y = 0.f;
   if (onLadder)
{
    // Si hay plataforma cerca de los pies, permitimos salida; si no, no
    bool canExit =
        level.isPlatformAt(txFC, tyFootC) || level.isPlatformAt(txFC, tyBelowC) ||
        level.isPlatformAt(txFL, tyFootL) || level.isPlatformAt(txFL, tyBelowL) ||
        level.isPlatformAt(txFR, tyFootR) || level.isPlatformAt(txFR, tyBelowR);

    if (!canExit)
        mVelocity.x = 0.f;
}

    mSprite.move(mVelocity * dt.asSeconds());
}

void Player::draw(sf::RenderWindow &window) const
{
    window.draw(mSprite);
}
void Player::clampToWindow(const sf::RenderWindow &window)
{
    sf::FloatRect bounds = mSprite.getGlobalBounds();

    float minX = 0.f;
    float minY = 0.f;
    float maxX = static_cast<float>(window.getSize().x) - bounds.width;
    float maxY = static_cast<float>(window.getSize().y) - bounds.height;

    sf::Vector2f pos = mSprite.getPosition();

    if (pos.x < minX)
        pos.x = minX;
    if (pos.y < minY)
        pos.y = minY;
    if (pos.x > maxX)
        pos.x = maxX;
    if (pos.y > maxY)
        pos.y = maxY;

    mSprite.setPosition(pos);
}
void Player::setPosition(sf::Vector2f pos)
{
    mSprite.setPosition(pos);
}

sf::Vector2f Player::getPosition() const
{
    return mSprite.getPosition();
}
sf::FloatRect Player::getBounds() const
{
    return mSprite.getGlobalBounds();
}
