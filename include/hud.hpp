#pragma once
#include <raylib.h>

struct FighterHUDState {
    const char* label = "PLAYER";
    float health = 100.0f;
    float maxHealth = 100.0f;
    float energy = 100.0f;
    float maxEnergy = 100.0f;

    int wins = 0;
    int maxWins = 2;

    bool hasWeapon = false;
    int activeWeaponSlot = 1; // 1 = Weapon 1, 2 = Weapon 2
    Texture2D weapon1Icon{};
    Texture2D weapon2Icon{};
    float weaponTimer = 0.0f;

    // Barra inferior de cambio de arma en combo (2 espacios: 0.0f a 2.0f)
    float weaponSwapCharges = 2.0f;
    float maxWeaponSwapCharges = 2.0f;

    // Barra defensiva de escudo dividida en 3 segmentos (0.0f a 100.0f)
    float shieldEnergy = 100.0f;
    float maxShieldEnergy = 100.0f;
    float shieldCap = 100.0f;
    bool isShielding = false;
    float shieldCapTimer = 0.0f;
};

class HUD {
public:
    static void Draw(
    int screenWidth,
    int screenHeight,
    const FighterHUDState& leftFighter,
    const FighterHUDState& rightFighter,
    Font menuFont,
    int currentRound,
    int maxRounds,
    float roundTimer
);
static void Draw(
    int screenWidth,
    int screenHeight,
    const FighterHUDState& leftFighter,
    const FighterHUDState& rightFighter,
    Font menuFont
);
};