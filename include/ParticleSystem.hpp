#pragma once

#include <vector>
#include "raylib.h"

enum class ParticleEffectType
{
    SWORD_RED,          // Ataques de NeonSwordRed (rojo)
    SPEAR_PURPLE,       // Ataques de PlasmaPiercer (morado)
    SWAP_WHITE,         // Cambiazo / escape detrás (blanco: salida y llegada)
    ULTIMATE_YELLOW     // Parálisis previa al Ultimate (amarillo)
};

class ParticleSystem
{
public:
    void Clear();
    void Update(float dt);
    void Draw() const;

    void SpawnSwordBurst(Vector2 origin, bool flipX, int count = 14);
    void SpawnSpearBurst(Vector2 origin, bool flipX, int count = 14);
    void SpawnSwapBurst(Vector2 origin, bool isDeparture, int count = 20);
    void SpawnUltimateChargeBurst(Vector2 origin, int count = 18);

private:
    struct Particle
    {
        Vector2 pos{};
        Vector2 vel{};
        float size = 5.0f;
        float life = 0.0f;
        float maxLife = 0.35f;
        Color color = WHITE;
        bool ring = false;
    };

    std::vector<Particle> particles;
    void SpawnRadial(Vector2 origin, Color primary, Color accent, int count, float minSpeed, float maxSpeed, float minLife, float maxLife, float minSize, float maxSize, bool withRing);
};