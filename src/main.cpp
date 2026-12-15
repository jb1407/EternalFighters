#include <cstdlib>
#include <ctime>
#include <string>
#include "raylib.h"
#include "CombatSystem.hpp"
#include "enemyAI.hpp"
#include "hitbox.hpp"
#include "WeaponPickup.hpp"
#include "hud.hpp"
#include "menu.hpp"

namespace
{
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

    void ClampPositionToScreen(Vector2 &pos, int screenWidth, int screenHeight)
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

    bool IsWeaponSpecialMove(const Combat& combat)
    {
        Move* curr = combat.GetCombatManager().GetCurrentMove();
        if (curr == nullptr) return false;
        const std::string name = curr->GetAtName();
        return (name == "CrimsonOrbit" || name == "NeonBurst" || name == "PP_Special1");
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

        // 1. Si ya tiene esta misma arma en Weapon1 o Weapon2, refresca su timer sin alterar la otra ranura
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

        // 2. Si Weapon1 está libre, guarda ahí (sea espada o lanza)
        if (p.GetWeapon1() == nullptr)
        {
            p.SetWeapon1(incoming);
            w1Timer = duration;
            p.SetActualWeapon(Weapon1);
            return;
        }

        // 3. Si Weapon1 ya tiene un arma distinta y Weapon2 está libre, guarda en Weapon2
        if (p.GetWeapon2() == nullptr)
        {
            p.SetWeapon2(incoming);
            w2Timer = duration;
            p.SetActualWeapon(Weapon2);
            return;
        }
    }
} // namespace

int main()
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const int screenWidth = 1600;
    const int screenHeight = 900;

    InitWindow(screenWidth, screenHeight, "Arena Fighter 2D");
    SetTargetFPS(60);

    AssetManager assetManager(101);
    LoadAssetsToTable(assetManager);

    Texture2D swordPickupIcon = LoadTexture("assets/sprites/character/Weapons/NSR/NeonSwordRed.png");
    SetTextureFilter(swordPickupIcon, TEXTURE_FILTER_POINT);

    Texture2D spearPickupIcon = LoadTexture("assets/sprites/character/Weapons/PlasmaPiercer/PlasmaPiercer.png");
    SetTextureFilter(spearPickupIcon, TEXTURE_FILTER_POINT);

    Font hudFont = GetFontDefault();

    const float p1StartX = screenWidth * 0.22f;
    const float p1StartY = (screenHeight * 0.5f) - 100.0f;
    const float rivalStartX = screenWidth * 0.68f;
    const float rivalStartY = (screenHeight * 0.5f) - 100.0f;

    // 1. Vectores separados para Jugador 1
    PlayerPosition = {p1StartX, p1StartY};
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    // 2. Vectores separados para Jugador 2 (modo 2P local)
    Player2Position = {rivalStartX, rivalStartY};
    Player2OffSet1 = Player2Position;
    Player2OffSet2 = Player2Position;

    // MoveSets y armas para P1 y P2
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

    const int playerMaxHealth = 200;
    const float maxEnergy = 100.0f;
    const int maxRounds = 3;
    const float roundDuration = 60.0f;
    const float playerHitStunDuration = 0.80f;
    const float specialHitStunDuration = 1.00f;
    const float postStunInvulnDuration = 1.0f;
    const float punchKnockbackDuration = 0.15f;
    const float punchKnockbackSpeed = 1350.0f;
    const float weaponKnockbackDuration = 0.24f;
    const float weaponKnockbackSpeed = 2200.0f;
    const float blinkInterval = 0.07f;
    const float equipDuration = 15.0f;

    Player player1(playerMaxHealth, 0, playerMaxHealth, 0, nullptr, nullptr, false, p1MoveBase);
    player1.SetActualWeapon(Weapon1);

    Player player2(playerMaxHealth, 0, playerMaxHealth, 0, nullptr, nullptr, false, p2MoveBase);
    player2.SetActualWeapon(Weapon1);

    Combat p1Combat(&player1, 0, 0, false, 0.0f, false, 0);
    p1Combat.SetPositionPointers(&PlayerPosition, &PlayerOffSet1, &PlayerOffSet2);
    p1Combat.SetControls(CombatControls{KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_U, KEY_I, KEY_O});

    Combat p2Combat(&player2, 0, 0, true, 0.0f, false, 0);
    p2Combat.SetPositionPointers(&Player2Position, &Player2OffSet1, &Player2OffSet2);
    p2Combat.SetControls(CombatControls{KEY_W, KEY_S, KEY_A, KEY_D, KEY_F, KEY_G, KEY_H});

    // 3. Instancia separada para Enemigo / Bot (modo 1P vs Bot), sin placement-new en reinicios
    EnemyAI enemyAI(rivalStartX, rivalStartY, assetManager, Difficulty::MEDIUM);

    WeaponPickup weaponPickup(PickupType::SWORD, swordPickupIcon, 44.0f, 0.5f);

    auto rollRandomPickup = [&]() {
        bool spawnSpear = (std::rand() % 2) == 1;
        if (spawnSpear)
        {
            weaponPickup.SetPickupAppearance(PickupType::SPEAR, spearPickupIcon);
        }
        else
        {
            weaponPickup.SetPickupAppearance(PickupType::SWORD, swordPickupIcon);
        }
    };

    int p1BotHitCount = 0;
    float p1BotHitFlashTimer = 0.0f;
    bool showHitboxes = true;

    // Estado del menú, modo de juego, cuenta regresiva previa, pausa y fin de partida
    GameScreen currentScreen = SCREEN_MAIN_MENU;
    int selectedDifficulty = 1; // 0: Facil, 1: Medio, 2: Dificil
    bool esDosJugadores = false;
    float loadingTimer = 0.0f;
    bool isPaused = false;
    bool isPreFightCountdown = false;
    float preFightTimer = 0.0f;
    float fightBannerTimer = 0.0f;
    bool matchEnded = false;
    int matchOutcome = 0; // 0: en curso, 1: gana P1, 2: gana P2 / Bot
    bool isRoundTransition = false;
    float roundTransitionTimer = 0.0f;
    const float roundTransitionDuration = 4.0f; // entre 3 y 5 segundos

    int currentRound = 1;
    float roundTimer = roundDuration;

    float p1Energy = 0.0f;
    float p1HitStunTimer = 0.0f;
    float p1KnockbackTimer = 0.0f;
    float p1KnockbackDirX = 0.0f;
    float p1KnockbackSpeed = weaponKnockbackSpeed;
    bool p1LastHitWasPunch = false;
    float p1InvulnTimer = 0.0f;
    float p1BlinkAccum = 0.0f;
    bool drawP1Visible = true;
    bool p1UltimateReady = false;
    float p1Weapon1Timer = 0.0f;
    float p1Weapon2Timer = 0.0f;

    float p2Energy = 0.0f;
    float p2HitStunTimer = 0.0f;
    float p2KnockbackTimer = 0.0f;
    float p2KnockbackDirX = 0.0f;
    float p2KnockbackSpeed = weaponKnockbackSpeed;
    bool p2LastHitWasPunch = false;
    float p2InvulnTimer = 0.0f;
    float p2BlinkAccum = 0.0f;
    bool drawP2Visible = true;
    bool p2UltimateReady = false;
    float p2Weapon1Timer = 0.0f;
    float p2Weapon2Timer = 0.0f;

    auto resetMatchState = [&]() {
        currentRound = 1;
        roundTimer = roundDuration;
        isPaused = false;
        isPreFightCountdown = true;
        preFightTimer = 3.0f;      // 3 (1s) -> 2 (1s) -> 1 (1s) bloqueado
        fightBannerTimer = 0.0f;   // 0.6s mostrando FIGHT! ya con la pelea activa
        matchEnded = false;
        matchOutcome = 0;

        p1BotHitCount = 0;
        p1BotHitFlashTimer = 0.0f;

        PlayerPosition = {p1StartX, p1StartY};
        PlayerOffSet1 = PlayerPosition;
        PlayerOffSet2 = PlayerPosition;

        Player2Position = {rivalStartX, rivalStartY};
        Player2OffSet1 = Player2Position;
        Player2OffSet2 = Player2Position;

        p1Energy = 0.0f;
        p1HitStunTimer = 0.0f;
        p1KnockbackTimer = 0.0f;
        p1KnockbackDirX = 0.0f;
        p1KnockbackSpeed = weaponKnockbackSpeed;
        p1LastHitWasPunch = false;
        p1InvulnTimer = 0.0f;
        p1BlinkAccum = 0.0f;
        drawP1Visible = true;
        p1UltimateReady = false;
        p1Weapon1Timer = 0.0f;
        p1Weapon2Timer = 0.0f;
        player1.SetHealth(playerMaxHealth);
        player1.SetShieldEnergy(playerMaxHealth);
        player1.SetWeapon1(nullptr);
        player1.SetWeapon2(nullptr);
        player1.SetActualWeapon(Weapon1);
        player1.SetIsAttack(false);
        p1Combat.ForceNeutralOnHitStun();

        p2Energy = 0.0f;
        p2HitStunTimer = 0.0f;
        p2KnockbackTimer = 0.0f;
        p2KnockbackDirX = 0.0f;
        p2KnockbackSpeed = weaponKnockbackSpeed;
        p2LastHitWasPunch = false;
        p2InvulnTimer = 0.0f;
        p2BlinkAccum = 0.0f;
        drawP2Visible = true;
        p2UltimateReady = false;
        p2Weapon1Timer = 0.0f;
        p2Weapon2Timer = 0.0f;
        player2.SetHealth(playerMaxHealth);
        player2.SetShieldEnergy(playerMaxHealth);
        player2.SetWeapon1(nullptr);
        player2.SetWeapon2(nullptr);
        player2.SetActualWeapon(Weapon1);
        player2.SetIsAttack(false);
        p2Combat.ForceNeutralOnHitStun();

        if (!esDosJugadores) {
            enemyAI.ResetMatch(rivalStartX, rivalStartY, MapDifficulty(selectedDifficulty));
        }

        rollRandomPickup();
        weaponPickup.Spawn(screenWidth, screenHeight, {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f});
        p1Combat.UpdateMoveNSRPlayer1();
        p2Combat.UpdateMoveNSRPlayer1();
    };

    auto resetRoundState = [&]() {
        roundTimer = roundDuration;
        isPaused = false;
        isRoundTransition = false;
        roundTransitionTimer = 0.0f;

        isPreFightCountdown = true;
        preFightTimer = 3.0f;
        fightBannerTimer = 0.0f;

        p1BotHitFlashTimer = 0.0f;

        // P1: reposiciona y limpia armas, conservando vida y p1Energy
        PlayerPosition = {p1StartX, p1StartY};
        PlayerOffSet1 = PlayerPosition;
        PlayerOffSet2 = PlayerPosition;

        p1HitStunTimer = 0.0f;
        p1KnockbackTimer = 0.0f;
        p1KnockbackDirX = 0.0f;
        p1KnockbackSpeed = weaponKnockbackSpeed;
        p1LastHitWasPunch = false;
        p1InvulnTimer = 0.0f;
        p1BlinkAccum = 0.0f;
        drawP1Visible = true;
        p1Weapon1Timer = 0.0f;
        p1Weapon2Timer = 0.0f;

        player1.SetWeapon1(nullptr);
        player1.SetWeapon2(nullptr);
        player1.SetActualWeapon(Weapon1);
        player1.SetIsAttack(false);
        p1Combat.ForceNeutralOnHitStun();

        // P2: reposiciona y limpia armas, conservando vida y p2Energy
        Player2Position = {rivalStartX, rivalStartY};
        Player2OffSet1 = Player2Position;
        Player2OffSet2 = Player2Position;

        p2HitStunTimer = 0.0f;
        p2KnockbackTimer = 0.0f;
        p2KnockbackDirX = 0.0f;
        p2KnockbackSpeed = weaponKnockbackSpeed;
        p2LastHitWasPunch = false;
        p2InvulnTimer = 0.0f;
        p2BlinkAccum = 0.0f;
        drawP2Visible = true;
        p2Weapon1Timer = 0.0f;
        p2Weapon2Timer = 0.0f;

        player2.SetWeapon1(nullptr);
        player2.SetWeapon2(nullptr);
        player2.SetActualWeapon(Weapon1);
        player2.SetIsAttack(false);
        p2Combat.ForceNeutralOnHitStun();

        if (!esDosJugadores) {
            enemyAI.ResetRound(rivalStartX, rivalStartY);
        }

        rollRandomPickup();
        weaponPickup.Spawn(screenWidth, screenHeight, {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f});
        p1Combat.UpdateMoveNSRPlayer1();
        p2Combat.UpdateMoveNSRPlayer1();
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

            // DibujarMenu ya gestiona BeginDrawing/EndDrawing en menu.cpp
            DibujarMenu(currentScreen, selectedDifficulty, esDosJugadores);
            continue;
        }

        // --- SCREEN_GAME_PLAYING ---
        if (!isPreFightCountdown && !isRoundTransition && !matchEnded && IsKeyPressed(KEY_SPACE))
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
            if (isRoundTransition)
            {
                roundTransitionTimer -= dt;
                if (roundTransitionTimer <= 0.0f)
                {
                    resetRoundState(); // arranca la nueva ronda con 3, 2, 1, FIGHT!
                }
            }
            else if (isPreFightCountdown)
            {
                preFightTimer -= dt;
                if (preFightTimer <= 0.0f)
                {
                    preFightTimer = 0.0f;
                    isPreFightCountdown = false;
                    fightBannerTimer = 0.6f; // Al salir FIGHT!, ya comienza la pelea
                }
            }
            else if (fightBannerTimer > 0.0f)
            {
                fightBannerTimer -= dt;
                if (fightBannerTimer < 0.0f) fightBannerTimer = 0.0f;
            }
        }

        bool canSimulateCombat = (!isPaused && !isPreFightCountdown && !isRoundTransition && !matchEnded);

        if (canSimulateCombat)
        {
            float rivalCurrentHealth = esDosJugadores ? static_cast<float>(player2.GetHealth()) : enemyAI.GetHealth();
            if (player1.GetHealth() > 0 && rivalCurrentHealth > 0.0f)
{
    roundTimer -= dt;
    if (roundTimer <= 0.0f)
    {
        roundTimer = 0.0f;
        if (currentRound < maxRounds)
        {
            currentRound++;
            isRoundTransition = true;
            roundTransitionTimer = roundTransitionDuration;
        }
        else
        {
            // Fin del último round por tiempo: gana quien tenga más vida restante
            float p1FinalHealth = static_cast<float>(player1.GetHealth());
            matchEnded = true;
            fightBannerTimer = 0.0f;
            drawP1Visible = true;
            drawP2Visible = true;

            if (p1FinalHealth >= rivalCurrentHealth)
            {
                matchOutcome = 1; // Gana P1 (o desempate a favor de P1)
            }
            else
            {
                matchOutcome = 2; // Gana P2 (en 2P) o Bot (en 1P)
            }
        }
    }
}

            // P1: stun (solo arma) -> expulsión -> invulnerabilidad + parpadeo desde el inicio del empuje
            if (p1HitStunTimer > 0.0f)
            {
                p1HitStunTimer -= dt;
                drawP1Visible = true;
                if (p1HitStunTimer <= 0.0f)
                {
                    p1HitStunTimer = 0.0f;
                    p1KnockbackTimer = p1LastHitWasPunch ? punchKnockbackDuration : weaponKnockbackDuration;
                    p1InvulnTimer = postStunInvulnDuration;
                    p1BlinkAccum = 0.0f;
                    drawP1Visible = true;
                }
            }
            else if (p1KnockbackTimer > 0.0f)
            {
                p1KnockbackTimer -= dt;
                if (p1KnockbackTimer < 0.0f) p1KnockbackTimer = 0.0f;
                PlayerPosition.x += p1KnockbackDirX * p1KnockbackSpeed * dt;
                ClampPositionToScreen(PlayerPosition, screenWidth, screenHeight);
                PlayerOffSet1 = PlayerPosition;
                PlayerOffSet2 = PlayerPosition;

                p1BlinkAccum += dt;
                if (p1BlinkAccum >= blinkInterval)
                {
                    p1BlinkAccum = 0.0f;
                    drawP1Visible = !drawP1Visible;
                }
            }

            if (p1InvulnTimer > 0.0f)
            {
                p1InvulnTimer -= dt;
                if (p1InvulnTimer < 0.0f) p1InvulnTimer = 0.0f;
                if (p1KnockbackTimer <= 0.0f)
                {
                    p1BlinkAccum += dt;
                    if (p1BlinkAccum >= blinkInterval)
                    {
                        p1BlinkAccum = 0.0f;
                        drawP1Visible = !drawP1Visible;
                    }
                }
            }
            else if (p1HitStunTimer <= 0.0f && p1KnockbackTimer <= 0.0f)
            {
                p1BlinkAccum = 0.0f;
                drawP1Visible = true;
            }

            // Timers independientes para Weapon1 y Weapon2 de P1
            if (player1.GetWeapon1() != nullptr && p1Weapon1Timer > 0.0f && player1.GetActualWeapon() == Weapon1)
            {
                p1Weapon1Timer -= dt;
                if (p1Weapon1Timer <= 0.0f)
                {
                    p1Weapon1Timer = 0.0f;
                    player1.SetWeapon1(nullptr);
                    if (player1.GetWeapon2() != nullptr && p1Weapon2Timer > 0.0f)
                    {
                        player1.SetActualWeapon(Weapon2);
                        p1Combat.ForceNeutralOnHitStun();
                    }
                    else
                    {
                        player1.SetIsAttack(false);
                    }
                }
            }

            if (player1.GetWeapon2() != nullptr && p1Weapon2Timer > 0.0f && player1.GetActualWeapon() == Weapon2)
            {
                p1Weapon2Timer -= dt;
                if (p1Weapon2Timer <= 0.0f)
                {
                    p1Weapon2Timer = 0.0f;
                    player1.SetWeapon2(nullptr);
                    if (player1.GetWeapon1() != nullptr && p1Weapon1Timer > 0.0f)
                    {
                        player1.SetActualWeapon(Weapon1);
                        p1Combat.ForceNeutralOnHitStun();
                    }
                    else
                    {
                        player1.SetIsAttack(false);
                    }
                }
            }

            // Alternar arma P1 con tecla P
            if (p1HitStunTimer <= 0.0f && IsKeyPressed(KEY_P))
            {
                if (player1.GetActualWeapon() == Weapon1 && player1.GetWeapon2() != nullptr && p1Weapon2Timer > 0.0f)
                {
                    player1.SetActualWeapon(Weapon2);
                    p1Combat.OnWeaponSwapped();
                }
                else if (player1.GetActualWeapon() == Weapon2 && player1.GetWeapon1() != nullptr && p1Weapon1Timer > 0.0f)
                {
                    player1.SetActualWeapon(Weapon1);
                    p1Combat.OnWeaponSwapped();
                }
            }

            if (esDosJugadores)
            {
                // P2: stun (solo arma) -> expulsión -> invulnerabilidad + parpadeo desde el inicio del empuje
                if (p2HitStunTimer > 0.0f)
                {
                    p2HitStunTimer -= dt;
                    drawP2Visible = true;
                    if (p2HitStunTimer <= 0.0f)
                    {
                        p2HitStunTimer = 0.0f;
                        p2KnockbackTimer = p2LastHitWasPunch ? punchKnockbackDuration : weaponKnockbackDuration;
                        p2InvulnTimer = postStunInvulnDuration;
                        p2BlinkAccum = 0.0f;
                        drawP2Visible = true;
                    }
                }
                else if (p2KnockbackTimer > 0.0f)
                {
                    p2KnockbackTimer -= dt;
                    if (p2KnockbackTimer < 0.0f) p2KnockbackTimer = 0.0f;
                    Player2Position.x += p2KnockbackDirX * p2KnockbackSpeed * dt;
                    ClampPositionToScreen(Player2Position, screenWidth, screenHeight);
                    Player2OffSet1 = Player2Position;
                    Player2OffSet2 = Player2Position;

                    p2BlinkAccum += dt;
                    if (p2BlinkAccum >= blinkInterval)
                    {
                        p2BlinkAccum = 0.0f;
                        drawP2Visible = !drawP2Visible;
                    }
                }

                if (p2InvulnTimer > 0.0f)
                {
                    p2InvulnTimer -= dt;
                    if (p2InvulnTimer < 0.0f) p2InvulnTimer = 0.0f;
                    if (p2KnockbackTimer <= 0.0f)
                    {
                        p2BlinkAccum += dt;
                        if (p2BlinkAccum >= blinkInterval)
                        {
                            p2BlinkAccum = 0.0f;
                            drawP2Visible = !drawP2Visible;
                        }
                    }
                }
                else if (p2HitStunTimer <= 0.0f && p2KnockbackTimer <= 0.0f)
                {
                    p2BlinkAccum = 0.0f;
                    drawP2Visible = true;
                }

                // Timers independientes para Weapon1 y Weapon2 de P2
                if (player2.GetWeapon1() != nullptr && p2Weapon1Timer > 0.0f && player2.GetActualWeapon() == Weapon1)
                {
                    p2Weapon1Timer -= dt;
                    if (p2Weapon1Timer <= 0.0f)
                    {
                        p2Weapon1Timer = 0.0f;
                        player2.SetWeapon1(nullptr);
                        if (player2.GetWeapon2() != nullptr && p2Weapon2Timer > 0.0f)
                        {
                            player2.SetActualWeapon(Weapon2);
                            p2Combat.ForceNeutralOnHitStun();
                        }
                        else
                        {
                            player2.SetIsAttack(false);
                        }
                    }
                }

                if (player2.GetWeapon2() != nullptr && p2Weapon2Timer > 0.0f && player2.GetActualWeapon() == Weapon2)
                {
                    p2Weapon2Timer -= dt;
                    if (p2Weapon2Timer <= 0.0f)
                    {
                        p2Weapon2Timer = 0.0f;
                        player2.SetWeapon2(nullptr);
                        if (player2.GetWeapon1() != nullptr && p2Weapon1Timer > 0.0f)
                        {
                            player2.SetActualWeapon(Weapon1);
                            p2Combat.ForceNeutralOnHitStun();
                        }
                        else
                        {
                            player2.SetIsAttack(false);
                        }
                    }
                }

                // Alternar arma P2 con tecla J
                if (p2HitStunTimer <= 0.0f && IsKeyPressed(KEY_J))
                {
                    if (player2.GetActualWeapon() == Weapon1 && player2.GetWeapon2() != nullptr && p2Weapon2Timer > 0.0f)
                    {
                        player2.SetActualWeapon(Weapon2);
                        p2Combat.OnWeaponSwapped();
                    }
                    else if (player2.GetActualWeapon() == Weapon2 && player2.GetWeapon1() != nullptr && p2Weapon1Timer > 0.0f)
                    {
                        player2.SetActualWeapon(Weapon1);
                        p2Combat.OnWeaponSwapped();
                    }
                }
            }

            bool wasPickupActive = weaponPickup.IsActive();
            Vector2 p1Center = {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f};
            weaponPickup.Update(dt, screenWidth, screenHeight, p1Center);
            if (!wasPickupActive && weaponPickup.IsActive())
            {
                rollRandomPickup();
            }
            ClampPositionToScreen(PlayerPosition, screenWidth, screenHeight);

            if (!player1.GetIsAttack() && p1HitStunTimer <= 0.0f && p1KnockbackTimer <= 0.0f)
            {
                PlayerOffSet1 = PlayerPosition;
                PlayerOffSet2 = PlayerPosition;
                float rivalX = esDosJugadores ? Player2Position.x : enemyAI.GetPosition().x;
                p1Combat.SetFlipX(rivalX < PlayerPosition.x);
            }

            if (esDosJugadores)
            {
                ClampPositionToScreen(Player2Position, screenWidth, screenHeight);
                if (!player2.GetIsAttack() && p2HitStunTimer <= 0.0f && p2KnockbackTimer <= 0.0f)
                {
                    Player2OffSet1 = Player2Position;
                    Player2OffSet2 = Player2Position;
                    p2Combat.SetFlipX(PlayerPosition.x < Player2Position.x);
                }
            }
        }

        BeginDrawing();
        ClearBackground(GetRoundStageColor(currentRound));

        p1Combat.UpdatePlayerHurtbox();
        if (esDosJugadores) p2Combat.UpdatePlayerHurtbox();

        weaponPickup.Draw();

        if (canSimulateCombat)
        {
            if (p1HitStunTimer <= 0.0f && weaponPickup.TryCollect(p1Combat.GetPlayerHurtbox().GetRect()))
            {
                EquipPickupToPlayer(player1, &p1NeonSwordRed, &p1PlasmaPiercer, weaponPickup.GetType(), equipDuration, p1Weapon1Timer, p1Weapon2Timer);
            }
            else if (esDosJugadores && p2HitStunTimer <= 0.0f && weaponPickup.TryCollect(p2Combat.GetPlayerHurtbox().GetRect()))
            {
                EquipPickupToPlayer(player2, &p2NeonSwordRed, &p2PlasmaPiercer, weaponPickup.GetType(), equipDuration, p2Weapon1Timer, p2Weapon2Timer);
            }
            else if (!esDosJugadores && !enemyAI.HasFullInventory() &&
                     weaponPickup.TryCollect({enemyAI.GetPosition().x, enemyAI.GetPosition().y, 115.0f, 200.0f}))
            {
                enemyAI.EquipWeapon(weaponPickup.GetType(), equipDuration);
            }

            bool isP1Stunned = (p1HitStunTimer > 0.0f || p1KnockbackTimer > 0.0f);
            if (isP1Stunned) p1Combat.RenderStunnedPose();
            else p1Combat.UpdateMoveNSRPlayer1();

            Vector2 p1Center = {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f};

            if (esDosJugadores)
            {
                bool isP2Stunned = (p2HitStunTimer > 0.0f || p2KnockbackTimer > 0.0f);
                if (isP2Stunned) p2Combat.RenderStunnedPose();
                else p2Combat.UpdateMoveNSRPlayer1();

                float p1DepthY = PlayerPosition.y + 200.0f;
                float p2DepthY = Player2Position.y + 200.0f;

                auto drawP1 = [&]() { if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned); };
                auto drawP2 = [&]() { if (drawP2Visible) p2Combat.DrawPlayer(isP2Stunned); };

                if (p1DepthY <= p2DepthY) { drawP1(); drawP2(); }
                else { drawP2(); drawP1(); }

                p1Combat.UpdatePlayerHurtbox();
                p2Combat.UpdatePlayerHurtbox();

                // P1 -> P2
                if (p1HitStunTimer <= 0.0f && p2InvulnTimer <= 0.0f)
                {
                    bool p1HitConnected = false;
                    bool p1HitWasPunch = false;
                    bool p1HitWasSpecial = IsWeaponSpecialMove(p1Combat);
                    float p1GainedEnergy = 0.0f;
                    p1Combat.UpdatePlayerHitboxes(dt, p2Combat.GetPlayerHurtbox().GetRect(), [&](float dmg, float energyGain) {
                        if (dmg <= 1.0f) p1HitWasPunch = true;
                        player2.DamageReceived(static_cast<int>(dmg));
                        p1GainedEnergy += energyGain;
                        p1HitConnected = true;
                    });
                    if (p1HitConnected)
                    {
                        if (p1Energy < maxEnergy) { p1Energy += p1GainedEnergy; if (p1Energy >= maxEnergy) { p1Energy = maxEnergy; p1UltimateReady = true; } }
                        p2Combat.ForceNeutralOnHitStun();
                        p2KnockbackDirX = (PlayerPosition.x <= Player2Position.x) ? 1.0f : -1.0f;
                        p2LastHitWasPunch = p1HitWasPunch;

                        if (p1Combat.IsComboFinisherActive())
                        {
                            p2HitStunTimer = 0.0f;
                            p2KnockbackSpeed = weaponKnockbackSpeed * 1.65f;
                            p2KnockbackTimer = weaponKnockbackDuration * 1.5f;
                            p2InvulnTimer = postStunInvulnDuration;
                            p2BlinkAccum = 0.0f;
                            drawP2Visible = true;
                            p1Combat.ConsumeComboFinisher();
                        }
                        else if (p1HitWasPunch)
                        {
                            p2KnockbackSpeed = punchKnockbackSpeed;
                            p2HitStunTimer = 0.0f;
                            p2KnockbackTimer = punchKnockbackDuration;
                            p2InvulnTimer = postStunInvulnDuration;
                            p2BlinkAccum = 0.0f;
                            drawP2Visible = true;
                        }
                        else
                        {
                            p2KnockbackSpeed = weaponKnockbackSpeed;
                            float appliedStun = p1HitWasSpecial ? specialHitStunDuration : playerHitStunDuration;
                            if (p2HitStunTimer < appliedStun) p2HitStunTimer = appliedStun;
                            p2InvulnTimer = 0.0f;
                            p2KnockbackTimer = 0.0f;
                            drawP2Visible = true;
                        }
                    }
                }

                // P2 -> P1
                if (p2HitStunTimer <= 0.0f && p1InvulnTimer <= 0.0f)
                {
                    bool p2HitConnected = false;
                    bool p2HitWasPunch = false;
                    bool p2HitWasSpecial = IsWeaponSpecialMove(p2Combat);
                    float p2GainedEnergy = 0.0f;
                    p2Combat.UpdatePlayerHitboxes(dt, p1Combat.GetPlayerHurtbox().GetRect(), [&](float dmg, float energyGain) {
                        if (dmg <= 1.0f) p2HitWasPunch = true;
                        player1.DamageReceived(static_cast<int>(dmg));
                        p2GainedEnergy += energyGain;
                        p2HitConnected = true;
                    });
                    if (p2HitConnected)
                    {
                        if (p2Energy < maxEnergy) { p2Energy += p2GainedEnergy; if (p2Energy >= maxEnergy) { p2Energy = maxEnergy; p2UltimateReady = true; } }
                        p1Combat.ForceNeutralOnHitStun();
                        p1KnockbackDirX = (Player2Position.x <= PlayerPosition.x) ? 1.0f : -1.0f;
                        p1LastHitWasPunch = p2HitWasPunch;

                        if (p2Combat.IsComboFinisherActive())
                        {
                            p1HitStunTimer = 0.0f;
                            p1KnockbackSpeed = weaponKnockbackSpeed * 1.65f;
                            p1KnockbackTimer = weaponKnockbackDuration * 1.5f;
                            p1InvulnTimer = postStunInvulnDuration;
                            p1BlinkAccum = 0.0f;
                            drawP1Visible = true;
                            p2Combat.ConsumeComboFinisher();
                        }
                        else if (p2HitWasPunch)
                        {
                            p1KnockbackSpeed = punchKnockbackSpeed;
                            p1HitStunTimer = 0.0f;
                            p1KnockbackTimer = punchKnockbackDuration;
                            p1InvulnTimer = postStunInvulnDuration;
                            p1BlinkAccum = 0.0f;
                            drawP1Visible = true;
                        }
                        else
                        {
                            p1KnockbackSpeed = weaponKnockbackSpeed;
                            float appliedStun = p2HitWasSpecial ? specialHitStunDuration : playerHitStunDuration;
                            if (p1HitStunTimer < appliedStun) p1HitStunTimer = appliedStun;
                            p1InvulnTimer = 0.0f;
                            p1KnockbackTimer = 0.0f;
                            drawP1Visible = true;
                        }
                    }
                }
            }
            else
            {
                Vector2 rivalCenter = {enemyAI.GetPosition().x + 57.5f, enemyAI.GetPosition().y + 100.0f};
                enemyAI.Update(p1Center, player1.GetIsAttack(), screenWidth, screenHeight, weaponPickup.IsActive(), weaponPickup.GetPosition());
                enemyAI.UpdateAttackHitbox(p1Center);

                float p1DepthY = PlayerPosition.y + 200.0f;
                float botDepthY = enemyAI.GetPosition().y + 200.0f;

                if (p1DepthY <= botDepthY)
                {
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                    enemyAI.DrawEnemy();
                }
                else
                {
                    enemyAI.DrawEnemy();
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                }

                p1Combat.UpdatePlayerHurtbox();
                Rectangle botHurtbox = {enemyAI.GetPosition().x, enemyAI.GetPosition().y, 115.0f, 200.0f};

                // P1 -> Bot
                if (p1HitStunTimer <= 0.0f && !enemyAI.IsInvulnerable())
                {
                    bool p1HitConnected = false;
                    bool p1HitWasPunch = false;
                    bool p1HitWasSpecial = IsWeaponSpecialMove(p1Combat);
                    float p1GainedEnergy = 0.0f;
                    p1Combat.UpdatePlayerHitboxes(dt, botHurtbox, [&](float dmg, float energyGain) {
                        if (dmg <= 1.0f) p1HitWasPunch = true;
                        float appliedBotStun = p1HitWasPunch ? playerHitStunDuration : (p1HitWasSpecial ? specialHitStunDuration : playerHitStunDuration);
                        enemyAI.ApplyHitFrom(p1Center.x, dmg, p1HitWasPunch, appliedBotStun);
                        p1GainedEnergy += energyGain;
                        p1HitConnected = true;
                    });
                    if (p1HitConnected)
                    {
                        p1BotHitCount++;
                        p1BotHitFlashTimer = 0.35f;

                        if (p1Combat.IsComboFinisherActive())
                        {
                            enemyAI.ApplyHitFrom(p1Center.x, 0.0f, true, 0.0f);
                            p1Combat.ConsumeComboFinisher();
                        }

                        if (p1Energy < maxEnergy) { p1Energy += p1GainedEnergy; if (p1Energy >= maxEnergy) { p1Energy = maxEnergy; p1UltimateReady = true; } }
                    }
                }

                // Bot -> P1
                if (p1InvulnTimer <= 0.0f)
                {
                    int botDmg = 0;
                    float botEnergyGain = 0.0f;
                    if (enemyAI.TryApplyAttackHit(p1Combat.GetPlayerHurtbox().GetRect(), botDmg, botEnergyGain))
                    {
                        player1.DamageReceived(botDmg);
                        if (p2Energy < maxEnergy) { p2Energy += botEnergyGain; if (p2Energy >= maxEnergy) { p2Energy = maxEnergy; p2UltimateReady = true; } }
                        p1Combat.ForceNeutralOnHitStun();
                        p1KnockbackDirX = (rivalCenter.x <= p1Center.x) ? 1.0f : -1.0f;
                        bool botHitWasPunch = (botDmg <= 1);
                        p1LastHitWasPunch = botHitWasPunch;
                        p1KnockbackSpeed = botHitWasPunch ? punchKnockbackSpeed : weaponKnockbackSpeed;

                        if (botHitWasPunch)
                        {
                            p1HitStunTimer = 0.0f;
                            p1KnockbackTimer = punchKnockbackDuration;
                            p1InvulnTimer = postStunInvulnDuration;
                            p1BlinkAccum = 0.0f;
                            drawP1Visible = true;
                        }
                        else
                        {
                            if (p1HitStunTimer < playerHitStunDuration) p1HitStunTimer = playerHitStunDuration;
                            p1InvulnTimer = 0.0f;
                            p1KnockbackTimer = 0.0f;
                            drawP1Visible = true;
                        }
                    }
                }
                (void)rivalCenter;
            }

            // Comprobar si algún combatiente quedó sin vida para cerrar la partida
            float rivalHealthAfterStep = esDosJugadores ? static_cast<float>(player2.GetHealth()) : enemyAI.GetHealth();
            if (player1.GetHealth() <= 0 || rivalHealthAfterStep <= 0.0f)
            {
                matchEnded = true;
                fightBannerTimer = 0.0f;
                drawP1Visible = true;
                drawP2Visible = true;

                if (player1.GetHealth() <= 0 && rivalHealthAfterStep <= 0.0f)
                {
                    matchOutcome = 1;
                }
                else if (rivalHealthAfterStep <= 0.0f)
                {
                    matchOutcome = 1; // Gana Player 1
                }
                else
                {
                    matchOutcome = 2; // Gana Player 2 (en 2P) o Bot (en 1P)
                }
            }
        }
        else
        {
            // En pausa, cuenta regresiva o partida finalizada: dibujar personajes sin avanzar simulación
            bool isP1Stunned = (p1HitStunTimer > 0.0f || p1KnockbackTimer > 0.0f);
            if (esDosJugadores)
            {
                bool isP2Stunned = (p2HitStunTimer > 0.0f || p2KnockbackTimer > 0.0f);
                float p1DepthY = PlayerPosition.y + 200.0f;
                float p2DepthY = Player2Position.y + 200.0f;

                auto drawP1 = [&]() { if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned); };
                auto drawP2 = [&]() { if (drawP2Visible) p2Combat.DrawPlayer(isP2Stunned); };

                if (p1DepthY <= p2DepthY) { drawP1(); drawP2(); }
                else { drawP2(); drawP1(); }
            }
            else
            {
                float p1DepthY = PlayerPosition.y + 200.0f;
                float botDepthY = enemyAI.GetPosition().y + 200.0f;

                if (p1DepthY <= botDepthY)
                {
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                    enemyAI.DrawEnemy();
                }
                else
                {
                    enemyAI.DrawEnemy();
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                }
            }
        }

        /*if (showHitboxes)
        {
            p1Combat.GetPlayerHurtbox().Draw(GREEN);
            p1Combat.GetPunchHitbox().Draw(BLUE);
            p1Combat.GetSwordHitbox().Draw(RED);

            if (esDosJugadores)
            {
                p2Combat.GetPlayerHurtbox().Draw(GREEN);
                p2Combat.GetPunchHitbox().Draw(BLUE);
                p2Combat.GetSwordHitbox().Draw(RED);
            }
        }*/

        Weapon* p1ActiveWeap = GetActiveWeaponPtr(player1);
        int p1ActiveSlot = (player1.GetActualWeapon() == Weapon2) ? 2 : 1;
        float p1ActiveTimer = (p1ActiveSlot == 2) ? p1Weapon2Timer : p1Weapon1Timer;
        bool p1HasWeapon = (p1ActiveWeap != nullptr && p1ActiveTimer > 0.0f);

        Texture2D p1Slot1Icon = (player1.GetWeapon1() != nullptr && p1Weapon1Timer > 0.0f)
            ? ((player1.GetWeapon1() == &p1PlasmaPiercer) ? spearPickupIcon : swordPickupIcon)
            : Texture2D{};
        Texture2D p1Slot2Icon = (player1.GetWeapon2() != nullptr && p1Weapon2Timer > 0.0f)
            ? ((player1.GetWeapon2() == &p1PlasmaPiercer) ? spearPickupIcon : swordPickupIcon)
            : Texture2D{};

        Weapon* p2ActiveWeap = esDosJugadores ? GetActiveWeaponPtr(player2) : enemyAI.GetCurrentWeapon();
        int p2ActiveSlot = esDosJugadores
            ? ((player2.GetActualWeapon() == Weapon2) ? 2 : 1)
            : enemyAI.GetActiveWeaponSlot();
        float p2ActiveTimer = esDosJugadores
            ? ((p2ActiveSlot == 2) ? p2Weapon2Timer : p2Weapon1Timer)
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
            ? ((player2.GetWeapon1() != nullptr && p2Weapon1Timer > 0.0f)
                ? ((player2.GetWeapon1() == &p2PlasmaPiercer) ? spearPickupIcon : swordPickupIcon)
                : Texture2D{})
            : resolveBotIcon(enemyAI.GetWeapon1(), enemyAI.GetWeapon1Timer());

        Texture2D p2Slot2Icon = esDosJugadores
            ? ((player2.GetWeapon2() != nullptr && p2Weapon2Timer > 0.0f)
                ? ((player2.GetWeapon2() == &p2PlasmaPiercer) ? spearPickupIcon : swordPickupIcon)
                : Texture2D{})
            : resolveBotIcon(enemyAI.GetWeapon2(), enemyAI.GetWeapon2Timer());

        FighterHUDState leftHud{
            "PLAYER 1",
            static_cast<float>(player1.GetHealth()),
            static_cast<float>(playerMaxHealth),
            p1Energy,
            maxEnergy,
            p1HasWeapon,
            p1ActiveSlot,
            p1Slot1Icon,
            p1Slot2Icon,
            p1ActiveTimer};

        FighterHUDState rightHud{
            esDosJugadores ? "PLAYER 2" : "CPU",
            p2HealthHud,
            static_cast<float>(playerMaxHealth),
            p2Energy,
            maxEnergy,
            p2HasWeapon,
            p2ActiveSlot,
            p2Slot1Icon,
            p2Slot2Icon,
            p2ActiveTimer};

        HUD::Draw(screenWidth, screenHeight, leftHud, rightHud, hudFont, currentRound, maxRounds, roundTimer);

        /*DrawText(esDosJugadores ? "MODO: 2P LOCAL" : TextFormat("MODO: 1P VS BOT (DIF %d)", selectedDifficulty),
                 20, static_cast<int>(screenHeight * 0.18f), 18, YELLOW);*/

        auto DrawFighterNameTag = [&](Vector2 topLeftPos, float width, const char* text, Color textColor, bool visible = true) {
            if (!visible || text == nullptr || text[0] == '\0') return;

            const float fontSize = 16.0f;
            const float spacing = 1.5f;
            Font fontToUse = (hudFont.texture.id != 0) ? hudFont : GetFontDefault();

            Vector2 measured = MeasureTextEx(fontToUse, text, fontSize, spacing);
            float centerX = topLeftPos.x + (width * 0.5f);
            float x = centerX - (measured.x * 0.5f);
            float y = topLeftPos.y - measured.y - 10.0f;

            if (y < 6.0f) {
                y = topLeftPos.y + 8.0f;
            }

            Rectangle pill{ x - 6.0f, y - 3.0f, measured.x + 12.0f, measured.y + 6.0f };
            DrawRectangleRec(pill, Fade(BLACK, 0.55f));
            DrawTextEx(fontToUse, text, { x, y }, fontSize, spacing, textColor);
        };

        DrawFighterNameTag(
            PlayerPosition,
            115.0f,
            esDosJugadores ? "PLAYER 1" : "PLAYER",
            SKYBLUE,
            true
        );

        if (esDosJugadores) {
            DrawFighterNameTag(
                Player2Position,
                115.0f,
                "PLAYER 2",
                GOLD,
                true
            );
        } else {
            DrawFighterNameTag(
                enemyAI.GetPosition(),
                115.0f,
                "ENEMY",
                ORANGE,
                true
            );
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
                    p1Weapon1Timer,
                    w2Name,
                    p2Weapon2Timer,
                    moveName,
                    player1.GetIsAttack() ? 1 : 0,
                    p1BotHitCount,
                    (p1BotHitFlashTimer > 0.0f) ? "[HIT!]" : ""
                ),
                20,
                static_cast<int>(screenHeight * 0.22f),
                18,
                (p1BotHitFlashTimer > 0.0f) ? GREEN : RAYWHITE
            );
        }

        if (!isPaused && !matchEnded && isRoundTransition)
        {
            DrawRectangle(0, 0, screenWidth, screenHeight, BLACK);

            const char* title = "TIME OVER";
            const char* subtitle = TextFormat("ROUND %d", currentRound);
            const char* timerText = TextFormat("%.1f", (roundTransitionTimer > 0.0f) ? roundTransitionTimer : 0.0f);

            int titleFontSize = 68;
            int subtitleFontSize = 30;
            int timerFontSize = 38;

            int titleX = screenWidth / 2 - MeasureText(title, titleFontSize) / 2;
            int titleY = screenHeight / 2 - 115;

            int subX = screenWidth / 2 - MeasureText(subtitle, subtitleFontSize) / 2;
            int subY = screenHeight / 2 - 25;

            int secX = screenWidth / 2 - MeasureText(timerText, timerFontSize) / 2;
            int secY = screenHeight / 2 + 30;

            DrawText(title, titleX + 3, titleY + 3, titleFontSize, (Color){0, 0, 0, 180});
            DrawText(title, titleX, titleY, titleFontSize, (Color){245, 220, 40, 255});

            DrawText(subtitle, subX, subY, subtitleFontSize, RAYWHITE);
            DrawText(timerText, secX, secY, timerFontSize, GRAY);
        }
        else if (!isPaused && !matchEnded && (isPreFightCountdown || fightBannerTimer > 0.0f))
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

        if (isPaused && !matchEnded)
        {
            // Fondo negro semitransparente para ver parte de la escena detrás
            DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 125});

            // Recuadro central semitransparente
            Rectangle pausePanel = {
                screenWidth * 0.5f - 175.0f,
                screenHeight * 0.5f - 175.0f,
                350.0f,
                350.0f
            };

            DrawRectangleRec(pausePanel, (Color){12, 14, 20, 185});
            DrawRectangleLinesEx(pausePanel, 3.0f, (Color){245, 220, 40, 215});

            // Signo de pausa: círculo + dos barras verticales en el centro
            Vector2 iconCenter = { screenWidth * 0.5f, screenHeight * 0.5f - 12.0f };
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
                barHeight
            };
            Rectangle rightBar = {
                iconCenter.x + (barSpacing * 0.5f),
                iconCenter.y - barHeight * 0.5f,
                barWidth,
                barHeight
            };

            DrawRectangleRec(leftBar, (Color){245, 220, 40, 235});
            DrawRectangleRec(rightBar, (Color){245, 220, 40, 235});

            const char* label = "PAUSA";
            DrawText(
                label,
                static_cast<int>(screenWidth * 0.5f) - MeasureText(label, 20) / 2,
                static_cast<int>(pausePanel.y + pausePanel.height - 58.0f),
                20,
                (Color){235, 235, 240, 225}
            );

            const char* pauseHint = "[SPACE] CONTINUAR   [Q] MENÚ";
            DrawText(
                pauseHint,
                static_cast<int>(screenWidth * 0.5f) - MeasureText(pauseHint, 15) / 2,
                static_cast<int>(pausePanel.y + pausePanel.height - 30.0f),
                15,
                (Color){195, 200, 212, 225}
            );
        }

        if (matchEnded)
        {
            DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 150});

            Rectangle endPanel = {
                screenWidth * 0.5f - 340.0f,
                screenHeight * 0.5f - 165.0f,
                680.0f,
                330.0f
            };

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

// ============================================================================
// NOTAS DE IMPLEMENTACION: STUN DIFERENCIADO, CAMBIO DE ARMA Y RONDAS
// ============================================================================
// 1. Duracion de hitstun por tipo de golpe:
//    - playerHitStunDuration  (0.80f): stun base para golpes de arma normales
//      (y como fallback de puñetazo/ataques no especiales).
//    - specialHitStunDuration (1.00f): stun aplicado cuando conecta un ataque
//      especial de arma (CrimsonOrbit, NeonBurst o PP_Special1), dando 1.0s
//      de inmovilidad al objetivo al impactar un especial.
//    - IsWeaponSpecialMove(combat): helper que revisa el movimiento actual en
//      CombatManager para identificar si es un especial de arma.
//
// 2. Cambio de arma manual durante el combate:
//    - Al alternar arma con KEY_P (P1) o KEY_J (P2), se llama a
//      OnWeaponSwapped() en lugar de ForceNeutralOnHitStun(), manteniendo el
//      progreso de la cadena de combo si el jugador cambia de arma a mitad de
//      la secuencia para buscar la extension de 2 armas.
//    - Cuando expira el temporizador de un arma (p1Weapon1Timer, p1Weapon2Timer,
//      p2Weapon1Timer, p2Weapon2Timer) o el combatiente recibe hitstun, se
//      sigue usando ForceNeutralOnHitStun() para limpiar el estado.
//
// 3. Transiciones de ronda:
//    - isRoundTransition y roundTransitionTimer mantienen la pantalla de
//      "TIME OVER" entre rondas y bloquean la simulacion de combate y la
//      pausa (KEY_SPACE) hasta que termina la transicion y llama a
//      resetRoundState() (conservando vida y energia, y reseteando posiciones
//      y armas).
// ============================================================================