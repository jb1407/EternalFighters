#include "WeaponPickup.hpp"

WeaponPickup::WeaponPickup(PickupType pickupType, Texture2D pickupIcon, float pickupRadius, float delay)
    : type(pickupType),
      position({ 0.0f, 0.0f }),
      radius(pickupRadius),
      active(true),
      icon(pickupIcon),
      respawnDelay(delay),
      respawnTimer(0.0f) {}

Vector2 WeaponPickup::GetRandomPosition(int screenWidth, int screenHeight, float radius, Vector2 avoidPos) {
    Rectangle bounds{
        0.0f,
        0.0f,
        static_cast<float>(screenWidth),
        static_cast<float>(screenHeight)
    };
    return GetRandomPosition(bounds, radius, avoidPos);
}

Vector2 WeaponPickup::GetRandomPosition(Rectangle spawnBounds, float radius, Vector2 avoidPos) {
    const float marginX = radius + 60.0f;
    const float minY = radius + 165.0f;
    const float maxY = spawnBounds.height - radius - 60.0f;

    float minX = spawnBounds.x + radius;
    float maxX = spawnBounds.x + spawnBounds.width - radius;
    float boundMinY = spawnBounds.y + radius;
    float boundMaxY = spawnBounds.y + spawnBounds.height - radius;

    float effMinX = (spawnBounds.x == 0.0f && spawnBounds.width >= 1600.0f) ? marginX : minX;
    float effMaxX = (spawnBounds.x == 0.0f && spawnBounds.width >= 1600.0f) ? (spawnBounds.width - marginX) : maxX;
    float effMinY = (spawnBounds.y == 0.0f && spawnBounds.height >= 900.0f) ? minY : boundMinY;
    float effMaxY = (spawnBounds.y == 0.0f && spawnBounds.height >= 900.0f) ? maxY : boundMaxY;

    if (effMaxX < effMinX) { effMinX = effMaxX = spawnBounds.x + spawnBounds.width * 0.5f; }
    if (effMaxY < effMinY) { effMinY = effMaxY = spawnBounds.y + spawnBounds.height * 0.5f; }

    Vector2 pos{ effMinX, effMinY };
    for (int i = 0; i < 15; ++i) {
        pos.x = static_cast<float>(GetRandomValue(static_cast<int>(effMinX), static_cast<int>(effMaxX)));
        pos.y = static_cast<float>(GetRandomValue(static_cast<int>(effMinY), static_cast<int>(effMaxY)));

        float dx = pos.x - avoidPos.x;
        float dy = pos.y - avoidPos.y;
        float minDist = radius + 90.0f;
        if ((dx * dx + dy * dy) >= (minDist * minDist)) {
            break;
        }
    }
    return pos;
}

void WeaponPickup::Spawn(int screenWidth, int screenHeight, Vector2 avoidPos) {
    position = GetRandomPosition(screenWidth, screenHeight, radius, avoidPos);
    active = true;
    respawnTimer = 0.0f;
}

void WeaponPickup::Spawn(Rectangle spawnBounds, Vector2 avoidPos) {
    position = GetRandomPosition(spawnBounds, radius, avoidPos);
    active = true;
    respawnTimer = 0.0f;
}

void WeaponPickup::Update(float dt, int screenWidth, int screenHeight, Vector2 avoidPos) {
    if (active) return;

    if (respawnTimer > 0.0f) {
        respawnTimer -= dt;
    }

    if (respawnTimer <= 0.0f) {
        Spawn(screenWidth, screenHeight, avoidPos);
    }
}

void WeaponPickup::Update(float dt, Rectangle spawnBounds, Vector2 avoidPos) {
    if (active) return;

    if (respawnTimer > 0.0f) {
        respawnTimer -= dt;
    }

    if (respawnTimer <= 0.0f) {
        Spawn(spawnBounds, avoidPos);
    }
}

void WeaponPickup::Draw() const {
    if (!active) return;

    Color bubbleFill = (type == PickupType::SPEAR) ? Fade(SKYBLUE, 0.25f) : Fade(GOLD, 0.25f);
    Color bubbleBorder = (type == PickupType::SPEAR) ? SKYBLUE : GOLD;

    DrawCircleV(position, radius, bubbleFill);
    DrawCircleLinesV(position, radius, bubbleBorder);

    if (icon.id != 0) {
        float maxDimension = radius * 1.45f;
        float imgW = static_cast<float>(icon.width);
        float imgH = static_cast<float>(icon.height);
        float scale = maxDimension / ((imgW > imgH) ? imgW : imgH);

        float drawW = imgW * scale;
        float drawH = imgH * scale;

        Rectangle src{ 0.0f, 0.0f, imgW, imgH };
        Rectangle dst{ position.x, position.y, drawW, drawH };
        Vector2 origin{ drawW * 0.5f, drawH * 0.5f };

        DrawTexturePro(icon, src, dst, origin, -45.0f, WHITE);
    }
}

bool WeaponPickup::TryCollect(const Rectangle& hurtboxRect) {
    if (!active) return false;

    if (CheckCollisionCircleRec(position, radius, hurtboxRect)) {
        active = false;
        respawnTimer = respawnDelay;
        return true;
    }

    return false;
}

void WeaponPickup::SetPickupAppearance(PickupType pickupType, Texture2D pickupIcon) {
    type = pickupType;
    icon = pickupIcon;
}