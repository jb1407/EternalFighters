#include "hud.hpp"
#include <algorithm>
#include <cmath>

namespace {
float Clamp01(float val) {
    if (val < 0.0f) return 0.0f;
    if (val > 1.0f) return 1.0f;
    return val;
}

void DrawStackedSingleHealthBar(Rectangle rect, float hp, float maxHp) {
    DrawRectangleRec(rect, Fade(BLACK, 0.65f));

    if (maxHp <= 0.0f) {
        DrawRectangleLinesEx(rect, 2.0f, WHITE);
        return;
    }

    float clampedHp = std::max(0.0f, std::min(hp, maxHp));
    float halfMaxHp = maxHp * 0.5f;

    if (clampedHp > halfMaxHp) {
        // Primera barra/fase (100% -> 50% de vida total): verde mientras se gasta
        float firstBarPct = Clamp01((clampedHp - halfMaxHp) / halfMaxHp);
        DrawRectangleRec({ rect.x, rect.y, rect.width * firstBarPct, rect.height }, GREEN);
    } else if (clampedHp > 0.0f) {
        // Segunda barra/fase (50% -> 0% de vida total): amarilla hasta su mitad, roja al bajar de la mitad
        float secondBarPct = Clamp01(clampedHp / halfMaxHp);
        Color secondBarColor = (secondBarPct > 0.5f) ? YELLOW : RED;
        DrawRectangleRec({ rect.x, rect.y, rect.width * secondBarPct, rect.height }, secondBarColor);
    }

    // Marca divisoria sutil al 50% para indicar el umbral entre la primera y segunda barra
    float midX = rect.x + rect.width * 0.5f;
    DrawLineEx({ midX, rect.y + 2.0f }, { midX, rect.y + rect.height - 2.0f }, 1.5f, Fade(WHITE, 0.45f));

    DrawRectangleLinesEx(rect, 2.0f, WHITE);
}

void DrawShieldBar3Segments(Rectangle rect, float shield, float maxShield, float shieldCap, bool isShielding, float capTimer, bool alignRight, Font font) {
    float maxVal = (maxShield > 0.0f) ? maxShield : 100.0f;
    float clampedShield = std::max(0.0f, std::min(shield, maxVal));
    float clampedCap = std::max(0.0f, std::min(shieldCap, maxVal));

    float shieldPct = Clamp01(clampedShield / maxVal);
    float capPct = Clamp01(clampedCap / maxVal);

    DrawRectangleRec(rect, Fade(BLACK, 0.70f));

    // Marca visual del límite máximo actual (si fue recortado por un escape de combo)
    if (capPct < 0.999f) {
        float capX = alignRight ? (rect.x + rect.width * (1.0f - capPct)) : (rect.x + rect.width * capPct);
        Rectangle lockedZone = alignRight
            ? Rectangle{ rect.x, rect.y, capX - rect.x, rect.height }
            : Rectangle{ capX, rect.y, (rect.x + rect.width) - capX, rect.height };
        DrawRectangleRec(lockedZone, Fade(MAROON, 0.45f));
        DrawLineEx({ capX, rect.y }, { capX, rect.y + rect.height }, 2.0f, RED);
    }

    Color barColor = isShielding ? Color{ 80, 220, 255, 255 } : Color{ 60, 150, 230, 255 };
    if (shieldPct <= 0.334f) {
        barColor = ORANGE;
    }

    if (!alignRight) {
        DrawRectangleRec({ rect.x, rect.y, rect.width * shieldPct, rect.height }, barColor);
    } else {
        float fillW = rect.width * shieldPct;
        DrawRectangleRec({ rect.x + (rect.width - fillW), rect.y, fillW, rect.height }, barColor);
    }

    // Divisiones de los 3 segmentos (1/3 y 2/3)
    float seg1X = rect.x + rect.width * (1.0f / 3.0f);
    float seg2X = rect.x + rect.width * (2.0f / 3.0f);
    DrawLineEx({ seg1X, rect.y + 1.0f }, { seg1X, rect.y + rect.height - 1.0f }, 2.0f, WHITE);
    DrawLineEx({ seg2X, rect.y + 1.0f }, { seg2X, rect.y + rect.height - 1.0f }, 2.0f, WHITE);
    DrawRectangleLinesEx(rect, 2.0f, isShielding ? WHITE : LIGHTGRAY);

    const char* info = (capTimer > 0.0f)
        ? TextFormat("ESCUDO %.0f/%.0f (TOPE %.1fs)", clampedShield, clampedCap, capTimer)
        : TextFormat("ESCUDO %.0f/%.0f", clampedShield, clampedCap);
    Vector2 infoSize = MeasureTextEx(font, info, 12.0f, 1.0f);
    float infoX = alignRight ? (rect.x + rect.width - infoSize.x) : rect.x;
    DrawTextEx(font, info, { infoX, rect.y + rect.height + 2.0f }, 12.0f, 1.0f, (capTimer > 0.0f) ? YELLOW : LIGHTGRAY);
}

void DrawWeaponSlotBox(Rectangle box, const char* slotTag, Texture2D icon, bool hasItem, bool isInUse, Font font) {
    float thickness = isInUse ? 4.0f : 1.8f;
    Color borderColor = isInUse ? GOLD : (hasItem ? WHITE : LIGHTGRAY);
    Color bgColor = isInUse ? Fade(GOLD, 0.16f) : Fade(BLACK, 0.65f);

    DrawRectangleRec(box, bgColor);

    if (hasItem && icon.id != 0) {
        float pad = 6.0f;
        float maxW = box.width - pad * 2.0f;
        float maxH = box.height - pad * 2.0f;
        float imgW = static_cast<float>(icon.width);
        float imgH = static_cast<float>(icon.height);
        float scale = std::min(maxW / imgW, maxH / imgH);

        float drawW = imgW * scale;
        float drawH = imgH * scale;

        Rectangle src{ 0.0f, 0.0f, imgW, imgH };
        Rectangle dst{ box.x + box.width * 0.5f, box.y + box.height * 0.5f, drawW, drawH };
        DrawTexturePro(icon, src, dst, { drawW * 0.5f, drawH * 0.5f }, -35.0f, WHITE);
    } else {
        DrawTextEx(font, slotTag, { box.x + 6.0f, box.y + box.height * 0.5f - 7.0f }, 13.0f, 1.0f, GRAY);
    }

    DrawRectangleLinesEx(box, thickness, borderColor);
}

void DrawFighterPanel(int screenWidth, const FighterHUDState& fighter, bool alignRight, Font font) {
    const float marginX = 28.0f;
    const float marginY = 24.0f;
    const float panelWidth = screenWidth * 0.34f;

    const float labelHeight = 24.0f;
    const float hpBarHeight = 26.0f;

    const float pipSize = 14.0f;
    const float pipGap = 6.0f;
    const float pipTopGap = 8.0f;
    const float lowerGap = 8.0f;

    const float slotW = 64.0f;
    const float slotH = 50.0f;
    const float slotGap = 8.0f;
    const float energyHeight = 10.0f;

    float baseX = alignRight ? (static_cast<float>(screenWidth) - marginX - panelWidth) : marginX;
    float rightEdge = baseX + panelWidth;
    float y = marginY;

    // 1. Etiqueta superior (PLAYER / CPU)
    Vector2 labelPos = alignRight
        ? Vector2{ baseX + panelWidth - 110.0f, y }
        : Vector2{ baseX, y };
    DrawTextEx(font, fighter.label ? fighter.label : "PLAYER", labelPos, 22.0f, 2.0f, WHITE);
    y += labelHeight + 6.0f;

    // 2. Una sola barra de vida con dos fases (verde -> amarilla -> roja al llegar a su mitad)
    Rectangle hpRect{ baseX, y, panelWidth, hpBarHeight };
    DrawStackedSingleHealthBar(hpRect, fighter.health, fighter.maxHealth);

    y += hpBarHeight + pipTopGap;

    // 2b. Cuadritos azules de rondas ganadas debajo de la barra de vida
    int pipsToDraw = std::max(2, fighter.maxWins);
    int wonCount = std::max(0, std::min(fighter.wins, pipsToDraw));
    float totalPipsW = (pipsToDraw * pipSize) + ((pipsToDraw - 1) * pipGap);

    for (int i = 0; i < pipsToDraw; ++i) {
        float pipX = alignRight
            ? (rightEdge - totalPipsW + i * (pipSize + pipGap))
            : (baseX + i * (pipSize + pipGap));
        Rectangle pipRect{ pipX, y, pipSize, pipSize };
        bool earned = (i < wonCount);
        DrawRectangleRec(pipRect, earned ? SKYBLUE : Fade(BLACK, 0.55f));
        DrawRectangleLinesEx(pipRect, 1.5f, earned ? WHITE : LIGHTGRAY);
    }

    y += pipSize + lowerGap;

    // 3. Cajas Weapon 1 / Weapon 2 + barra fina de energía
    float ePct = (fighter.maxEnergy > 0.0f) ? Clamp01(fighter.energy / fighter.maxEnergy) : 0.0f;
    bool isUltimateReady = (ePct >= 1.0f);

    Color energyColor = RED;
    if (isUltimateReady) {
        energyColor = SKYBLUE;
    } else if (ePct >= 0.75f) {
        energyColor = GREEN;
    } else if (ePct >= 0.50f) {
        energyColor = YELLOW;
    } else if (ePct >= 0.25f) {
        energyColor = ORANGE;
    }

    float finalH = isUltimateReady ? (energyHeight + 6.0f) : energyHeight;
    float finalY = y + (slotH - finalH) * 0.5f;

    bool w1HasIcon = (fighter.weapon1Icon.id != 0);
    bool w2HasIcon = (fighter.weapon2Icon.id != 0);
    bool w1Active = fighter.hasWeapon && w1HasIcon && (fighter.activeWeaponSlot == 1);
    bool w2Active = fighter.hasWeapon && w2HasIcon && (fighter.activeWeaponSlot == 2);

    if (!alignRight) {
        Rectangle w1Box{ baseX, y, slotW, slotH };
        Rectangle w2Box{ baseX + slotW + slotGap, y, slotW, slotH };

        DrawWeaponSlotBox(w1Box, "W1", fighter.weapon1Icon, w1HasIcon, w1Active, font);
        DrawWeaponSlotBox(w2Box, "W2", fighter.weapon2Icon, w2HasIcon, w2Active, font);

        float energyX = w2Box.x + slotW + slotGap + 8.0f;
        float energyW = std::max(40.0f, rightEdge - energyX);
        Rectangle energyBg{ energyX, finalY, energyW, finalH };
        DrawRectangleRec(energyBg, Fade(BLACK, 0.65f));
        DrawRectangleRec({ energyBg.x, energyBg.y, energyBg.width * ePct, energyBg.height }, energyColor);
        DrawRectangleLinesEx(energyBg, 1.5f, isUltimateReady ? SKYBLUE : WHITE);

        y += slotH + 8.0f;
        Rectangle shieldRect{ baseX, y, panelWidth, 10.0f };
        DrawShieldBar3Segments(
            shieldRect,
            fighter.shieldEnergy,
            fighter.maxShieldEnergy,
            fighter.shieldCap,
            fighter.isShielding,
            fighter.shieldCapTimer,
            alignRight,
            font
        );
     
    } else {
        Rectangle w2Box{ rightEdge - slotW, y, slotW, slotH };
        Rectangle w1Box{ w2Box.x - slotGap - slotW, y, slotW, slotH };

        DrawWeaponSlotBox(w1Box, "W1", fighter.weapon1Icon, w1HasIcon, w1Active, font);
        DrawWeaponSlotBox(w2Box, "W2", fighter.weapon2Icon, w2HasIcon, w2Active, font);

        float energyW = std::max(40.0f, (w1Box.x - slotGap - 8.0f) - baseX);
        float energyX = w1Box.x - slotGap - 8.0f - energyW;
        Rectangle energyBg{ energyX, finalY, energyW, finalH };
        DrawRectangleRec(energyBg, Fade(BLACK, 0.65f));
        float fillW = energyBg.width * ePct;
        DrawRectangleRec({ energyBg.x + (energyBg.width - fillW), energyBg.y, fillW, energyBg.height }, energyColor);
        DrawRectangleLinesEx(energyBg, 1.5f, isUltimateReady ? SKYBLUE : WHITE);
        
        y += slotH + 8.0f;
        Rectangle shieldRect{ baseX, y, panelWidth, 10.0f };
        DrawShieldBar3Segments(
            shieldRect,
            fighter.shieldEnergy,
            fighter.maxShieldEnergy,
            fighter.shieldCap,
            fighter.isShielding,
            fighter.shieldCapTimer,
            alignRight,
            font
        );
    }
}

void DrawCenterRoundClock(int screenWidth, int currentRound, int maxRounds, float roundTimer, Font font) {
    int clampedRound = std::max(1, std::min(currentRound, maxRounds));
    int secondsLeft = std::max(0, static_cast<int>(std::ceil(roundTimer)));

    const char* roundText = TextFormat("ROUND %d", clampedRound);
    const char* timeText = TextFormat("%02d", secondsLeft);

    float roundFontSize = 20.0f;
    float timeFontSize = 64.0f;

    Vector2 roundSize = MeasureTextEx(font, roundText, roundFontSize, 1.5f);
    Vector2 timeSize = MeasureTextEx(font, timeText, timeFontSize, 2.0f);

    float boxW = std::max(150.0f, std::max(roundSize.x, timeSize.x) + 28.0f);
    float boxH = 160.0f;
    float boxX = (static_cast<float>(screenWidth) - boxW) * 0.5f;
    float boxY = 40.0f;

    Rectangle box{ boxX, boxY, boxW, boxH };
    Color timerColor = (secondsLeft <= 10) ? RED : WHITE;
    Color borderColor = (secondsLeft <= 10) ? RED : GOLD;

    DrawRectangleRec(box, Fade(BLACK, 0.75f));
    DrawRectangleLinesEx(box, 3.0f, borderColor);

    float roundX = boxX + (boxW - roundSize.x) * 0.5f;
    float roundY = boxY + 12.0f;
    DrawTextEx(font, roundText, { roundX, roundY }, roundFontSize, 1.5f, GOLD);

    float lowerAreaTop = roundY + roundSize.y;
    float lowerAreaHeight = (boxY + boxH) - lowerAreaTop;
    float timeX = boxX + (boxW - timeSize.x) * 0.5f;
    float timeY = lowerAreaTop + (lowerAreaHeight - timeSize.y) * 0.5f;
    DrawTextEx(font, timeText, { timeX, timeY }, timeFontSize, 2.0f, timerColor);
}

void DrawBottomWeaponSwapBar(int screenWidth, int screenHeight, const FighterHUDState& fighter, bool alignRight, Font font) {
    float maxCharges = (fighter.maxWeaponSwapCharges > 0.0f) ? fighter.maxWeaponSwapCharges : 2.0f;
    float charges = std::max(0.0f, std::min(fighter.weaponSwapCharges, maxCharges));
    float pct = Clamp01(charges / maxCharges);

    const float barW = 240.0f;
    const float barH = 16.0f;
    const float marginX = 28.0f;
    const float marginY = 24.0f;

    float x = alignRight ? (static_cast<float>(screenWidth) - marginX - barW) : marginX;
    float y = static_cast<float>(screenHeight) - marginY - barH;

    Rectangle bg{ x, y, barW, barH };
    Color fillColor = (charges >= 1.0f) ? SKYBLUE : (charges > 0.0f ? ORANGE : DARKGRAY);

    DrawRectangleRec(bg, Fade(BLACK, 0.75f));

    if (!alignRight) {
        DrawRectangleRec({ bg.x, bg.y, bg.width * pct, bg.height }, fillColor);
    } else {
        float fillW = bg.width * pct;
        DrawRectangleRec({ bg.x + (bg.width - fillW), bg.y, fillW, bg.height }, fillColor);
    }

    // Divisor central de los 2 espacios
    float midX = bg.x + bg.width * 0.5f;
    DrawLineEx({ midX, bg.y + 1.0f }, { midX, bg.y + bg.height - 1.0f }, 2.0f, WHITE);
    DrawRectangleLinesEx(bg, 2.0f, (charges >= 1.0f) ? SKYBLUE : LIGHTGRAY);

    const char* tag = TextFormat("CAMBIO (%.1f/2)", charges);
    Vector2 tagSize = MeasureTextEx(font, tag, 14.0f, 1.0f);
    float tagX = alignRight ? (bg.x + bg.width - tagSize.x) : bg.x;
    DrawTextEx(font, tag, { tagX, bg.y - tagSize.y - 4.0f }, 14.0f, 1.0f, WHITE);
}

void DrawRemainingWeaponTimer(int screenWidth, int screenHeight, const FighterHUDState& fighter, bool alignRight, Font font) {
    if (!fighter.hasWeapon || fighter.weaponTimer <= 0.0f) return;

    const char* text = TextFormat("Tiempo restante: %.1fs", fighter.weaponTimer);
    float fontSize = 20.0f;
    Vector2 measured = MeasureTextEx(font, text, fontSize, 1.5f);

    float marginX = 28.0f;
    // Subida por encima de la barra inferior de 2 espacios
    float marginY = 66.0f;
    float x = alignRight
        ? (static_cast<float>(screenWidth) - marginX - measured.x)
        : marginX;
    float y = static_cast<float>(screenHeight) - marginY - measured.y;

    Rectangle pill{ x - 12.0f, y - 6.0f, measured.x + 24.0f, measured.y + 12.0f };
    DrawRectangleRec(pill, Fade(BLACK, 0.75f));
    DrawRectangleLinesEx(pill, 2.0f, GOLD);
    DrawTextEx(font, text, { x, y }, fontSize, 1.5f, YELLOW);
}
} // namespace

void HUD::Draw(
    int screenWidth,
    int screenHeight,
    const FighterHUDState& leftFighter,
    const FighterHUDState& rightFighter,
    Font menuFont,
    int currentRound,
    int maxRounds,
    float roundTimer
) {
    Font fontToUse = (menuFont.texture.id != 0) ? menuFont : GetFontDefault();

    DrawFighterPanel(screenWidth, leftFighter, false, fontToUse);
    DrawFighterPanel(screenWidth, rightFighter, true, fontToUse);
    DrawCenterRoundClock(screenWidth, currentRound, maxRounds, roundTimer, fontToUse);

    DrawRemainingWeaponTimer(screenWidth, screenHeight, leftFighter, false, fontToUse);
    DrawRemainingWeaponTimer(screenWidth, screenHeight, rightFighter, true, fontToUse);

    DrawBottomWeaponSwapBar(screenWidth, screenHeight, leftFighter, false, fontToUse);
    DrawBottomWeaponSwapBar(screenWidth, screenHeight, rightFighter, true, fontToUse);
}

void HUD::Draw(
    int screenWidth,
    int screenHeight,
    const FighterHUDState& leftFighter,
    const FighterHUDState& rightFighter,
    Font menuFont
) {
    HUD::Draw(screenWidth, screenHeight, leftFighter, rightFighter, menuFont, 1, 3, 90.0f);
}