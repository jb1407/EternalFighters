#include <cstdlib>
#include <ctime>
#include "raylib.h"
#include "CombatSystem.hpp"
#include "enemyAI.hpp"
#include "hitbox.hpp"
#include "WeaponPickup.hpp"
#include "hud.hpp"
#include "menu.hpp"

namespace
{
    struct FighterRuntimeState
    {
        float energy = 0.0f;
        float hitStunTimer = 0.0f;
        float knockbackTimer = 0.0f;
        float knockbackDirX = 0.0f;
        float knockbackSpeed = 2200.0f;
        bool lastHitWasPunch = false;
        float invulnTimer = 0.0f;
        float blinkAccum = 0.0f;
        bool drawVisible = true;
        bool ultimateReady = false;
        float weapon1Timer = 0.0f;
        float weapon2Timer = 0.0f;
    };

    struct CombatTuning
    {
        int playerMaxHealth = 200;
        float maxEnergy = 100.0f;
        int maxRounds = 3;
        float roundDuration = 60.0f;
        float playerHitStunDuration = 0.80f;
        float postStunInvulnDuration = 2.50f;
        float punchKnockbackDuration = 0.15f;
        float punchKnockbackSpeed = 1350.0f;
        float weaponKnockbackDuration = 0.24f;
        float weaponKnockbackSpeed = 2200.0f;
        float blinkInterval = 0.07f;
        float equipDuration = 15.0f;
    };

    Color GetRoundStageColor(int round)
    {
        switch (round)
        {
        case 1:  return (Color){110, 116, 130, 255};
        case 2:  return (Color){88, 102, 134, 255};
        case 3:  return (Color){128, 86, 98, 255};
        default: return (Color){110, 116, 130, 255};
        }
    }

    void ClampPositionToScreen(Vector2& pos, int screenWidth, int screenHeight)
    {
        if (pos.x < 0.0f) pos.x = 0.0f;
        if (pos.y < 0.0f) pos.y = 0.0f;
        if (pos.x > static_cast<float>(screenWidth) - 115.0f) pos.x = static_cast<float>(screenWidth) - 115.0f;
        if (pos.y > static_cast<float>(screenHeight) - 200.0f) pos.y = static_cast<float>(screenHeight) - 200.0f;
    }

    Difficulty MapDifficulty(int diffIndex)
    {
        if (diffIndex == 0) return Difficulty::EASY;
        if (diffIndex == 2) return Difficulty::HARD;
        return Difficulty::MEDIUM;
    }

    Weapon* GetActiveWeaponPtr(Player& p)
    {
        return (p.GetActualWeapon() == Weapon2) ? p.GetWeapon2() : p.GetWeapon1();
    }

    void ResetFighterState(
        Player& player,
        Combat& combat,
        bool isP2,
        FighterRuntimeState& state,
        Vector2& pos,
        Vector2& off1,
        Vector2& off2,
        Vector2 startPos,
        const CombatTuning& tuning)
    {
        pos = startPos;
        off1 = pos;
        off2 = pos;

        state = FighterRuntimeState{};
        state.knockbackSpeed = tuning.weaponKnockbackSpeed;

        player.SetHealth(tuning.playerMaxHealth);
        player.SetShieldEnergy(tuning.playerMaxHealth);
        player.SetWeapon1(nullptr);
        player.SetWeapon2(nullptr);
        player.SetActualWeapon(Weapon1);
        player.SetIsAttack(false);

        if (isP2) combat.ForceNeutralOnHitStunP2();
        else      combat.ForceNeutralOnHitStunP1();
    }

    void EquipPickupToPlayer(
        Player& p,
        Weapon* swordPtr,
        Weapon* spearPtr,
        PickupType pickedType,
        float duration,
        float& w1Timer,
        float& w2Timer)
    {
        Weapon* incoming = (pickedType == PickupType::SPEAR) ? spearPtr : swordPtr;
        if (incoming == nullptr) return;

        if (p.GetWeapon1() == incoming)
        {
            w1Timer = duration;
            p.SetActualWeapon(Weapon1);
            return;
        }
        if (p.GetWeapon2() == incoming)
        {
            w2Timer = duration;
            p.SetActualWeapon(Weapon2);
            return;
        }

        if (p.GetWeapon1() == nullptr)
        {
            p.SetWeapon1(incoming);
            w1Timer = duration;
            p.SetActualWeapon(Weapon1);
            return;
        }

        if (p.GetWeapon2() == nullptr)
        {
            p.SetWeapon2(incoming);
            w2Timer = duration;
            p.SetActualWeapon(Weapon2);
            return;
        }
    }

    void UpdateStunKnockbackAndBlink(
        float dt,
        int screenWidth,
        int screenHeight,
        FighterRuntimeState& state,
        Vector2& pos,
        Vector2& off1,
        Vector2& off2,
        const CombatTuning& tuning)
    {
        if (state.hitStunTimer > 0.0f)
        {
            state.hitStunTimer -= dt;
            state.drawVisible = true;
            if (state.hitStunTimer <= 0.0f)
            {
                state.hitStunTimer = 0.0f;
                state.knockbackTimer = state.lastHitWasPunch ? tuning.punchKnockbackDuration : tuning.weaponKnockbackDuration;
                state.invulnTimer = tuning.postStunInvulnDuration;
                state.blinkAccum = 0.0f;
                state.drawVisible = true;
            }
        }
        else if (state.knockbackTimer > 0.0f)
        {
            state.knockbackTimer -= dt;
            if (state.knockbackTimer < 0.0f) state.knockbackTimer = 0.0f;
            pos.x += state.knockbackDirX * state.knockbackSpeed * dt;
            ClampPositionToScreen(pos, screenWidth, screenHeight);
            off1 = pos;
            off2 = pos;

            state.blinkAccum += dt;
            if (state.blinkAccum >= tuning.blinkInterval)
            {
                state.blinkAccum = 0.0f;
                state.drawVisible = !state.drawVisible;
            }
        }

        if (state.invulnTimer > 0.0f)
        {
            state.invulnTimer -= dt;
            if (state.invulnTimer < 0.0f) state.invulnTimer = 0.0f;
            if (state.knockbackTimer <= 0.0f)
            {
                state.blinkAccum += dt;
                if (state.blinkAccum >= tuning.blinkInterval)
                {
                    state.blinkAccum = 0.0f;
                    state.drawVisible = !state.drawVisible;
                }
            }
        }
        else if (state.hitStunTimer <= 0.0f && state.knockbackTimer <= 0.0f)
        {
            state.blinkAccum = 0.0f;
            state.drawVisible = true;
        }
    }

    void UpdateWeaponTimersAndSwap(
        Player& player,
        Combat& combat,
        bool isP2,
        FighterRuntimeState& state,
        KeyboardKey swapKey,
        float dt)
    {
        auto forceNeutral = [&]() {
            if (isP2) combat.ForceNeutralOnHitStunP2();
            else      combat.ForceNeutralOnHitStunP1();
        };

        if (player.GetWeapon1() != nullptr && state.weapon1Timer > 0.0f && player.GetActualWeapon() == Weapon1)
        {
            state.weapon1Timer -= dt;
            if (state.weapon1Timer <= 0.0f)
            {
                state.weapon1Timer = 0.0f;
                player.SetWeapon1(nullptr);
                if (player.GetWeapon2() != nullptr && state.weapon2Timer > 0.0f)
                {
                    player.SetActualWeapon(Weapon2);
                    forceNeutral();
                }
                else
                {
                    player.SetIsAttack(false);
                }
            }
        }

        if (player.GetWeapon2() != nullptr && state.weapon2Timer > 0.0f && player.GetActualWeapon() == Weapon2)
        {
            state.weapon2Timer -= dt;
            if (state.weapon2Timer <= 0.0f)
            {
                state.weapon2Timer = 0.0f;
                player.SetWeapon2(nullptr);
                if (player.GetWeapon1() != nullptr && state.weapon1Timer > 0.0f)
                {
                    player.SetActualWeapon(Weapon1);
                    forceNeutral();
                }
                else
                {
                    player.SetIsAttack(false);
                }
            }
        }

        if (state.hitStunTimer <= 0.0f && IsKeyPressed(swapKey))
        {
            if (player.GetActualWeapon() == Weapon1 && player.GetWeapon2() != nullptr && state.weapon2Timer > 0.0f)
            {
                player.SetActualWeapon(Weapon2);
                forceNeutral();
            }
            else if (player.GetActualWeapon() == Weapon2 && player.GetWeapon1() != nullptr && state.weapon1Timer > 0.0f)
            {
                player.SetActualWeapon(Weapon1);
                forceNeutral();
            }
        }
    }

    void ApplyIncomingHitToPlayer(
        Player& victim,
        Combat& victimCombat,
        bool victimIsP2,
        FighterRuntimeState& victimState,
        FighterRuntimeState& attackerState,
        float attackerX,
        float victimX,
        float dmg,
        float energyGain,
        bool hitWasPunch,
        const CombatTuning& tuning)
    {
        victim.DamageReceived(static_cast<int>(dmg));

        if (attackerState.energy < tuning.maxEnergy)
        {
            attackerState.energy += energyGain;
            if (attackerState.energy >= tuning.maxEnergy)
            {
                attackerState.energy = tuning.maxEnergy;
                attackerState.ultimateReady = true;
            }
        }

        if (victimIsP2) victimCombat.ForceNeutralOnHitStunP2();
        else            victimCombat.ForceNeutralOnHitStunP1();

        victimState.knockbackDirX = (attackerX <= victimX) ? 1.0f : -1.0f;
        victimState.lastHitWasPunch = hitWasPunch;
        victimState.knockbackSpeed = hitWasPunch ? tuning.punchKnockbackSpeed : tuning.weaponKnockbackSpeed;

        if (hitWasPunch)
        {
            victimState.hitStunTimer = 0.0f;
            victimState.knockbackTimer = tuning.punchKnockbackDuration;
            victimState.invulnTimer = tuning.postStunInvulnDuration;
            victimState.blinkAccum = 0.0f;
            victimState.drawVisible = true;
        }
        else
        {
            if (victimState.hitStunTimer <= 0.0f) victimState.hitStunTimer = tuning.playerHitStunDuration;
            victimState.invulnTimer = 0.0f;
            victimState.knockbackTimer = 0.0f;
            victimState.drawVisible = true;
        }
    }

    void DrawDepthSortedTwoFighters(
        float y1, const std::function<void()>& draw1,
        float y2, const std::function<void()>& draw2)
    {
        if (y1 <= y2)
        {
            draw1();
            draw2();
        }
        else
        {
            draw2();
            draw1();
        }
    }

    void DrawFighterNameTag(Font hudFont, Vector2 topLeftPos, float width, const char* text, Color textColor, bool visible = true)
    {
        if (!visible || text == nullptr || text[0] == '\0') return;

        const float fontSize = 16.0f;
        const float spacing = 1.5f;
        Font fontToUse = (hudFont.texture.id != 0) ? hudFont : GetFontDefault();

        Vector2 measured = MeasureTextEx(fontToUse, text, fontSize, spacing);
        float centerX = topLeftPos.x + (width * 0.5f);
        float x = centerX - (measured.x * 0.5f);
        float y = topLeftPos.y - measured.y - 10.0f;

        if (y < 6.0f)
        {
            y = topLeftPos.y + 8.0f;
        }

        Rectangle pill{x - 6.0f, y - 3.0f, measured.x + 12.0f, measured.y + 6.0f};
        DrawRectangleRec(pill, Fade(BLACK, 0.55f));
        DrawTextEx(fontToUse, text, {x, y}, fontSize, spacing, textColor);
    }

    void DrawPreFightOrBannerOverlay(int screenWidth, int screenHeight, bool isPreFightCountdown, float preFightTimer, float fightBannerTimer)
    {
        if (isPreFightCountdown || fightBannerTimer > 0.0f)
        {
            const char* callout = "FIGHT!";
            Color calloutColor = (Color){245, 220, 40, 255};
            int fontSize = 130;

            if (isPreFightCountdown)
            {
                calloutColor = RAYWHITE;
                fontSize = 150;

                if (preFightTimer > 2.0f)      callout = "3";
                else if (preFightTimer > 1.0f) callout = "2";
                else                           callout = "1";

                DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 70});
            }

            int textWidth = MeasureText(callout, fontSize);
            int posX = screenWidth / 2 - textWidth / 2;
            int posY = screenHeight / 2 - fontSize / 2;

            DrawText(callout, posX + 4, posY + 4, fontSize, (Color){0, 0, 0, 180});
            DrawText(callout, posX, posY, fontSize, calloutColor);
        }
    }

    void DrawPauseOverlay(int screenWidth, int screenHeight)
    {
        DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 125});

        Rectangle pausePanel = {
            screenWidth * 0.5f - 175.0f,
            screenHeight * 0.5f - 175.0f,
            350.0f,
            350.0f};

        DrawRectangleRec(pausePanel, (Color){12, 14, 20, 185});
        DrawRectangleLinesEx(pausePanel, 3.0f, (Color){245, 220, 40, 215});

        Vector2 iconCenter = {screenWidth * 0.5f, screenHeight * 0.5f - 12.0f};
        float radius = 76.0f;

        DrawCircleLines((int)iconCenter.x, (int)iconCenter.y, radius, (Color){240, 240, 245, 225});
        DrawCircleLines((int)iconCenter.x, (int)iconCenter.y, radius - 2.0f, (Color){240, 240, 245, 225});

        float barWidth = 20.0f;
        float barHeight = 74.0f;
        float barSpacing = 16.0f;

        Rectangle leftBar = {
            iconCenter.x - (barSpacing * 0.5f + barWidth),
            iconCenter.y - barHeight * 0.5f,
            barWidth,
            barHeight};
        Rectangle rightBar = {
            iconCenter.x + (barSpacing * 0.5f),
            iconCenter.y - barHeight * 0.5f,
            barWidth,
            barHeight};

        DrawRectangleRec(leftBar, (Color){245, 220, 40, 235});
        DrawRectangleRec(rightBar, (Color){245, 220, 40, 235});

        const char* label = "PAUSA";
        DrawText(
            label,
            static_cast<int>(screenWidth * 0.5f) - MeasureText(label, 20) / 2,
            static_cast<int>(pausePanel.y + pausePanel.height - 58.0f),
            20,
            (Color){235, 235, 240, 225});

        const char* pauseHint = "[SPACE] CONTINUAR   [Q] MENÚ";
        DrawText(
            pauseHint,
            static_cast<int>(screenWidth * 0.5f) - MeasureText(pauseHint, 15) / 2,
            static_cast<int>(pausePanel.y + pausePanel.height - 30.0f),
            15,
            (Color){195, 200, 212, 225});
    }

    void DrawMatchEndOverlay(int screenWidth, int screenHeight, bool esDosJugadores, int matchOutcome)
    {
        DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 150});

        Rectangle endPanel = {
            screenWidth * 0.5f - 340.0f,
            screenHeight * 0.5f - 165.0f,
            680.0f,
            330.0f};

        const char* titleText = "FIN DE PARTIDA";
        const char* subtitleText = "";
        Color accentColor = (Color){245, 220, 40, 255};

        if (esDosJugadores)
        {
            if (matchOutcome == 1)
            {
                titleText = "PLAYER 1 WINS";
                subtitleText = "¡Player 1 se lleva la victoria!";
                accentColor = (Color){80, 190, 255, 255};
            }
            else
            {
                titleText = "PLAYER 2 WINS";
                subtitleText = "¡Player 2 se lleva la victoria!";
                accentColor = (Color){110, 225, 135, 255};
            }
        }
        else
        {
            if (matchOutcome == 1)
            {
                titleText = "VICTORIA";
                subtitleText = "¡Has ganado la partida! ¡Felicidades!";
                accentColor = (Color){80, 220, 110, 255};
            }
            else
            {
                titleText = "GAME OVER";
                subtitleText = "Has perdido. Vuelve a intentarlo.";
                accentColor = (Color){230, 65, 65, 255};
            }
        }

        DrawRectangleRec(endPanel, (Color){14, 16, 24, 225});
        DrawRectangleLinesEx(endPanel, 3.0f, accentColor);

        int titleFontSize = 48;
        int subtitleFontSize = 24;
        int hintFontSize = 20;

        int titleX = static_cast<int>(endPanel.x + endPanel.width * 0.5f) - MeasureText(titleText, titleFontSize) / 2;
        int titleY = static_cast<int>(endPanel.y + 45.0f);

        int subX = static_cast<int>(endPanel.x + endPanel.width * 0.5f) - MeasureText(subtitleText, subtitleFontSize) / 2;
        int subY = static_cast<int>(endPanel.y + 125.0f);

        const char* hintText = "[R] JUGAR DE NUEVO      [B] VOLVER AL MENÚ";
        int hintX = static_cast<int>(endPanel.x + endPanel.width * 0.5f) - MeasureText(hintText, hintFontSize) / 2;
        int hintY = static_cast<int>(endPanel.y + endPanel.height - 62.0f);

        DrawText(titleText, titleX, titleY, titleFontSize, accentColor);
        DrawText(subtitleText, subX, subY, subtitleFontSize, (Color){235, 238, 245, 255});
        DrawText(hintText, hintX, hintY, hintFontSize, (Color){185, 192, 205, 235});
    }
} // namespace

int main()
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const int screenWidth = 1600;
    const int screenHeight = 900;
    const CombatTuning tuning{};

    InitWindow(screenWidth, screenHeight, "Arena Fighter 2D");
    SetTargetFPS(60);

    AssetManager assetManager(101);
    LoadAssetsToTable(assetManager);

    Texture2D swordPickupIcon = LoadTexture("assets/sprites/character/Weapons/NSR/NeonSwordRed.png");
    SetTextureFilter(swordPickupIcon, TEXTURE_FILTER_POINT);

    Texture2D spearPickupIcon = LoadTexture("assets/sprites/character/Weapons/PlasmaPiercer/PlasmaPiercer.png");
    SetTextureFilter(spearPickupIcon, TEXTURE_FILTER_POINT);

    Font hudFont = GetFontDefault();

    const Vector2 p1StartPos = {screenWidth * 0.22f, (screenHeight * 0.5f) - 100.0f};
    const Vector2 rivalStartPos = {screenWidth * 0.68f, (screenHeight * 0.5f) - 100.0f};

    PlayerPosition = p1StartPos;
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    Player2Position = rivalStartPos;
    Player2OffSet1 = Player2Position;
    Player2OffSet2 = Player2Position;

    MoveSetData moveSetData;
    MoveSetBase p1MoveBase = moveSetData.CharacterMoveSetDefault(assetManager, &PlayerPosition);
    MoveSetWeapons p1NsrMoves = moveSetData.NeonSwordRedMoves(assetManager, &PlayerPosition, &PlayerOffSet1, &PlayerOffSet2);
    MoveSetWeapons p1PpMoves = moveSetData.PlasmaPiercerMoves(assetManager, &PlayerPosition, &PlayerOffSet1, &PlayerOffSet2);

    MoveSetBase p2MoveBase = moveSetData.CharacterMoveSetDefault(assetManager, &Player2Position);
    MoveSetWeapons p2NsrMoves = moveSetData.NeonSwordRedMoves(assetManager, &Player2Position, &Player2OffSet1, &Player2OffSet2);
    MoveSetWeapons p2PpMoves = moveSetData.PlasmaPiercerMoves(assetManager, &Player2Position, &Player2OffSet1, &Player2OffSet2);

    Weapon p1NeonSwordRed("NeonSwordRed", p1NsrMoves, 0, true);
    Weapon p1PlasmaPiercer("PlasmaPiercer", p1PpMoves, 0, true);

    Weapon p2NeonSwordRed("NeonSwordRed", p2NsrMoves, 0, true);
    Weapon p2PlasmaPiercer("PlasmaPiercer", p2PpMoves, 0, true);

    Player player1(tuning.playerMaxHealth, 0, tuning.playerMaxHealth, 0, nullptr, nullptr, false, p1MoveBase);
    player1.SetActualWeapon(Weapon1);

    Player player2(tuning.playerMaxHealth, 0, tuning.playerMaxHealth, 0, nullptr, nullptr, false, p2MoveBase);
    player2.SetActualWeapon(Weapon1);

    Combat p1Combat(&player1, 0, 0, false, 0.0f, false, 0);
    Combat p2Combat(&player2, 0, 0, true, 0.0f, false, 0);

    EnemyAI enemyAI(rivalStartPos.x, rivalStartPos.y, assetManager, Difficulty::MEDIUM);
    WeaponPickup weaponPickup(PickupType::SWORD, swordPickupIcon, 44.0f, 0.5f);

    auto rollRandomPickup = [&]() {
        bool spawnSpear = (std::rand() % 2) == 1;
        if (spawnSpear) weaponPickup.SetPickupAppearance(PickupType::SPEAR, spearPickupIcon);
        else            weaponPickup.SetPickupAppearance(PickupType::SWORD, swordPickupIcon);
    };

    int p1BotHitCount = 0;
    float p1BotHitFlashTimer = 0.0f;
    bool showHitboxes = true;

    GameScreen currentScreen = SCREEN_MAIN_MENU;
    int selectedDifficulty = 1;
    bool esDosJugadores = false;
    float loadingTimer = 0.0f;
    bool isPaused = false;
    bool isPreFightCountdown = false;
    float preFightTimer = 0.0f;
    float fightBannerTimer = 0.0f;
    bool matchEnded = false;
    int matchOutcome = 0;

    int currentRound = 1;
    float roundTimer = tuning.roundDuration;

    FighterRuntimeState p1State{};
    FighterRuntimeState p2State{};

    auto stepFighterMove = [&](Player& fighter, Combat& combat) {
        Weapon* activeWeap = GetActiveWeaponPtr(fighter);
        bool isSpear = (activeWeap != nullptr && activeWeap->GetWeaponName() == "PlasmaPiercer");
        bool isP2 = (&combat == &p2Combat);

        if (isP2)
        {
            if (isSpear) combat.UpdateMovePPlayer2();
            else         combat.UpdateMoveNSRPlayer2();
        }
        else
        {
            if (isSpear) combat.UpdateMovePPlayer1();
            else         combat.UpdateMoveNSRPlayer1();
        }
    };

    auto resetMatchState = [&]() {
        currentRound = 1;
        roundTimer = tuning.roundDuration;
        isPaused = false;
        isPreFightCountdown = true;
        preFightTimer = 3.0f;
        fightBannerTimer = 0.0f;
        matchEnded = false;
        matchOutcome = 0;

        p1BotHitCount = 0;
        p1BotHitFlashTimer = 0.0f;

        ResetFighterState(player1, p1Combat, false, p1State, PlayerPosition, PlayerOffSet1, PlayerOffSet2, p1StartPos, tuning);
        ResetFighterState(player2, p2Combat, true, p2State, Player2Position, Player2OffSet1, Player2OffSet2, rivalStartPos, tuning);

        if (!esDosJugadores)
        {
            enemyAI.ResetMatch(rivalStartPos.x, rivalStartPos.y, MapDifficulty(selectedDifficulty));
        }

        rollRandomPickup();
        weaponPickup.Spawn(screenWidth, screenHeight, {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f});
        stepFighterMove(player1, p1Combat);
        stepFighterMove(player2, p2Combat);
    };

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        if (IsKeyPressed(KEY_F1))
        {
            showHitboxes = !showHitboxes;
        }

        if (currentScreen != SCREEN_GAME_PLAYING)
        {
            ActualizarMenu(&currentScreen, &selectedDifficulty, &esDosJugadores);

            if (currentScreen == SCREEN_LOADING)
            {
                if (loadingTimer <= 0.0f)
                {
                    loadingTimer = 0.45f;
                }
                else
                {
                    loadingTimer -= dt;
                    if (loadingTimer <= 0.0f)
                    {
                        loadingTimer = 0.0f;
                        resetMatchState();
                        currentScreen = SCREEN_GAME_PLAYING;
                    }
                }

                BeginDrawing();
                ClearBackground((Color){15, 15, 18, 255});
                const char* msg = esDosJugadores ? "CARGANDO MODO 2 JUGADORES..." : "CARGANDO MODO 1 JUGADOR (VS BOT)...";
                DrawText(msg, screenWidth / 2 - MeasureText(msg, 34) / 2, screenHeight / 2 - 17, 34, (Color){245, 220, 40, 255});
                EndDrawing();
                continue;
            }

            DibujarMenu(currentScreen, selectedDifficulty, esDosJugadores);
            continue;
        }

        if (!isPreFightCountdown && !matchEnded && IsKeyPressed(KEY_SPACE))
        {
            isPaused = !isPaused;
        }

        if (isPaused && !matchEnded && IsKeyPressed(KEY_Q))
        {
            isPaused = false;
            matchEnded = false;
            matchOutcome = 0;
            isPreFightCountdown = false;
            fightBannerTimer = 0.0f;
            currentScreen = SCREEN_MAIN_MENU;
            continue;
        }

        if (matchEnded)
        {
            if (IsKeyPressed(KEY_R))
            {
                resetMatchState();
            }
            else if (IsKeyPressed(KEY_B))
            {
                isPaused = false;
                matchEnded = false;
                matchOutcome = 0;
                currentScreen = SCREEN_MAIN_MENU;
                continue;
            }
        }

        if (!isPaused && !matchEnded)
        {
            if (isPreFightCountdown)
            {
                preFightTimer -= dt;
                if (preFightTimer <= 0.0f)
                {
                    preFightTimer = 0.0f;
                    isPreFightCountdown = false;
                    fightBannerTimer = 0.6f;
                }
            }
            else if (fightBannerTimer > 0.0f)
            {
                fightBannerTimer -= dt;
                if (fightBannerTimer < 0.0f) fightBannerTimer = 0.0f;
            }
        }

        bool canSimulateCombat = (!isPaused && !isPreFightCountdown && !matchEnded);

        if (canSimulateCombat)
        {
            float rivalCurrentHealth = esDosJugadores ? static_cast<float>(player2.GetHealth()) : enemyAI.GetHealth();
            if (player1.GetHealth() > 0 && rivalCurrentHealth > 0.0f)
            {
                roundTimer -= dt;
                if (roundTimer <= 0.0f)
                {
                    if (currentRound < tuning.maxRounds)
                    {
                        currentRound++;
                        roundTimer = tuning.roundDuration;
                    }
                    else
                    {
                        roundTimer = 0.0f;
                    }
                }
            }

            UpdateStunKnockbackAndBlink(dt, screenWidth, screenHeight, p1State, PlayerPosition, PlayerOffSet1, PlayerOffSet2, tuning);
            UpdateWeaponTimersAndSwap(player1, p1Combat, false, p1State, KEY_P, dt);

            if (esDosJugadores)
            {
                UpdateStunKnockbackAndBlink(dt, screenWidth, screenHeight, p2State, Player2Position, Player2OffSet1, Player2OffSet2, tuning);
                UpdateWeaponTimersAndSwap(player2, p2Combat, true, p2State, KEY_J, dt);
            }

            bool wasPickupActive = weaponPickup.IsActive();
            Vector2 p1Center = {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f};
            weaponPickup.Update(dt, screenWidth, screenHeight, p1Center);
            if (!wasPickupActive && weaponPickup.IsActive())
            {
                rollRandomPickup();
            }
            ClampPositionToScreen(PlayerPosition, screenWidth, screenHeight);

            if (!player1.GetIsAttack() && p1State.hitStunTimer <= 0.0f && p1State.knockbackTimer <= 0.0f)
            {
                PlayerOffSet1 = PlayerPosition;
                PlayerOffSet2 = PlayerPosition;
                float rivalX = esDosJugadores ? Player2Position.x : enemyAI.GetPosition().x;
                p1Combat.SetFlipX(rivalX < PlayerPosition.x);
            }

            if (esDosJugadores)
            {
                ClampPositionToScreen(Player2Position, screenWidth, screenHeight);
                if (!player2.GetIsAttack() && p2State.hitStunTimer <= 0.0f && p2State.knockbackTimer <= 0.0f)
                {
                    Player2OffSet1 = Player2Position;
                    Player2OffSet2 = Player2Position;
                }
            }
        }

        BeginDrawing();
        ClearBackground(GetRoundStageColor(currentRound));

        p1Combat.UpdatePlayerHurtbox();
        if (esDosJugadores) p2Combat.UpdatePlayerHurtbox();

        weaponPickup.Draw();

        bool isP1Stunned = (p1State.hitStunTimer > 0.0f || p1State.knockbackTimer > 0.0f);
        bool isP2Stunned = (p2State.hitStunTimer > 0.0f || p2State.knockbackTimer > 0.0f);

        if (canSimulateCombat)
        {
            if (p1State.hitStunTimer <= 0.0f && weaponPickup.TryCollect(p1Combat.GetPlayerHurtbox().GetRect()))
            {
                EquipPickupToPlayer(player1, &p1NeonSwordRed, &p1PlasmaPiercer, weaponPickup.GetType(), tuning.equipDuration, p1State.weapon1Timer, p1State.weapon2Timer);
            }
            else if (esDosJugadores && p2State.hitStunTimer <= 0.0f && weaponPickup.TryCollect(p2Combat.GetPlayerHurtbox().GetRect()))
            {
                EquipPickupToPlayer(player2, &p2NeonSwordRed, &p2PlasmaPiercer, weaponPickup.GetType(), tuning.equipDuration, p2State.weapon1Timer, p2State.weapon2Timer);
            }
            else if (!esDosJugadores && !enemyAI.HasFullInventory() &&
                     weaponPickup.TryCollect({enemyAI.GetPosition().x, enemyAI.GetPosition().y, 115.0f, 200.0f}))
            {
                enemyAI.EquipWeapon(weaponPickup.GetType(), tuning.equipDuration);
            }

            if (isP1Stunned) p1Combat.RenderStunnedPoseP1();
            else           stepFighterMove(player1, p1Combat);

            Vector2 p1Center = {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f};

            if (esDosJugadores)
            {
                if (isP2Stunned) p2Combat.RenderStunnedPoseP2();
                else           stepFighterMove(player2, p2Combat);

                DrawDepthSortedTwoFighters(
                    PlayerPosition.y + 200.0f, [&]() { if (p1State.drawVisible) p1Combat.DrawPlayer(isP1Stunned); },
                    Player2Position.y + 200.0f, [&]() { if (p2State.drawVisible) p2Combat.DrawPlayer(isP2Stunned); });

                p1Combat.UpdatePlayerHurtbox();
                p2Combat.UpdatePlayerHurtbox();

                // P1 -> P2
                if (p1State.hitStunTimer <= 0.0f && p2State.invulnTimer <= 0.0f)
                {
                    bool hitConnected = false;
                    bool hitWasPunch = false;
                    float totalDmg = 0.0f;
                    float gainedEnergy = 0.0f;

                    p1Combat.UpdatePlayerHitboxes(dt, p2Combat.GetPlayerHurtbox().GetRect(), [&](float dmg) {
                        if (dmg <= 1.0f) hitWasPunch = true;
                        totalDmg += dmg;
                        gainedEnergy += dmg * 0.5f;
                        hitConnected = true;
                    });

                    if (hitConnected)
                    {
                        ApplyIncomingHitToPlayer(
                            player2, p2Combat, true, p2State, p1State,
                            PlayerPosition.x, Player2Position.x, totalDmg, gainedEnergy, hitWasPunch, tuning);
                    }
                }

                // P2 -> P1
                if (p2State.hitStunTimer <= 0.0f && p1State.invulnTimer <= 0.0f)
                {
                    bool hitConnected = false;
                    bool hitWasPunch = false;
                    float totalDmg = 0.0f;
                    float gainedEnergy = 0.0f;

                    p2Combat.UpdatePlayerHitboxes(dt, p1Combat.GetPlayerHurtbox().GetRect(), [&](float dmg) {
                        if (dmg <= 1.0f) hitWasPunch = true;
                        totalDmg += dmg;
                        gainedEnergy += dmg * 0.5f;
                        hitConnected = true;
                    });

                    if (hitConnected)
                    {
                        ApplyIncomingHitToPlayer(
                            player1, p1Combat, false, p1State, p2State,
                            Player2Position.x, PlayerPosition.x, totalDmg, gainedEnergy, hitWasPunch, tuning);
                    }
                }
            }
            else
            {
                Vector2 rivalCenter = {enemyAI.GetPosition().x + 57.5f, enemyAI.GetPosition().y + 100.0f};
                enemyAI.Update(p1Center, player1.GetIsAttack(), screenWidth, screenHeight, weaponPickup.IsActive(), weaponPickup.GetPosition());
                enemyAI.UpdateAttackHitbox(p1Center);

                DrawDepthSortedTwoFighters(
                    PlayerPosition.y + 200.0f, [&]() { if (p1State.drawVisible) p1Combat.DrawPlayer(isP1Stunned); },
                    enemyAI.GetPosition().y + 200.0f, [&]() { enemyAI.DrawEnemy(); });

                p1Combat.UpdatePlayerHurtbox();
                Rectangle botHurtbox = {enemyAI.GetPosition().x, enemyAI.GetPosition().y, 115.0f, 200.0f};

                // P1 -> Bot
                if (p1State.hitStunTimer <= 0.0f && !enemyAI.IsInvulnerable())
                {
                    bool hitConnected = false;
                    bool hitWasPunch = false;
                    float gainedEnergy = 0.0f;

                    p1Combat.UpdatePlayerHitboxes(dt, botHurtbox, [&](float dmg) {
                        float energyGain = dmg * 0.5f;
                        if (dmg <= 1.0f) hitWasPunch = true;
                        enemyAI.ApplyHitFrom(p1Center.x, dmg, hitWasPunch, tuning.playerHitStunDuration);
                        gainedEnergy += energyGain;
                        hitConnected = true;
                    });

                    if (hitConnected)
                    {
                        p1BotHitCount++;
                        p1BotHitFlashTimer = 0.35f;

                        if (p1State.energy < tuning.maxEnergy)
                        {
                            p1State.energy += gainedEnergy;
                            if (p1State.energy >= tuning.maxEnergy)
                            {
                                p1State.energy = tuning.maxEnergy;
                                p1State.ultimateReady = true;
                            }
                        }
                    }
                }

                // Bot -> P1
                if (p1State.invulnTimer <= 0.0f)
                {
                    int botDmg = 0;
                    float botEnergyGain = 0.0f;
                    if (enemyAI.TryApplyAttackHit(p1Combat.GetPlayerHurtbox().GetRect(), botDmg, botEnergyGain))
                    {
                        bool botHitWasPunch = (botDmg <= 1);
                        ApplyIncomingHitToPlayer(
                            player1, p1Combat, false, p1State, p2State,
                            rivalCenter.x, p1Center.x, static_cast<float>(botDmg), botEnergyGain, botHitWasPunch, tuning);
                    }
                }
            }

            float rivalHealthAfterStep = esDosJugadores ? static_cast<float>(player2.GetHealth()) : enemyAI.GetHealth();
            if (player1.GetHealth() <= 0 || rivalHealthAfterStep <= 0.0f)
            {
                matchEnded = true;
                fightBannerTimer = 0.0f;
                p1State.drawVisible = true;
                p2State.drawVisible = true;
                matchOutcome = (rivalHealthAfterStep <= 0.0f || player1.GetHealth() <= 0) ? 1 : 2;
                if (player1.GetHealth() <= 0 && rivalHealthAfterStep > 0.0f)
                {
                    matchOutcome = 2;
                }
            }
        }
        else
        {
            if (esDosJugadores)
            {
                DrawDepthSortedTwoFighters(
                    PlayerPosition.y + 200.0f, [&]() { if (p1State.drawVisible) p1Combat.DrawPlayer(isP1Stunned); },
                    Player2Position.y + 200.0f, [&]() { if (p2State.drawVisible) p2Combat.DrawPlayer(isP2Stunned); });
            }
            else
            {
                DrawDepthSortedTwoFighters(
                    PlayerPosition.y + 200.0f, [&]() { if (p1State.drawVisible) p1Combat.DrawPlayer(isP1Stunned); },
                    enemyAI.GetPosition().y + 200.0f, [&]() { enemyAI.DrawEnemy(); });
            }
        }

        Weapon* p1ActiveWeap = GetActiveWeaponPtr(player1);
        int p1ActiveSlot = (player1.GetActualWeapon() == Weapon2) ? 2 : 1;
        float p1ActiveTimer = (p1ActiveSlot == 2) ? p1State.weapon2Timer : p1State.weapon1Timer;
        bool p1HasWeapon = (p1ActiveWeap != nullptr && p1ActiveTimer > 0.0f);

        Texture2D p1Slot1Icon = (player1.GetWeapon1() != nullptr && p1State.weapon1Timer > 0.0f)
            ? ((player1.GetWeapon1() == &p1PlasmaPiercer) ? spearPickupIcon : swordPickupIcon)
            : Texture2D{};
        Texture2D p1Slot2Icon = (player1.GetWeapon2() != nullptr && p1State.weapon2Timer > 0.0f)
            ? ((player1.GetWeapon2() == &p1PlasmaPiercer) ? spearPickupIcon : swordPickupIcon)
            : Texture2D{};

        Weapon* p2ActiveWeap = esDosJugadores ? GetActiveWeaponPtr(player2) : enemyAI.GetCurrentWeapon();
        int p2ActiveSlot = esDosJugadores
            ? ((player2.GetActualWeapon() == Weapon2) ? 2 : 1)
            : enemyAI.GetActiveWeaponSlot();
        float p2ActiveTimer = esDosJugadores
            ? ((p2ActiveSlot == 2) ? p2State.weapon2Timer : p2State.weapon1Timer)
            : ((p2ActiveSlot == 2) ? enemyAI.GetWeapon2Timer() : enemyAI.GetWeapon1Timer());
        bool p2HasWeapon = esDosJugadores
            ? (p2ActiveWeap != nullptr && p2ActiveTimer > 0.0f)
            : (enemyAI.HasWeapon() && p2ActiveTimer > 0.0f);
        float p2HealthHud = esDosJugadores ? static_cast<float>(player2.GetHealth()) : enemyAI.GetHealth();

        auto resolveBotIcon = [&](Weapon* wPtr, float timerVal) -> Texture2D {
            if (wPtr == nullptr || timerVal <= 0.0f) return Texture2D{};
            return (wPtr->GetWeaponName() == "PlasmaPiercer") ? spearPickupIcon : swordPickupIcon;
        };

        Texture2D p2Slot1Icon = esDosJugadores
            ? ((player2.GetWeapon1() != nullptr && p2State.weapon1Timer > 0.0f)
                ? ((player2.GetWeapon1() == &p2PlasmaPiercer) ? spearPickupIcon : swordPickupIcon)
                : Texture2D{})
            : resolveBotIcon(enemyAI.GetWeapon1(), enemyAI.GetWeapon1Timer());

        Texture2D p2Slot2Icon = esDosJugadores
            ? ((player2.GetWeapon2() != nullptr && p2State.weapon2Timer > 0.0f)
                ? ((player2.GetWeapon2() == &p2PlasmaPiercer) ? spearPickupIcon : swordPickupIcon)
                : Texture2D{})
            : resolveBotIcon(enemyAI.GetWeapon2(), enemyAI.GetWeapon2Timer());

        FighterHUDState leftHud{
            "PLAYER 1",
            static_cast<float>(player1.GetHealth()),
            static_cast<float>(tuning.playerMaxHealth),
            p1State.energy,
            tuning.maxEnergy,
            p1HasWeapon,
            p1ActiveSlot,
            p1Slot1Icon,
            p1Slot2Icon,
            p1ActiveTimer};

        FighterHUDState rightHud{
            esDosJugadores ? "PLAYER 2" : "CPU",
            p2HealthHud,
            static_cast<float>(tuning.playerMaxHealth),
            p2State.energy,
            tuning.maxEnergy,
            p2HasWeapon,
            p2ActiveSlot,
            p2Slot1Icon,
            p2Slot2Icon,
            p2ActiveTimer};

        HUD::Draw(screenWidth, screenHeight, leftHud, rightHud, hudFont, currentRound, tuning.maxRounds, roundTimer);

        DrawFighterNameTag(hudFont, PlayerPosition, 115.0f, esDosJugadores ? "PLAYER 1" : "PLAYER", SKYBLUE, true);
        if (esDosJugadores)
        {
            DrawFighterNameTag(hudFont, Player2Position, 115.0f, "PLAYER 2", GOLD, true);
        }
        else
        {
            DrawFighterNameTag(hudFont, enemyAI.GetPosition(), 115.0f, "ENEMY", ORANGE, true);
        }

        if (!esDosJugadores)
        {
            if (canSimulateCombat && p1BotHitFlashTimer > 0.0f) p1BotHitFlashTimer -= dt;

            Move* currP1Move = p1Combat.GetCombatManager().GetCurrentMove();
            const char* moveName = (currP1Move != nullptr) ? currP1Move->GetAtName().c_str() : "NONE";
            const char* weapLabel = (p1ActiveWeap == &p1PlasmaPiercer) ? "LANZA" : ((p1ActiveWeap != nullptr) ? "ESPADA" : "NO");
            const char* w1Name = (player1.GetWeapon1() != nullptr) ? player1.GetWeapon1()->GetWeaponName().c_str() : "VACIO";
            const char* w2Name = (player1.GetWeapon2() != nullptr) ? player1.GetWeapon2()->GetWeaponName().c_str() : "VACIO";

            DrawText(
                TextFormat(
                    "P1->BOT | Arma:%s (%.1fs) | W1:%s (%.1fs) | W2:%s (%.1fs) | Mov:%s | Atk:%d | Hits:%d %s",
                    weapLabel,
                    p1ActiveTimer,
                    w1Name,
                    p1State.weapon1Timer,
                    w2Name,
                    p1State.weapon2Timer,
                    moveName,
                    player1.GetIsAttack() ? 1 : 0,
                    p1BotHitCount,
                    (p1BotHitFlashTimer > 0.0f) ? "[HIT!]" : ""),
                20,
                static_cast<int>(screenHeight * 0.22f),
                18,
                (p1BotHitFlashTimer > 0.0f) ? GREEN : RAYWHITE);
        }

        if (!isPaused && !matchEnded)
        {
            DrawPreFightOrBannerOverlay(screenWidth, screenHeight, isPreFightCountdown, preFightTimer, fightBannerTimer);
        }
        if (isPaused && !matchEnded)
        {
            DrawPauseOverlay(screenWidth, screenHeight);
        }
        if (matchEnded)
        {
            DrawMatchEndOverlay(screenWidth, screenHeight, esDosJugadores, matchOutcome);
        }

        EndDrawing();
    }

    if (swordPickupIcon.id != 0)
    {
        UnloadTexture(swordPickupIcon);
    }
    if (spearPickupIcon.id != 0)
    {
        UnloadTexture(spearPickupIcon);
    }

    CloseWindow();
    return 0;
}