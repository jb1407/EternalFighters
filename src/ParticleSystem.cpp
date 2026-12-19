#include "ParticleSystem.hpp"
#include <algorithm>
#include <cmath>

namespace
{
    float RandRange(float lo, float hi)
    {
        float t = static_cast<float>(GetRandomValue(0, 1000)) / 1000.0f;
        return lo + (hi - lo) * t;
    }
} // namespace

void ParticleSystem::Clear()
{
    particles.clear();
}

void ParticleSystem::SpawnRadial(
    Vector2 origin,
    Color primary,
    Color accent,
    int count,
    float minSpeed,
    float maxSpeed,
    float minLife,
    float maxLife,
    float minSize,
    float maxSize,
    bool withRing)
{
    if (withRing)
    {
        Particle ring{};
        ring.pos = origin;
        ring.vel = { 0.0f, 0.0f };
        ring.size = minSize * 1.4f;
        ring.life = maxLife * 0.85f;
        ring.maxLife = maxLife * 0.85f;
        ring.color = primary;
        ring.ring = true;
        particles.push_back(ring);
    }

    for (int i = 0; i < count; ++i)
    {
        float angle = RandRange(0.0f, 6.2831853f);
        float speed = RandRange(minSpeed, maxSpeed);
        float life = RandRange(minLife, maxLife);

        Particle p{};
        p.pos = origin;
        p.vel = { std::cos(angle) * speed, std::sin(angle) * speed };
        p.size = RandRange(minSize, maxSize);
        p.life = life;
        p.maxLife = life;
        p.color = (i % 3 == 0) ? accent : primary;
        p.ring = false;
        particles.push_back(p);
    }
}

void ParticleSystem::SpawnSwordBurst(Vector2 origin, bool flipX, int count)
{
    const Color redPrimary{ 255, 55, 65, 255 };
    const Color redAccent{ 255, 150, 120, 255 };
    SpawnRadial(origin, redPrimary, redAccent, count, 140.0f, 440.0f, 0.18f, 0.36f, 4.0f, 9.5f, true);

    float dir = flipX ? -1.0f : 1.0f;
    for (int i = 0; i < count / 2; ++i)
    {
        Particle slash{};
        slash.pos = { origin.x + RandRange(-20.0f, 20.0f), origin.y + RandRange(-25.0f, 25.0f) };
        slash.vel = { dir * RandRange(260.0f, 580.0f), RandRange(-90.0f, 90.0f) };
        slash.size = RandRange(12.0f, 24.0f);
        slash.life = RandRange(0.14f, 0.25f);
        slash.maxLife = slash.life;
        slash.color = redPrimary;
        slash.ring = false;
        particles.push_back(slash);
    }
}

void ParticleSystem::SpawnSpearBurst(Vector2 origin, bool flipX, int count)
{
    const Color purplePrimary{ 185, 70, 255, 255 };
    const Color purpleAccent{ 235, 165, 255, 255 };
    SpawnRadial(origin, purplePrimary, purpleAccent, count, 160.0f, 490.0f, 0.18f, 0.38f, 4.0f, 9.0f, true);

    float dir = flipX ? -1.0f : 1.0f;
    for (int i = 0; i < count / 2; ++i)
    {
        Particle bolt{};
        bolt.pos = { origin.x + RandRange(-15.0f, 15.0f), origin.y + RandRange(-18.0f, 18.0f) };
        bolt.vel = { dir * RandRange(360.0f, 720.0f), RandRange(-50.0f, 50.0f) };
        bolt.size = RandRange(14.0f, 28.0f);
        bolt.life = RandRange(0.14f, 0.24f);
        bolt.maxLife = bolt.life;
        bolt.color = purpleAccent;
        bolt.ring = false;
        particles.push_back(bolt);
    }
}

void ParticleSystem::SpawnSwapBurst(Vector2 origin, bool isDeparture, int count)
{
    const Color whitePrimary{ 245, 248, 255, 255 };
    const Color whiteAccent{ 195, 225, 255, 255 };
    float minSpd = isDeparture ? 120.0f : 220.0f;
    float maxSpd = isDeparture ? 360.0f : 520.0f;
    SpawnRadial(origin, whitePrimary, whiteAccent, count, minSpd, maxSpd, 0.22f, 0.42f, 5.0f, 11.0f, true);
}

void ParticleSystem::SpawnUltimateChargeBurst(Vector2 origin, int count)
{
    const Color yellowPrimary{ 255, 225, 45, 255 };
    const Color yellowAccent{ 255, 250, 175, 255 };
    SpawnRadial(origin, yellowPrimary, yellowAccent, count, 90.0f, 320.0f, 0.20f, 0.35f, 4.5f, 10.0f, true);
}

void ParticleSystem::Update(float dt)
{
    if (dt <= 0.0f) return;

    for (Particle& p : particles)
    {
        p.life -= dt;
        if (p.ring)
        {
            p.size += 240.0f * dt;
        }
        else
        {
            p.pos.x += p.vel.x * dt;
            p.pos.y += p.vel.y * dt;
            p.vel.x *= std::max(0.0f, 1.0f - 4.5f * dt);
            p.vel.y *= std::max(0.0f, 1.0f - 4.5f * dt);
        }
    }

    particles.erase(
        std::remove_if(particles.begin(), particles.end(), [](const Particle& p) { return p.life <= 0.0f; }),
        particles.end()
    );
}

void ParticleSystem::Draw() const
{
    for (const Particle& p : particles)
    {
        float alpha = std::max(0.0f, std::min(1.0f, p.life / std::max(0.001f, p.maxLife)));
        Color c = Fade(p.color, alpha);
        if (p.ring)
        {
            DrawCircleLinesV(p.pos, p.size, c);
            DrawCircleLinesV(p.pos, std::max(1.0f, p.size - 3.0f), Fade(WHITE, alpha * 0.6f));
        }
        else
        {
            DrawCircleV(p.pos, p.size * (0.4f + 0.6f * alpha), c);
        }
    }
}