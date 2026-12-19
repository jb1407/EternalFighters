#ifndef WEAPONPICKUP_HPP
#define WEAPONPICKUP_HPP

#include "raylib.h"

enum class PickupType {
    SWORD,
    SPEAR
};

class WeaponPickup {
private:
    PickupType type = PickupType::SWORD;
    Vector2 position = { 0.0f, 0.0f };
    float radius = 44.0f;
    bool active = true;
    Texture2D icon{};

    float respawnDelay = 0.5f;
    float respawnTimer = 0.0f;

    static Vector2 GetRandomPosition(int screenWidth, int screenHeight, float radius, Vector2 avoidPos);
    static Vector2 GetRandomPosition(Rectangle spawnBounds, float radius, Vector2 avoidPos);

public:
    WeaponPickup(PickupType pickupType, Texture2D pickupIcon, float pickupRadius = 44.0f, float delay = 0.5f);

    void Spawn(int screenWidth, int screenHeight, Vector2 avoidPos);
    void Spawn(Rectangle spawnBounds, Vector2 avoidPos);
    void Update(float dt, int screenWidth, int screenHeight, Vector2 avoidPos);
    void Update(float dt, Rectangle spawnBounds, Vector2 avoidPos);
    void Draw() const;
    void SetPickupAppearance(PickupType pickupType, Texture2D pickupIcon);

    bool TryCollect(const Rectangle& hurtboxRect);

    bool IsActive() const { return active; }
    Vector2 GetPosition() const { return position; }
    float GetRadius() const { return radius; }
    PickupType GetType() const { return type; }
};

#endif