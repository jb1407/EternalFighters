#include "CameraStage.hpp"
#include <algorithm>
#include <cmath>

namespace
{
    float ClampFloat(float v, float lo, float hi)
    {
        return std::max(lo, std::min(hi, v));
    }

    float LerpFloat(float a, float b, float t)
    {
        return a + (b - a) * t;
    }

    Vector2 LerpVec2(Vector2 a, Vector2 b, float t)
    {
        return { LerpFloat(a.x, b.x, t), LerpFloat(a.y, b.y, t) };
    }
} // namespace

void StageCameraRig::Init(int viewWidth, int viewHeight, const StageConfig& cfg)
{
    config = cfg;
    camera.offset = { static_cast<float>(viewWidth) * 0.5f, static_cast<float>(viewHeight) * 0.5f };
    camera.target = { config.width * 0.5f, config.height * 0.5f };
    camera.rotation = 0.0f;
    camera.zoom = ClampFloat(1.0f, config.minZoom, config.maxZoom);
    shakeTimer = 0.0f;
    shakeDuration = 0.0f;
    shakeIntensity = 0.0f;
    shakeOffset = { 0.0f, 0.0f };
    initialized = true;
}

void StageCameraRig::Reset(Vector2 p1Center, Vector2 p2Center)
{
    camera.target = {
        (p1Center.x + p2Center.x) * 0.5f,
        (p1Center.y + p2Center.y) * 0.5f + config.verticalBias
    };

    float dx = p2Center.x - p1Center.x;
    float dy = p2Center.y - p1Center.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    float span = std::max(config.maxDistance - config.minDistance, 1.0f);
    float t = ClampFloat((dist - config.minDistance) / span, 0.0f, 1.0f);
    camera.zoom = LerpFloat(config.maxZoom, config.minZoom, t);
    shakeTimer = 0.0f;
    shakeOffset = { 0.0f, 0.0f };
    initialized = true;
}

void StageCameraRig::TriggerShake(float intensity, float duration)
{
    if (duration <= 0.0f || intensity <= 0.0f) return;
    shakeIntensity = std::max(shakeIntensity, intensity);
    shakeDuration = std::max(shakeDuration, duration);
    shakeTimer = std::max(shakeTimer, duration);
}

void StageCameraRig::Update(Vector2 p1Center, Vector2 p2Center, int viewWidth, int viewHeight, float dt, bool freezeZoom)
{
    if (!initialized)
    {
        Init(viewWidth, viewHeight, config);
    }

    const float viewW = static_cast<float>(viewWidth);
    const float viewH = static_cast<float>(viewHeight);
    Vector2 baseOffset{ viewW * 0.5f, viewH * 0.5f };

    // 1. Distancia entre oponentes -> zoom dinámico (cerca = mayor zoom, lejos = menor zoom)
    float dx = p2Center.x - p1Center.x;
    float dy = p2Center.y - p1Center.y;
    float dist = std::sqrt(dx * dx + dy * dy);

    float span = std::max(config.maxDistance - config.minDistance, 1.0f);
    float distT = ClampFloat((dist - config.minDistance) / span, 0.0f, 1.0f);
    float desiredZoom = LerpFloat(config.maxZoom, config.minZoom, distT);

    // Evita que el borde visible se salga del escenario si el escenario es más pequeño que el frustum
    float minFitZoom = std::max(viewW / std::max(config.width, 1.0f), viewH / std::max(config.height, 1.0f));
    desiredZoom = std::max(desiredZoom, std::min(config.maxZoom, minFitZoom * 0.85f));

    if (!freezeZoom && dt > 0.0f)
    {
        float alphaZoom = 1.0f - std::exp(-config.zoomSmooth * dt);
        camera.zoom = LerpFloat(camera.zoom, desiredZoom, alphaZoom);
    }

    // 2. Punto medio entre oponentes
    Vector2 desiredTarget = {
        (p1Center.x + p2Center.x) * 0.5f,
        (p1Center.y + p2Center.y) * 0.5f + config.verticalBias
    };

    if (dt > 0.0f)
    {
        float alphaPos = 1.0f - std::exp(-config.targetSmooth * dt);
        camera.target = LerpVec2(camera.target, desiredTarget, alphaPos);
    }
    else
    {
        camera.target = desiredTarget;
    }

    // 3. Clamp del target para no mostrar vacío fuera del escenario
    float halfVisibleW = (viewW * 0.5f) / std::max(camera.zoom, 0.001f);
    float halfVisibleH = (viewH * 0.5f) / std::max(camera.zoom, 0.001f);

    if (config.width <= halfVisibleW * 2.0f)
        camera.target.x = config.width * 0.5f;
    else
        camera.target.x = ClampFloat(camera.target.x, halfVisibleW, config.width - halfVisibleW);

    if (config.height <= halfVisibleH * 2.0f)
        camera.target.y = config.height * 0.5f;
    else
        camera.target.y = ClampFloat(camera.target.y, halfVisibleH, config.height - halfVisibleH);

    // 4. Temblor ligero en el offset de cámara
    if (shakeTimer > 0.0f && dt > 0.0f)
    {
        shakeTimer = std::max(0.0f, shakeTimer - dt);
        float ratio = (shakeDuration > 0.0f) ? (shakeTimer / shakeDuration) : 0.0f;
        float mag = shakeIntensity * ratio;
        float rx = static_cast<float>(GetRandomValue(-100, 100)) / 100.0f;
        float ry = static_cast<float>(GetRandomValue(-100, 100)) / 100.0f;
        shakeOffset = { rx * mag, ry * mag };
        if (shakeTimer <= 0.0f)
        {
            shakeIntensity = 0.0f;
            shakeDuration = 0.0f;
            shakeOffset = { 0.0f, 0.0f };
        }
    }
    else if (shakeTimer <= 0.0f)
    {
        shakeOffset = { 0.0f, 0.0f };
    }

    camera.offset = { baseOffset.x + shakeOffset.x, baseOffset.y + shakeOffset.y };
}

void StageCameraRig::ClampEntity(Vector2& topLeftPos, Vector2 size) const
{
    topLeftPos.x = ClampFloat(topLeftPos.x, 0.0f, std::max(0.0f, config.width - size.x));
    topLeftPos.y = ClampFloat(topLeftPos.y, 0.0f, std::max(0.0f, config.height - size.y));
}

Vector2 StageCameraRig::GetSpawnCenter(Vector2 avoidPos, float radius) const
{
    const float marginX = radius + 90.0f;
    const float minY = radius + 160.0f;
    const float maxY = std::max(minY + 10.0f, config.height - radius - 90.0f);

    Vector2 pos{ config.width * 0.5f, config.height * 0.5f };
    for (int i = 0; i < 15; ++i)
    {
        pos.x = static_cast<float>(GetRandomValue(static_cast<int>(marginX), static_cast<int>(config.width - marginX)));
        pos.y = static_cast<float>(GetRandomValue(static_cast<int>(minY), static_cast<int>(maxY)));

        float dx = pos.x - avoidPos.x;
        float dy = pos.y - avoidPos.y;
        float minDist = radius + 140.0f;
        if ((dx * dx + dy * dy) >= (minDist * minDist))
        {
            break;
        }
    }
    return pos;
}

void StageCameraRig::DrawBoundsDebug() const
{
    Rectangle arena{ 0.0f, 0.0f, config.width, config.height };
    DrawRectangleLinesEx(arena, 4.0f, Fade(GOLD, 0.75f));
}