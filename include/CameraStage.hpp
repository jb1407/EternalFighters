#pragma once

#include "raylib.h"

struct StageConfig
{
    float width = 2600.0f;       // Ancho jugable del escenario (prueba 2200 - 3400)
    float height = 1350.0f;      // Alto jugable del escenario (prueba 1100 - 1600)
    float floorY = 1120.0f;      // Referencia opcional si luego quieres suelo
    float minZoom = 0.58f;       // Más alejado cuando los luchadores están muy lejos
    float maxZoom = 1.15f;       // Más cerca cuando están pegados
    float minDistance = 220.0f;  // Distancia a partir de la cual empieza a alejarse
    float maxDistance = 1350.0f; // Distancia donde llega a minZoom
    float zoomSmooth = 6.0f;     // Velocidad de interpolación del zoom
    float targetSmooth = 7.5f;   // Velocidad de seguimiento del centro
    float verticalBias = -45.0f; // Pequeño ajuste vertical del encuadre
};

struct StageCameraRig
{
    StageConfig config{};
    Camera2D camera{};
    bool initialized = false;

    float shakeTimer = 0.0f;
    float shakeDuration = 0.0f;
    float shakeIntensity = 0.0f;
    Vector2 shakeOffset{ 0.0f, 0.0f };

    void Init(int viewWidth, int viewHeight, const StageConfig& cfg);
    void Reset(Vector2 p1Center, Vector2 p2Center);
    void TriggerShake(float intensity, float duration);
    void Update(Vector2 p1Center, Vector2 p2Center, int viewWidth, int viewHeight, float dt, bool freezeZoom = false);
    void ClampEntity(Vector2& topLeftPos, Vector2 size) const;
    Vector2 GetSpawnCenter(Vector2 avoidPos, float radius) const;
    void DrawBoundsDebug() const;
};