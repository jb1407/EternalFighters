#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <string>
#include "raylib.h"
#include "AudioManager.hpp"
#include "CameraStage.hpp"
#include "CombatSystem.hpp"
#include "enemyAI.hpp"
#include "hitbox.hpp"
#include "WeaponPickup.hpp"
#include "ParticleSystem.hpp"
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

    void ClampPositionToStage(Vector2 &pos, float stageWidth, float stageHeight)
    {
        if (pos.x < 0.0f) pos.x = 0.0f;
        if (pos.y < 0.0f) pos.y = 0.0f;
        if (pos.x > stageWidth - 115.0f) pos.x = stageWidth - 115.0f;
        if (pos.y > stageHeight - 200.0f) pos.y = stageHeight - 200.0f;
    }

    Difficulty MapDifficulty(int diffIndex)
    {
        if (diffIndex == 0) return Difficulty::EASY;
        if (diffIndex == 2) return Difficulty::HARD;
        return Difficulty::MEDIUM;
    }

    GameplayMusicMode ResolveMusicModeForTrack(int trackIndex)
    {
        const int trackCount = static_cast<int>(MusicTrackId::COUNT);
        int safeIndex = ((trackIndex % trackCount) + trackCount) % trackCount;
        if (static_cast<MusicTrackId>(safeIndex) == MusicTrackId::SHADOWLORD)
        {
            return GameplayMusicMode::CONTINUOUS;
        }
        return GameplayMusicMode::SEGMENTED;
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
        return (name == "CrimsonOrbit" || name == "NeonBurst" || name == "PP_Special1" || name == "PP_Special2");
    }

    struct UltimateCinematicState
    {
        bool active = false;
        bool damageApplied = false;
        int currentFrame = 0;
        int ticksCounter = 0;
        bool flipX = false;
    };

    struct StageAnimState
    {
        int currentFrame = 0;
        int ticksCounter = 0;
        bool unlockedThisRound = false;
    };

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
} // namespace

int main()
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const int screenWidth = 1600;
    const int screenHeight = 900;

    InitWindow(screenWidth, screenHeight, "Arena Fighter 2D");
    SetTargetFPS(60);

    AudioManager audioManager;
    audioManager.Init();

    StageCameraRig stageCamera;
    StageConfig stageCfg{
        2600.0f, // width
        1350.0f, // height
        1120.0f, // floorY
        0.58f,   // minZoom
        1.15f,   // maxZoom
        220.0f,  // minDistance
        1350.0f, // maxDistance
        6.0f,    // zoomSmooth
        7.5f,    // targetSmooth
        -45.0f   // verticalBias
    };
    stageCamera.Init(screenWidth, screenHeight, stageCfg);

    ParticleSystem particles;
    float ultFreezeParticleTimer = 0.0f;

    const Rectangle pickupSpawnBounds{
        stageCfg.width * 0.24f,
        stageCfg.height * 0.26f,
        stageCfg.width * 0.52f,
        stageCfg.height * 0.48f
    };

    const int stageW = static_cast<int>(stageCfg.width);
    const int stageH = static_cast<int>(stageCfg.height);

    AssetManager assetManager(101);
    LoadAssetsToTable(assetManager);
    Animation* nsrCinematicAnim = assetManager.Search("NSR_Ultimate(Cinematic)");
    Animation* stageAnim = assetManager.Search("Escenario1");
    StageAnimState stageState{};

    Texture2D swordPickupIcon = LoadTexture("assets/sprites/character/Weapons/NSR/NeonSwordRed.png");
    SetTextureFilter(swordPickupIcon, TEXTURE_FILTER_POINT);

    Texture2D spearPickupIcon = LoadTexture("assets/sprites/character/Weapons/PlasmaPiercer/PlasmaPiercer.png");
    SetTextureFilter(spearPickupIcon, TEXTURE_FILTER_POINT);

    Font hudFont = GetFontDefault();

    const float p1StartX = stageCfg.width * 0.32f;
    const float p1StartY = (stageCfg.height * 0.5f) - 100.0f;
    const float rivalStartX = stageCfg.width * 0.62f;
    const float rivalStartY = (stageCfg.height * 0.5f) - 100.0f;

    PlayerPosition = {p1StartX, p1StartY};
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    Player2Position = {rivalStartX, rivalStartY};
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

    const int playerMaxHealth = 200;
    const float maxEnergy = 100.0f;
    const float energyGainMultiplier = 1.20f;
    const float maxWeaponSwapCharges = 2.0f;
    const float maxShieldBar = 100.0f;
    const float shieldThirdCost = maxShieldBar / 3.0f;
    const float shieldBreakStunDuration = 3.0f;
    const float shieldCapPenaltyDuration = 15.0f;

    const int maxRounds = 3;
    const int winsToWinMatch = 2;
    const float roundDuration = 90.0f;
    const float playerHitStunDuration = 0.80f;
    const float specialHitStunDuration = 1.00f;
    const float postStunInvulnDuration = 1.0f;
    const float punchKnockbackDuration = 0.15f;
    const float punchKnockbackSpeed = 1350.0f;
    const float weaponKnockbackDuration = 0.24f;
    const float weaponKnockbackSpeed = 2200.0f;
    const float ultimateKnockbackDuration = 0.35f;
    const float ultimateKnockbackSpeed = weaponKnockbackSpeed * 2.2f;
    const float blinkInterval = 0.07f;
    const float equipDuration = 22.0f;

    Player player1(playerMaxHealth, 0, playerMaxHealth, 0, nullptr, nullptr, false, p1MoveBase);
    player1.SetActualWeapon(Weapon1);

    Player player2(playerMaxHealth, 0, playerMaxHealth, 0, nullptr, nullptr, false, p2MoveBase);
    player2.SetActualWeapon(Weapon1);

    Combat p1Combat(&player1, 0, 0, false, 0.0f, false, 0);
    p1Combat.SetPositionPointers(&PlayerPosition, &PlayerOffSet1, &PlayerOffSet2);
    p1Combat.SetControls(CombatControls{KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_U, KEY_I, KEY_O});
    p1Combat.SetAudioManager(&audioManager);

    Combat p2Combat(&player2, 0, 0, true, 0.0f, false, 0);
    p2Combat.SetPositionPointers(&Player2Position, &Player2OffSet1, &Player2OffSet2);
    p2Combat.SetControls(CombatControls{KEY_W, KEY_S, KEY_A, KEY_D, KEY_F, KEY_G, KEY_H});
    p2Combat.SetAudioManager(&audioManager);

    EnemyAI enemyAI(rivalStartX, rivalStartY, assetManager, Difficulty::MEDIUM);
    enemyAI.SetAudioManager(&audioManager);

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

    auto spawnWeaponAttackParticles = [&](Player& attacker, Weapon* spearRef, Vector2 hitCenter, bool flipX) {
        Weapon* active = GetActiveWeaponPtr(attacker);
        if (active == nullptr) return;
        if (active == spearRef || active->GetWeaponName() == "PlasmaPiercer")
        {
            particles.SpawnSpearBurst(hitCenter, flipX, 14);
        }
        else
        {
            particles.SpawnSwordBurst(hitCenter, flipX, 14);
        }
    };

    int p1BotHitCount = 0;
    float p1BotHitFlashTimer = 0.0f;
    bool showHitboxes = true;

    GameScreen currentScreen = SCREEN_MAIN_MENU;
    int selectedDifficulty = 1;
    bool esDosJugadores = false;
    int selectedTrack = 0;
    float loadingTimer = 0.0f;
    bool isPaused = false;
    bool isPreFightCountdown = false;
    float preFightTimer = 0.0f;
    float fightBannerTimer = 0.0f;
    bool matchEnded = false;
    int matchOutcome = 0;
    bool isRoundTransition = false;
    float roundTransitionTimer = 0.0f;
    const float roundTransitionDuration = 4.0f;
    bool transitionWasTimeOver = false;

    int currentRound = 1;
    int p1RoundWins = 0;
    int p2RoundWins = 0;
    float roundTimer = roundDuration;

    float p1Energy = 0.0f;
    float p1SwapCharges = maxWeaponSwapCharges;
    float p1ShieldEnergy = maxShieldBar;
    float p1ShieldCap = maxShieldBar;
    float p1ShieldCapTimer = 0.0f;
    float p1ShieldRegenDelay = 0.0f;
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
    UltimateCinematicState p1Cinematic{};

    float p2Energy = 0.0f;
    float p2SwapCharges = maxWeaponSwapCharges;
    float p2ShieldEnergy = maxShieldBar;
    float p2ShieldCap = maxShieldBar;
    float p2ShieldCapTimer = 0.0f;
    float p2ShieldRegenDelay = 0.0f;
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
    UltimateCinematicState p2Cinematic{};

    auto addSwapChargeFromHit = [&](float& swapCharges, float energyGain) {
        float gain = energyGain * 0.55f * 0.05f;
        swapCharges = std::min(maxWeaponSwapCharges, swapCharges + gain);
    };

    auto trySwapPlayerWeapon = [&](Player& p, Combat& combat, float& w1Timer, float& w2Timer, float& swapCharges, bool targetInHitStun) {
        if (p.GetActualWeapon() == Weapon1 && p.GetWeapon2() != nullptr && w2Timer > 0.0f)
        {
            if (targetInHitStun)
            {
                if (swapCharges < 1.0f) return;
                swapCharges = std::max(0.0f, swapCharges - 1.0f);
            }
            p.SetActualWeapon(Weapon2);
            combat.OnWeaponSwapped();
        }
        else if (p.GetActualWeapon() == Weapon2 && p.GetWeapon1() != nullptr && w1Timer > 0.0f)
        {
            if (targetInHitStun)
            {
                if (swapCharges < 1.0f) return;
                swapCharges = std::max(0.0f, swapCharges - 1.0f);
            }
            p.SetActualWeapon(Weapon1);
            combat.OnWeaponSwapped();
        }
    };

    auto updateShieldState = [&](Player& selfP, Combat& selfCombat,
                               float& sEnergy, float& sCap, float& sCapTimer, float& sRegenDelay,
                               float& hitStun, float stepDt) {
        if (sCapTimer > 0.0f)
        {
            sCapTimer -= stepDt;
            if (sCapTimer < 0.0f) sCapTimer = 0.0f;
        }
        else if (sCap < maxShieldBar)
        {
            sCap = std::min(maxShieldBar, sCap + 12.0f * stepDt);
        }

        if (selfCombat.IsShieldActive())
        {
            sEnergy = std::max(0.0f, sEnergy - 4.5f * stepDt);
            sRegenDelay = 1.2f;
            if (sEnergy <= 0.0f)
            {
                sEnergy = 0.0f;
                selfCombat.SetShieldActive(false);
                hitStun = shieldBreakStunDuration;
                sRegenDelay = 2.0f;
                selfCombat.ForceNeutralOnHitStun();
            }
        }
        else if (sRegenDelay > 0.0f)
        {
            sRegenDelay -= stepDt;
            if (sRegenDelay < 0.0f) sRegenDelay = 0.0f;
        }
        else if (hitStun <= 0.0f && sEnergy < sCap)
        {
            sEnergy = std::min(sCap, sEnergy + 7.5f * stepDt);
        }

        selfP.SetShieldEnergy(static_cast<int>(std::ceil(sEnergy)));
    };

    auto tryComboEscape = [&](Player& selfP, Combat& selfCombat, Vector2& selfPos, Vector2& selfOff1, Vector2& selfOff2,
                          float& hitStun, float& kbTimer, float& invuln,
                          float& sEnergy, float& sCap, float& sCapTimer, float& sRegenDelay,
                          Vector2 rivalPos) -> bool {
        if (hitStun <= 0.0f || sEnergy < shieldThirdCost) return false;

        Vector2 oldCenter{ selfPos.x + 57.5f, selfPos.y + 100.0f };
        particles.SpawnSwapBurst(oldCenter, true, 22);

        sEnergy -= shieldThirdCost;
        sCap = std::min(sCap, sEnergy);
        sCapTimer = shieldCapPenaltyDuration;
        sRegenDelay = 1.5f;

        bool rivalIsLeft = (rivalPos.x < selfPos.x);
        float offsetX = rivalIsLeft ? -135.0f : 135.0f;
        selfPos.x = rivalPos.x + offsetX;
        selfPos.y = rivalPos.y;
        ClampPositionToStage(selfPos, stageCfg.width, stageCfg.height);
        selfOff1 = selfPos;
        selfOff2 = selfPos;

        Vector2 newCenter{ selfPos.x + 57.5f, selfPos.y + 100.0f };
        particles.SpawnSwapBurst(newCenter, false, 22);

        audioManager.PlaySfx(SfxId::SWAP_CLOAK, 0.04f);

        selfCombat.SetFlipX(rivalPos.x < selfPos.x);
        selfCombat.SetShieldActive(false);
        selfCombat.ForceNeutralOnHitStun();
        selfP.SetIsAttack(false);

        hitStun = 0.0f;
        kbTimer = 0.0f;
        invuln = 0.25f;
        selfP.SetShieldEnergy(static_cast<int>(std::ceil(sEnergy)));
        return true;
    };

    auto applyDamageWithShield = [&](Player& targetP, Combat& targetCombat,
                                   float& sEnergy, float& sRegenDelay, float& hitStun,
                                   float rawDmg, bool& dealtRealDamage) -> int {
        if (targetCombat.IsShieldActive() && sEnergy > 0.0f)
        {
            sEnergy -= rawDmg * 3.5f;
            sRegenDelay = 1.2f;
            dealtRealDamage = false;

            if (sEnergy <= 0.0f)
            {
                sEnergy = 0.0f;
                targetCombat.SetShieldActive(false);
                hitStun = shieldBreakStunDuration;
                sRegenDelay = 2.0f;
                targetCombat.ForceNeutralOnHitStun();
            }
            targetP.SetShieldEnergy(static_cast<int>(std::ceil(sEnergy)));
            return 0;
        }

        dealtRealDamage = true;
        int dmgInt = static_cast<int>(rawDmg);
        targetP.DamageReceived(dmgInt);
        return dmgInt;
    };

    auto startUltimateCinematic = [&](UltimateCinematicState& cin, Combat& attackerCombat, Player& attackerP, bool flip) {
        if (nsrCinematicAnim == nullptr) return;
        cin.active = true;
        cin.damageApplied = false;
        cin.currentFrame = 0;
        cin.ticksCounter = 0;
        cin.flipX = flip;
        attackerCombat.ForceNeutralOnHitStun();
        attackerP.SetIsAttack(false);
    };

    auto sendPlayerFlyingWithoutStun = [&](Combat& targetCombat, Vector2& targetPos, Vector2& targetOff1, Vector2& targetOff2,
                                           float& targetHitStun, float& targetKbTimer, float& targetKbDirX,
                                           float& targetKbSpeed, float& targetInvuln, float& targetBlinkAccum,
                                           bool& targetVisible, float attackerX) {
        targetHitStun = 0.0f;
        targetCombat.ForceNeutralOnHitStun();
        targetKbDirX = (attackerX <= targetPos.x) ? 1.0f : -1.0f;
        targetKbSpeed = ultimateKnockbackSpeed;
        targetKbTimer = ultimateKnockbackDuration;
        targetInvuln = postStunInvulnDuration;
        targetBlinkAccum = 0.0f;
        targetVisible = true;
        targetOff1 = targetPos;
        targetOff2 = targetPos;
    };

    auto stepAndDrawCinematic = [&](UltimateCinematicState& cin, int attackerIdx, float stepDt) {
        if (!cin.active || nsrCinematicAnim == nullptr) return;

        if (stepDt > 0.0f)
        {
            if (cin.ticksCounter >= nsrCinematicAnim->frameSpeed)
            {
                cin.ticksCounter = 0;
                if (cin.currentFrame < nsrCinematicAnim->totalFrames - 1)
                {
                    cin.currentFrame++;
                }
                else
                {
                    cin.active = false;
                    return;
                }
            }
            else
            {
                cin.ticksCounter++;
            }

            if (cin.currentFrame >= 30 && !cin.damageApplied)
            {
                cin.damageApplied = true;
                int ultDmg = static_cast<int>(std::round(playerMaxHealth * 0.30f));
                stageCamera.TriggerShake(14.0f, 0.28f);
                if (attackerIdx == 1)
                {
                    if (esDosJugadores)
                    {
                        player2.DamageReceived(ultDmg);
                        sendPlayerFlyingWithoutStun(
                            p2Combat, Player2Position, Player2OffSet1, Player2OffSet2,
                            p2HitStunTimer, p2KnockbackTimer, p2KnockbackDirX,
                            p2KnockbackSpeed, p2InvulnTimer, p2BlinkAccum,
                            drawP2Visible, PlayerPosition.x);
                    }
                    else
                    {
                        enemyAI.ApplyHitFrom(PlayerPosition.x + 57.5f, static_cast<float>(ultDmg), true, 0.0f);
                    }
                }
                else
                {
                    player1.DamageReceived(ultDmg);
                    sendPlayerFlyingWithoutStun(
                        p1Combat, PlayerPosition, PlayerOffSet1, PlayerOffSet2,
                        p1HitStunTimer, p1KnockbackTimer, p1KnockbackDirX,
                        p1KnockbackSpeed, p1InvulnTimer, p1BlinkAccum,
                        drawP1Visible, Player2Position.x);
                }
            }
        }

        if (!cin.active) return;

        DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 145});

        float srcW = nsrCinematicAnim->frameWidth;
        float srcH = nsrCinematicAnim->frameHeight;
        if (cin.flipX) srcW = -srcW;

        Rectangle srcRec{ static_cast<float>(cin.currentFrame) * nsrCinematicAnim->frameWidth, 0.0f, srcW, srcH };
        float drawW = nsrCinematicAnim->frameWidth * 2.0f;
        float drawH = nsrCinematicAnim->frameHeight * 2.0f;
        Rectangle dstRec{
            (static_cast<float>(screenWidth) - drawW) * 0.5f,
            (static_cast<float>(screenHeight) - drawH) * 0.5f,
            drawW,
            drawH
        };

        DrawTexturePro(nsrCinematicAnim->texture, srcRec, dstRec, {0.0f, 0.0f}, 0.0f, WHITE);
    };

    auto resolveMatchWinnerFromWins = [&]() {
        matchEnded = true;
        isRoundTransition = false;
        roundTransitionTimer = 0.0f;
        fightBannerTimer = 0.0f;
        drawP1Visible = true;
        drawP2Visible = true;
        audioManager.SetPaused(false);

        if (p1RoundWins > p2RoundWins) matchOutcome = 1;
        else if (p2RoundWins > p1RoundWins) matchOutcome = 2;
        else
        {
            float p1FinalHp = static_cast<float>(player1.GetHealth());
            float rivalFinalHp = esDosJugadores ? static_cast<float>(player2.GetHealth()) : enemyAI.GetHealth();
            matchOutcome = (p1FinalHp >= rivalFinalHp) ? 1 : 2;
        }

        audioManager.OnRoundTransitionOrMatchEnd();
    };

    auto handleRoundResolution = [&](float p1Hp, float rivalHp, bool timedOut) {
        bool p1Zero = (p1Hp <= 0.0f);
        bool rivalZero = (rivalHp <= 0.0f);
        bool sameLife = (std::fabs(p1Hp - rivalHp) < 0.0001f);

        if (sameLife || (p1Zero && rivalZero))
        {
            p1RoundWins++;
            p2RoundWins++;
        }
        else if (rivalZero) p1RoundWins++;
        else if (p1Zero) p2RoundWins++;
        else if (timedOut)
        {
            if (p1Hp > rivalHp) p1RoundWins++;
            else p2RoundWins++;
        }

        if (p1RoundWins >= winsToWinMatch || p2RoundWins >= winsToWinMatch || currentRound >= maxRounds)
        {
            resolveMatchWinnerFromWins();
            return;
        }

        currentRound++;
        isRoundTransition = true;
        roundTransitionTimer = roundTransitionDuration;
        transitionWasTimeOver = timedOut;
        fightBannerTimer = 0.0f;
        drawP1Visible = true;
        drawP2Visible = true;

        audioManager.OnRoundTransitionOrMatchEnd();
    };

    auto resetMatchState = [&]() {
        particles.Clear();
        ultFreezeParticleTimer = 0.0f;
        currentRound = 1;
        stageState.currentFrame = 0;
        stageState.ticksCounter = 0;
        stageState.unlockedThisRound = false;
        p1RoundWins = 0;
        p2RoundWins = 0;
        roundTimer = roundDuration;
        isPaused = false;
        isRoundTransition = false;
        roundTransitionTimer = 0.0f;
        transitionWasTimeOver = false;
        isPreFightCountdown = true;
        preFightTimer = 3.0f;
        fightBannerTimer = 0.0f;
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
        p1UltimateReady = false;
        p1Combat.SetUltimateReady(false);
        p1Cinematic = UltimateCinematicState{};
        p1SwapCharges = maxWeaponSwapCharges;
        p1ShieldEnergy = maxShieldBar;
        p1ShieldCap = maxShieldBar;
        p1ShieldCapTimer = 0.0f;
        p1ShieldRegenDelay = 0.0f;
        p1Combat.SetShieldActive(false);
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
        player1.SetHealth(playerMaxHealth);
        player1.SetShieldEnergy(static_cast<int>(maxShieldBar));
        player1.SetWeapon1(nullptr);
        player1.SetWeapon2(nullptr);
        player1.SetActualWeapon(Weapon1);
        player1.SetIsAttack(false);
        p1Combat.ForceNeutralOnHitStun();

        p2Energy = 0.0f;
        p2UltimateReady = false;
        p2Combat.SetUltimateReady(false);
        p2Cinematic = UltimateCinematicState{};
        p2SwapCharges = maxWeaponSwapCharges;
        p2ShieldEnergy = maxShieldBar;
        p2ShieldCap = maxShieldBar;
        p2ShieldCapTimer = 0.0f;
        p2ShieldRegenDelay = 0.0f;
        p2Combat.SetShieldActive(false);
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
        player2.SetHealth(playerMaxHealth);
        player2.SetShieldEnergy(static_cast<int>(maxShieldBar));
        player2.SetWeapon1(nullptr);
        player2.SetWeapon2(nullptr);
        player2.SetActualWeapon(Weapon1);
        player2.SetIsAttack(false);
        p2Combat.ForceNeutralOnHitStun();

        if (!esDosJugadores) {
            enemyAI.ResetMatch(rivalStartX, rivalStartY, MapDifficulty(selectedDifficulty));
        }

        rollRandomPickup();
        weaponPickup.Spawn(pickupSpawnBounds, {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f});
        p1Combat.UpdateMoveNSRPlayer1();
        p2Combat.UpdateMoveNSRPlayer1();

        stageCamera.Reset({PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f},
                          {rivalStartX + 57.5f, rivalStartY + 100.0f});

        audioManager.SetSelectedTrack(selectedTrack);
        audioManager.SetGameplayMode(ResolveMusicModeForTrack(selectedTrack));
        audioManager.OnMatchCountdownStart(currentRound);
    };

    auto resetRoundState = [&]() {
        particles.Clear();
        ultFreezeParticleTimer = 0.0f;
        roundTimer = roundDuration;
        stageState.unlockedThisRound = false;
        isPaused = false;
        isRoundTransition = false;
        roundTransitionTimer = 0.0f;
        transitionWasTimeOver = false;

        isPreFightCountdown = true;
        preFightTimer = 3.0f;
        fightBannerTimer = 0.0f;

        p1BotHitFlashTimer = 0.0f;

        PlayerPosition = {p1StartX, p1StartY};
        PlayerOffSet1 = PlayerPosition;
        PlayerOffSet2 = PlayerPosition;

        p1Cinematic = UltimateCinematicState{};
        p1Combat.SetUltimateReady(p1UltimateReady);
        p1SwapCharges = maxWeaponSwapCharges;
        p1ShieldEnergy = maxShieldBar;
        p1ShieldCap = maxShieldBar;
        p1ShieldCapTimer = 0.0f;
        p1ShieldRegenDelay = 0.0f;
        p1Combat.SetShieldActive(false);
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

        player1.SetHealth(playerMaxHealth);
        player1.SetShieldEnergy(static_cast<int>(maxShieldBar));
        player1.SetWeapon1(nullptr);
        player1.SetWeapon2(nullptr);
        player1.SetActualWeapon(Weapon1);
        player1.SetIsAttack(false);
        p1Combat.ForceNeutralOnHitStun();

        Player2Position = {rivalStartX, rivalStartY};
        Player2OffSet1 = Player2Position;
        Player2OffSet2 = Player2Position;

        p2Cinematic = UltimateCinematicState{};
        p2Combat.SetUltimateReady(p2UltimateReady);
        p2SwapCharges = maxWeaponSwapCharges;
        p2ShieldEnergy = maxShieldBar;
        p2ShieldCap = maxShieldBar;
        p2ShieldCapTimer = 0.0f;
        p2ShieldRegenDelay = 0.0f;
        p2Combat.SetShieldActive(false);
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

        player2.SetHealth(playerMaxHealth);
        player2.SetShieldEnergy(static_cast<int>(maxShieldBar));
        player2.SetWeapon1(nullptr);
        player2.SetWeapon2(nullptr);
        player2.SetActualWeapon(Weapon1);
        player2.SetIsAttack(false);
        p2Combat.ForceNeutralOnHitStun();

        if (!esDosJugadores) {
            enemyAI.ResetRound(rivalStartX, rivalStartY);
        }

        rollRandomPickup();
        weaponPickup.Spawn(pickupSpawnBounds, {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f});
        p1Combat.UpdateMoveNSRPlayer1();
        p2Combat.UpdateMoveNSRPlayer1();

        stageCamera.Reset({PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f},
                          {rivalStartX + 57.5f, rivalStartY + 100.0f});
    };

    while (!WindowShouldClose())
    {
        float rawDt = GetFrameTime();
        audioManager.Update(rawDt);

        bool anyPreFreezeActive = p1Combat.IsUltimatePreFreezeActive() || p2Combat.IsUltimatePreFreezeActive();
        float dt = (isRoundTransition || anyPreFreezeActive) ? 0.0f : rawDt;

        if (IsKeyPressed(KEY_F1))
        {
            showHitboxes = !showHitboxes;
        }

        if (IsKeyPressed(KEY_F2))
        {
            p2Energy = maxEnergy;
            p2UltimateReady = true;
            p2Combat.SetUltimateReady(true);
            p1Energy = maxEnergy;
            p1UltimateReady = true;
            p1Combat.SetUltimateReady(true);
        }

        if (currentScreen != SCREEN_GAME_PLAYING)
        {
            ActualizarMenu(&currentScreen, &selectedDifficulty, &esDosJugadores, &selectedTrack, &audioManager);

            if (currentScreen == SCREEN_LOADING)
            {
                if (loadingTimer <= 0.0f) loadingTimer = 0.45f;
                else
                {
                    loadingTimer -= rawDt;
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

            DibujarMenu(currentScreen,
                        selectedDifficulty,
                        esDosJugadores,
                        selectedTrack,
                        audioManager.GetStagePreviewTexture(),
                        audioManager.GetTrackName(selectedTrack));
            continue;
        }

        if (!isPreFightCountdown && !isRoundTransition && !matchEnded && IsKeyPressed(KEY_SPACE))
        {
            isPaused = !isPaused;
            audioManager.SetPaused(isPaused);
        }

        if (isPaused && !matchEnded && IsKeyPressed(KEY_Q))
        {
            isPaused = false;
            matchEnded = false;
            matchOutcome = 0;
            isPreFightCountdown = false;
            fightBannerTimer = 0.0f;
            audioManager.SetPaused(false);
            audioManager.StopAll(false);
            currentScreen = SCREEN_MAIN_MENU;
            continue;
        }

        if (matchEnded)
        {
            if (IsKeyPressed(KEY_R))
            {
                audioManager.SetPaused(false);
                audioManager.OnExitVictoryScreen();
                resetMatchState();
            }
            else if (IsKeyPressed(KEY_B))
            {
                isPaused = false;
                matchEnded = false;
                matchOutcome = 0;
                audioManager.SetPaused(false);
                audioManager.OnExitVictoryScreen();
                currentScreen = SCREEN_MAIN_MENU;
                continue;
            }
        }

        if (!isPaused && !matchEnded)
        {
            if (isRoundTransition)
            {
                roundTransitionTimer -= rawDt;
                if (roundTransitionTimer <= 0.0f) resetRoundState();
            }
            else if (isPreFightCountdown)
            {
                preFightTimer -= rawDt;
                if (preFightTimer <= 0.0f)
                {
                    preFightTimer = 0.0f;
                    isPreFightCountdown = false;
                    fightBannerTimer = 0.6f;
                    audioManager.OnFightStarted(currentRound);
                }
            }
            else if (fightBannerTimer > 0.0f)
            {
                fightBannerTimer -= rawDt;
                if (fightBannerTimer < 0.0f) fightBannerTimer = 0.0f;
            }
        }

        bool anyCinematicActive = p1Cinematic.active || p2Cinematic.active;
        bool canSimulateCombat = (!isPaused && !isPreFightCountdown && !isRoundTransition && !matchEnded);

        if (canSimulateCombat && anyPreFreezeActive)
        {
            ultFreezeParticleTimer -= rawDt;
            if (ultFreezeParticleTimer <= 0.0f)
            {
                ultFreezeParticleTimer = 0.08f;
                if (p1Combat.IsUltimatePreFreezeActive())
                {
                    particles.SpawnUltimateChargeBurst({ PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f }, 16);
                }
                if (p2Combat.IsUltimatePreFreezeActive())
                {
                    particles.SpawnUltimateChargeBurst({ Player2Position.x + 57.5f, Player2Position.y + 100.0f }, 16);
                }
            }
        }
        else
        {
            ultFreezeParticleTimer = 0.0f;
        }

        if (canSimulateCombat)
        {
            particles.Update(rawDt);
        }

        if (canSimulateCombat)
        {
            float rivalCurrentHealth = esDosJugadores ? static_cast<float>(player2.GetHealth()) : enemyAI.GetHealth();
            if (player1.GetHealth() > 0 && rivalCurrentHealth > 0.0f)
            {
                roundTimer -= dt;
                if (roundTimer <= 0.0f)
                {
                    roundTimer = 0.0f;
                    handleRoundResolution(static_cast<float>(player1.GetHealth()), rivalCurrentHealth, true);
                }
            }

            updateShieldState(player1, p1Combat, p1ShieldEnergy, p1ShieldCap, p1ShieldCapTimer, p1ShieldRegenDelay, p1HitStunTimer, dt);
            if (esDosJugadores)
            {
                updateShieldState(player2, p2Combat, p2ShieldEnergy, p2ShieldCap, p2ShieldCapTimer, p2ShieldRegenDelay, p2HitStunTimer, dt);
            }
        }

        bool canStepFighters = canSimulateCombat && !anyCinematicActive;

        if (canStepFighters)
        {
            if (p1HitStunTimer > 0.0f && (IsKeyPressed(KEY_I) || IsKeyPressed(KEY_O)) && IsKeyDown(KEY_I) && IsKeyDown(KEY_O))
            {
                Vector2 rivalPos = esDosJugadores ? Player2Position : enemyAI.GetPosition();
                tryComboEscape(player1, p1Combat, PlayerPosition, PlayerOffSet1, PlayerOffSet2,
                               p1HitStunTimer, p1KnockbackTimer, p1InvulnTimer,
                               p1ShieldEnergy, p1ShieldCap, p1ShieldCapTimer, p1ShieldRegenDelay, rivalPos);
            }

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
                ClampPositionToStage(PlayerPosition, stageCfg.width, stageCfg.height);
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
                    else player1.SetIsAttack(false);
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
                    else player1.SetIsAttack(false);
                }
            }

            if (p1HitStunTimer <= 0.0f && IsKeyPressed(KEY_P))
            {
                bool rivalInStun = esDosJugadores ? (p2HitStunTimer > 0.0f) : enemyAI.IsStunned();
                trySwapPlayerWeapon(player1, p1Combat, p1Weapon1Timer, p1Weapon2Timer, p1SwapCharges, rivalInStun);
            }

            if (esDosJugadores)
            {
                if (p2HitStunTimer > 0.0f && (IsKeyPressed(KEY_G) || IsKeyPressed(KEY_H)) && IsKeyDown(KEY_G) && IsKeyDown(KEY_H))
                {
                    tryComboEscape(player2, p2Combat, Player2Position, Player2OffSet1, Player2OffSet2,
                                   p2HitStunTimer, p2KnockbackTimer, p2InvulnTimer,
                                   p2ShieldEnergy, p2ShieldCap, p2ShieldCapTimer, p2ShieldRegenDelay, PlayerPosition);
                }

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
                    ClampPositionToStage(Player2Position, stageCfg.width, stageCfg.height);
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
                        else player2.SetIsAttack(false);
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
                        else player2.SetIsAttack(false);
                    }
                }

                if (p2HitStunTimer <= 0.0f && IsKeyPressed(KEY_J))
                {
                    trySwapPlayerWeapon(player2, p2Combat, p2Weapon1Timer, p2Weapon2Timer, p2SwapCharges, p1HitStunTimer > 0.0f);
                }
            }

            if (!anyPreFreezeActive)
            {
                bool wasPickupActive = weaponPickup.IsActive();
                Vector2 p1Center = {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f};
                weaponPickup.Update(dt, pickupSpawnBounds, p1Center);
                if (!wasPickupActive && weaponPickup.IsActive()) rollRandomPickup();
                ClampPositionToStage(PlayerPosition, stageCfg.width, stageCfg.height);

                if (!player1.GetIsAttack() && !p1Combat.IsShieldActive() && p1HitStunTimer <= 0.0f && p1KnockbackTimer <= 0.0f)
                {
                    PlayerOffSet1 = PlayerPosition;
                    PlayerOffSet2 = PlayerPosition;
                    float rivalX = esDosJugadores ? Player2Position.x : enemyAI.GetPosition().x;
                    p1Combat.SetFlipX(rivalX < PlayerPosition.x);
                }

                if (esDosJugadores)
                {
                    ClampPositionToStage(Player2Position, stageCfg.width, stageCfg.height);
                    if (!player2.GetIsAttack() && !p2Combat.IsShieldActive() && p2HitStunTimer <= 0.0f && p2KnockbackTimer <= 0.0f)
                    {
                        Player2OffSet1 = Player2Position;
                        Player2OffSet2 = Player2Position;
                        p2Combat.SetFlipX(PlayerPosition.x < Player2Position.x);
                    }
                }
            }
        }
        else if (canSimulateCombat && anyCinematicActive)
        {
            if (p1KnockbackTimer > 0.0f)
            {
                p1KnockbackTimer -= rawDt;
                if (p1KnockbackTimer < 0.0f) p1KnockbackTimer = 0.0f;
                PlayerPosition.x += p1KnockbackDirX * p1KnockbackSpeed * rawDt;
                ClampPositionToStage(PlayerPosition, stageCfg.width, stageCfg.height);
                PlayerOffSet1 = PlayerPosition;
                PlayerOffSet2 = PlayerPosition;
            }
            if (p2KnockbackTimer > 0.0f)
            {
                p2KnockbackTimer -= rawDt;
                if (p2KnockbackTimer < 0.0f) p2KnockbackTimer = 0.0f;
                Player2Position.x += p2KnockbackDirX * p2KnockbackSpeed * rawDt;
                ClampPositionToStage(Player2Position, stageCfg.width, stageCfg.height);
                Player2OffSet1 = Player2Position;
                Player2OffSet2 = Player2Position;
            }
        }

        Vector2 p1CamCenter{ PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f };
        Vector2 p2CamCenter = esDosJugadores
            ? Vector2{ Player2Position.x + 57.5f, Player2Position.y + 100.0f }
            : Vector2{ enemyAI.GetPosition().x + 57.5f, enemyAI.GetPosition().y + 100.0f };
        float shakeDt = isPaused ? 0.0f : rawDt;
        stageCamera.Update(p1CamCenter, p2CamCenter, screenWidth, screenHeight, shakeDt, anyPreFreezeActive);

        BeginDrawing();
        ClearBackground(GetRoundStageColor(currentRound));

        BeginMode2D(stageCamera.camera);

        if (stageAnim != nullptr && stageAnim->texture.id != 0 && stageAnim->totalFrames > 0)
        {
            int maxFrameIndex = stageAnim->totalFrames - 1;
            int targetFrame = 0;

            if (currentRound == 1)
            {
                targetFrame = 0;
                stageState.currentFrame = 0;
                stageState.ticksCounter = 0;
            }
            else if (currentRound == 2)
            {
                if (!isPreFightCountdown && fightBannerTimer <= 0.0f)
                {
                    stageState.unlockedThisRound = true;
                }
                targetFrame = std::min(5, maxFrameIndex);
            }
            else
            {
                if (!isPreFightCountdown && fightBannerTimer <= 0.0f)
                {
                    stageState.unlockedThisRound = true;
                }
                targetFrame = std::min(11, maxFrameIndex);
            }

            if (canSimulateCombat && stageState.unlockedThisRound && stageState.currentFrame < targetFrame)
            {
                int speed = (stageAnim->frameSpeed > 0) ? stageAnim->frameSpeed : 8;
                if (stageState.ticksCounter >= speed)
                {
                    stageState.ticksCounter = 0;
                    stageState.currentFrame++;
                }
                else
                {
                    stageState.ticksCounter++;
                }
            }
            else if (stageState.currentFrame > targetFrame && currentRound == 1)
            {
                stageState.currentFrame = targetFrame;
            }

            Rectangle srcRec{
                static_cast<float>(stageState.currentFrame) * stageAnim->frameWidth,
                0.0f,
                stageAnim->frameWidth,
                stageAnim->frameHeight
            };

            Rectangle dstRec{ 0.0f, 0.0f, stageCfg.width, stageCfg.height };
            DrawTexturePro(stageAnim->texture, srcRec, dstRec, { 0.0f, 0.0f }, 0.0f, WHITE);
        }

        p1Combat.UpdatePlayerHurtbox();
        if (esDosJugadores) p2Combat.UpdatePlayerHurtbox();

        weaponPickup.Draw();

        if (canStepFighters)
        {
            if (!anyPreFreezeActive)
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
            }

            bool isP1Stunned = (p1HitStunTimer > 0.0f);
            if (isP1Stunned) p1Combat.RenderStunnedPose();
            else p1Combat.UpdateMoveNSRPlayer1();

            if (p1UltimateReady && !p1Combat.IsUltimateReady())
            {
                p1UltimateReady = false;
                p1Energy = 0.0f;
            }

            Vector2 p1Center = {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f};

            if (esDosJugadores)
            {
                bool isP2Stunned = (p2HitStunTimer > 0.0f);
                if (isP2Stunned) p2Combat.RenderStunnedPose();
                else p2Combat.UpdateMoveNSRPlayer1();

                if (p2UltimateReady && !p2Combat.IsUltimateReady())
                {
                    p2UltimateReady = false;
                    p2Energy = 0.0f;
                }

                float p1DepthY = PlayerPosition.y + 200.0f;
                float p2DepthY = Player2Position.y + 200.0f;

                auto drawP1 = [&]() {
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                    p1Combat.DrawShieldBubble(SKYBLUE, p1ShieldEnergy / maxShieldBar);
                };
                auto drawP2 = [&]() {
                    if (drawP2Visible) p2Combat.DrawPlayer(isP2Stunned);
                    p2Combat.DrawShieldBubble(GOLD, p2ShieldEnergy / maxShieldBar);
                };

                if (p1DepthY <= p2DepthY) { drawP1(); drawP2(); }
                else { drawP2(); drawP1(); }

                p1Combat.UpdatePlayerHurtbox();
                p2Combat.UpdatePlayerHurtbox();

                if (p1HitStunTimer <= 0.0f && p2InvulnTimer <= 0.0f && !anyPreFreezeActive)
                {
                    bool p1HitConnected = false;
                    bool p1HitWasPunch = false;
                    bool p1HitWasSpecial = IsWeaponSpecialMove(p1Combat);
                    float p1GainedEnergy = 0.0f;
                    bool dealtRealDmg = false;
                    Vector2 p2Center{ Player2Position.x + 57.5f, Player2Position.y + 100.0f };

                    p1Combat.UpdatePlayerHitboxes(dt, p2Combat.GetPlayerHurtbox().GetRect(), [&](float dmg, float energyGain) {
                        bool isPunch = (dmg <= 1.0f && energyGain <= 1.0f);
                        if (isPunch) p1HitWasPunch = true;
                        applyDamageWithShield(player2, p2Combat, p2ShieldEnergy, p2ShieldRegenDelay, p2HitStunTimer, dmg, dealtRealDmg);
                        p1GainedEnergy += energyGain;
                        p1HitConnected = true;

                        stageCamera.TriggerShake(isPunch ? 5.5f : 10.5f, isPunch ? 0.12f : 0.20f);
                        if (!isPunch)
                        {
                            spawnWeaponAttackParticles(player1, &p1PlasmaPiercer, p2Center, p1Combat.GetFlipX());
                        }
                    });

                    if (p1Combat.ConsumeUltimateConnected())
                    {
                        if (dealtRealDmg)
                        {
                            sendPlayerFlyingWithoutStun(
                                p2Combat, Player2Position, Player2OffSet1, Player2OffSet2,
                                p2HitStunTimer, p2KnockbackTimer, p2KnockbackDirX,
                                p2KnockbackSpeed, p2InvulnTimer, p2BlinkAccum,
                                drawP2Visible, PlayerPosition.x);
                            startUltimateCinematic(p1Cinematic, p1Combat, player1, p1Combat.GetFlipX());
                        }
                    }
                    else if (p1HitConnected)
                    {
                        addSwapChargeFromHit(p1SwapCharges, p1GainedEnergy);
                        if (p1Energy < maxEnergy)
                        {
                            p1Energy += p1GainedEnergy * energyGainMultiplier;
                            if (p1Energy >= maxEnergy)
                            {
                                p1Energy = maxEnergy;
                                p1UltimateReady = true;
                                p1Combat.SetUltimateReady(true);
                            }
                        }

                        if (dealtRealDmg && p2HitStunTimer < shieldBreakStunDuration)
                        {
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
                }

                if (p2HitStunTimer <= 0.0f && p1InvulnTimer <= 0.0f && !anyPreFreezeActive)
                {
                    bool p2HitConnected = false;
                    bool p2HitWasPunch = false;
                    bool p2HitWasSpecial = IsWeaponSpecialMove(p2Combat);
                    float p2GainedEnergy = 0.0f;
                    bool dealtRealDmg = false;

                    p2Combat.UpdatePlayerHitboxes(dt, p1Combat.GetPlayerHurtbox().GetRect(), [&](float dmg, float energyGain) {
                        bool isPunch = (dmg <= 1.0f && energyGain <= 1.0f);
                        if (isPunch) p2HitWasPunch = true;
                        applyDamageWithShield(player1, p1Combat, p1ShieldEnergy, p1ShieldRegenDelay, p1HitStunTimer, dmg, dealtRealDmg);
                        p2GainedEnergy += energyGain;
                        p2HitConnected = true;

                        stageCamera.TriggerShake(isPunch ? 5.5f : 10.5f, isPunch ? 0.12f : 0.20f);
                        if (!isPunch)
                        {
                            spawnWeaponAttackParticles(player2, &p2PlasmaPiercer, p1Center, p2Combat.GetFlipX());
                        }
                    });

                    if (p2Combat.ConsumeUltimateConnected())
                    {
                        if (dealtRealDmg)
                        {
                            sendPlayerFlyingWithoutStun(
                                p1Combat, PlayerPosition, PlayerOffSet1, PlayerOffSet2,
                                p1HitStunTimer, p1KnockbackTimer, p1KnockbackDirX,
                                p1KnockbackSpeed, p1InvulnTimer, p1BlinkAccum,
                                drawP1Visible, Player2Position.x);
                            startUltimateCinematic(p2Cinematic, p2Combat, player2, p2Combat.GetFlipX());
                        }
                    }
                    else if (p2HitConnected)
                    {
                        addSwapChargeFromHit(p2SwapCharges, p2GainedEnergy);
                        if (p2Energy < maxEnergy)
                        {
                            p2Energy += p2GainedEnergy * energyGainMultiplier;
                            if (p2Energy >= maxEnergy)
                            {
                                p2Energy = maxEnergy;
                                p2UltimateReady = true;
                                p2Combat.SetUltimateReady(true);
                            }
                        }

                        if (dealtRealDmg && p1HitStunTimer < shieldBreakStunDuration)
                        {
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
            }
            else
            {
                Vector2 rivalCenter = {enemyAI.GetPosition().x + 57.5f, enemyAI.GetPosition().y + 100.0f};
                if (!anyPreFreezeActive)
                {
                    enemyAI.Update(p1Center, player1.GetIsAttack(), stageW, stageH, weaponPickup.IsActive(), weaponPickup.GetPosition());
                    enemyAI.UpdateAttackHitbox(p1Center);
                }

                float p1DepthY = PlayerPosition.y + 200.0f;
                float botDepthY = enemyAI.GetPosition().y + 200.0f;

                auto drawBotWithBubble = [&]() {
                    enemyAI.DrawEnemy();
                    if (enemyAI.IsShielding())
                    {
                        Vector2 bCenter = {enemyAI.GetPosition().x + 57.5f, enemyAI.GetPosition().y + 100.0f};
                        float ratio = enemyAI.GetShieldEnergy() / enemyAI.GetMaxShieldEnergy();
                        float r = 92.0f + 24.0f * std::max(0.15f, std::min(1.0f, ratio));
                        DrawCircleV(bCenter, r, Fade(MAGENTA, 0.22f));
                        DrawCircleLinesV(bCenter, r, MAGENTA);
                    }
                };

                if (p1DepthY <= botDepthY)
                {
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                    p1Combat.DrawShieldBubble(SKYBLUE, p1ShieldEnergy / maxShieldBar);
                    drawBotWithBubble();
                }
                else
                {
                    drawBotWithBubble();
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                    p1Combat.DrawShieldBubble(SKYBLUE, p1ShieldEnergy / maxShieldBar);
                }

                p1Combat.UpdatePlayerHurtbox();
                Rectangle botHurtbox = {enemyAI.GetPosition().x, enemyAI.GetPosition().y, 115.0f, 200.0f};

                if (p1HitStunTimer <= 0.0f && !enemyAI.IsInvulnerable() && !anyPreFreezeActive)
                {
                    bool p1HitConnected = false;
                    bool p1HitWasPunch = false;
                    bool p1HitWasSpecial = IsWeaponSpecialMove(p1Combat);
                    float p1GainedEnergy = 0.0f;
                    p1Combat.UpdatePlayerHitboxes(dt, botHurtbox, [&](float dmg, float energyGain) {
                        bool isPunch = (dmg <= 1.0f && energyGain <= 1.0f);
                        if (isPunch) p1HitWasPunch = true;
                        float appliedBotStun = isPunch ? playerHitStunDuration : (p1HitWasSpecial ? specialHitStunDuration : playerHitStunDuration);
                        enemyAI.ApplyHitFrom(p1Center.x, dmg, isPunch, appliedBotStun);
                        p1GainedEnergy += energyGain;
                        p1HitConnected = true;

                        stageCamera.TriggerShake(isPunch ? 5.5f : 10.5f, isPunch ? 0.12f : 0.20f);
                        if (!isPunch)
                        {
                            spawnWeaponAttackParticles(player1, &p1PlasmaPiercer, rivalCenter, p1Combat.GetFlipX());
                        }
                    });

                    if (p1Combat.ConsumeUltimateConnected())
                    {
                        if (!enemyAI.IsShielding())
                        {
                            enemyAI.ApplyHitFrom(p1Center.x, 0.0f, true, 0.0f);
                            startUltimateCinematic(p1Cinematic, p1Combat, player1, p1Combat.GetFlipX());
                        }
                    }
                    else if (p1HitConnected)
                    {
                        p1BotHitCount++;
                        p1BotHitFlashTimer = 0.35f;
                        addSwapChargeFromHit(p1SwapCharges, p1GainedEnergy);

                        if (p1Combat.IsComboFinisherActive())
                        {
                            enemyAI.ApplyHitFrom(p1Center.x, 0.0f, true, 0.0f);
                            p1Combat.ConsumeComboFinisher();
                        }

                        if (p1Energy < maxEnergy)
                        {
                            p1Energy += p1GainedEnergy * energyGainMultiplier;
                            if (p1Energy >= maxEnergy)
                            {
                                p1Energy = maxEnergy;
                                p1UltimateReady = true;
                                p1Combat.SetUltimateReady(true);
                            }
                        }
                    }
                }

                if (p1InvulnTimer <= 0.0f && !anyPreFreezeActive)
                {
                    int botDmg = 0;
                    float botEnergyGain = 0.0f;
                    if (enemyAI.TryApplyAttackHit(p1Combat.GetPlayerHurtbox().GetRect(), botDmg, botEnergyGain))
                    {
                        bool dealtRealDmg = false;
                        applyDamageWithShield(player1, p1Combat, p1ShieldEnergy, p1ShieldRegenDelay, p1HitStunTimer, static_cast<float>(botDmg), dealtRealDmg);
                        enemyAI.AddSwapChargeFromDamage(botEnergyGain);

                        bool botHitWasPunch = (botDmg <= 1);
                        stageCamera.TriggerShake(botHitWasPunch ? 5.5f : 10.5f, botHitWasPunch ? 0.12f : 0.20f);
                        if (!botHitWasPunch && enemyAI.HasWeapon())
                        {
                            Weapon* botWeap = enemyAI.GetCurrentWeapon();
                            if (botWeap != nullptr && botWeap->GetWeaponName() == "PlasmaPiercer")
                                particles.SpawnSpearBurst(p1Center, enemyAI.GetFlipX(), 14);
                            else
                                particles.SpawnSwordBurst(p1Center, enemyAI.GetFlipX(), 14);
                        }

                        if (p2Energy < maxEnergy)
                        {
                            p2Energy += botEnergyGain * energyGainMultiplier;
                            if (p2Energy >= maxEnergy)
                            {
                                p2Energy = maxEnergy;
                                p2UltimateReady = true;
                                p2Combat.SetUltimateReady(true);
                            }
                        }

                        if (dealtRealDmg && p1HitStunTimer < shieldBreakStunDuration)
                        {
                            p1Combat.ForceNeutralOnHitStun();
                            p1KnockbackDirX = (rivalCenter.x <= p1Center.x) ? 1.0f : -1.0f;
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
                }
                (void)rivalCenter;
            }
        }
        else
        {
            bool isP1Stunned = (p1HitStunTimer > 0.0f);
            auto renderFrozenP1 = [&]() {
                if (!drawP1Visible) return;
                Move* curr = p1Combat.GetCombatManager().GetCurrentMove();
                if (curr != nullptr && const_cast<CombatManager&>(p1Combat.GetCombatManager()).ValidateMove())
                {
                    const_cast<CombatManager&>(p1Combat.GetCombatManager()).ExecuteMove(
                        p1Combat.GetDepthSwapStart(),
                        p1Combat.GetDepthSwapEnd(),
                        p1Combat.GetFlipX(),
                        p1Combat.GetRotation(),
                        false,
                        false,
                        true
                    );
                }
                else p1Combat.DrawPlayer(isP1Stunned);
            };

            if (esDosJugadores)
            {
                bool isP2Stunned = (p2HitStunTimer > 0.0f);
                auto renderFrozenP2 = [&]() {
                    if (!drawP2Visible) return;
                    Move* curr = p2Combat.GetCombatManager().GetCurrentMove();
                    if (curr != nullptr && const_cast<CombatManager&>(p2Combat.GetCombatManager()).ValidateMove())
                    {
                        const_cast<CombatManager&>(p2Combat.GetCombatManager()).ExecuteMove(
                            p2Combat.GetDepthSwapStart(),
                            p2Combat.GetDepthSwapEnd(),
                            p2Combat.GetFlipX(),
                            p2Combat.GetRotation(),
                            false,
                            false,
                            true
                        );
                    }
                    else p2Combat.DrawPlayer(isP2Stunned);
                };

                float p1DepthY = PlayerPosition.y + 200.0f;
                float p2DepthY = Player2Position.y + 200.0f;

                if (p1DepthY <= p2DepthY) { renderFrozenP1(); renderFrozenP2(); }
                else { renderFrozenP2(); renderFrozenP1(); }
            }
            else
            {
                float p1DepthY = PlayerPosition.y + 200.0f;
                float botDepthY = enemyAI.GetPosition().y + 200.0f;

                if (p1DepthY <= botDepthY)
                {
                    renderFrozenP1();
                    enemyAI.DrawEnemy();
                }
                else
                {
                    enemyAI.DrawEnemy();
                    renderFrozenP1();
                }
            }
        }

        particles.Draw();

        if (showHitboxes)
        {
            stageCamera.DrawBoundsDebug();
        }

        EndMode2D();

        if (p1Cinematic.active)
        {
            stepAndDrawCinematic(p1Cinematic, 1, canSimulateCombat ? dt : 0.0f);
        }
        else if (p2Cinematic.active)
        {
            stepAndDrawCinematic(p2Cinematic, 2, canSimulateCombat ? dt : 0.0f);
        }

        if (canSimulateCombat)
        {
            float p1HpAfterStep = static_cast<float>(player1.GetHealth());
            float rivalHpAfterStep = esDosJugadores ? static_cast<float>(player2.GetHealth()) : enemyAI.GetHealth();
            if (p1HpAfterStep <= 0.0f || rivalHpAfterStep <= 0.0f)
            {
                handleRoundResolution(p1HpAfterStep, rivalHpAfterStep, false);
            }
        }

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
            p1RoundWins,
            winsToWinMatch,
            p1HasWeapon,
            p1ActiveSlot,
            p1Slot1Icon,
            p1Slot2Icon,
            p1ActiveTimer,
            p1SwapCharges,
            maxWeaponSwapCharges,
            p1ShieldEnergy,
            maxShieldBar,
            p1ShieldCap,
            p1Combat.IsShieldActive(),
            p1ShieldCapTimer};

        FighterHUDState rightHud{
            esDosJugadores ? "PLAYER 2" : "CPU",
            p2HealthHud,
            static_cast<float>(playerMaxHealth),
            p2Energy,
            maxEnergy,
            p2RoundWins,
            winsToWinMatch,
            p2HasWeapon,
            p2ActiveSlot,
            p2Slot1Icon,
            p2Slot2Icon,
            p2ActiveTimer,
            esDosJugadores ? p2SwapCharges : enemyAI.GetWeaponSwapCharges(),
            maxWeaponSwapCharges,
            esDosJugadores ? p2ShieldEnergy : enemyAI.GetShieldEnergy(),
            maxShieldBar,
            esDosJugadores ? p2ShieldCap : enemyAI.GetShieldCap(),
            esDosJugadores ? p2Combat.IsShieldActive() : enemyAI.IsShielding(),
            esDosJugadores ? p2ShieldCapTimer : enemyAI.GetShieldCapTimer()};

        HUD::Draw(screenWidth, screenHeight, leftHud, rightHud, hudFont, currentRound, maxRounds, roundTimer);

        auto DrawFighterNameTag = [&](Vector2 topLeftPos, float width, const char* text, Color textColor, bool visible = true) {
            if (!visible || text == nullptr || text[0] == '\0') return;

            const float fontSize = 16.0f;
            const float spacing = 1.5f;
            Font fontToUse = (hudFont.texture.id != 0) ? hudFont : GetFontDefault();

            Vector2 screenTop = GetWorldToScreen2D({ topLeftPos.x + width * 0.5f, topLeftPos.y }, stageCamera.camera);
            Vector2 measured = MeasureTextEx(fontToUse, text, fontSize, spacing);
            float x = screenTop.x - (measured.x * 0.5f);
            float y = screenTop.y - measured.y - 10.0f;

            if (y < 6.0f) y = screenTop.y + 8.0f;

            Rectangle pill{ x - 6.0f, y - 3.0f, measured.x + 12.0f, measured.y + 6.0f };
            DrawRectangleRec(pill, Fade(BLACK, 0.55f));
            DrawTextEx(fontToUse, text, { x, y }, fontSize, spacing, textColor);
        };

        DrawFighterNameTag(PlayerPosition, 115.0f, esDosJugadores ? "PLAYER 1" : "PLAYER", SKYBLUE, true);
        if (esDosJugadores) DrawFighterNameTag(Player2Position, 115.0f, "PLAYER 2", GOLD, true);
        else DrawFighterNameTag(enemyAI.GetPosition(), 115.0f, "ENEMY", ORANGE, true);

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
                    weapLabel, p1ActiveTimer, w1Name, p1Weapon1Timer, w2Name, p1Weapon2Timer,
                    moveName, player1.GetIsAttack() ? 1 : 0, p1BotHitCount,
                    (p1BotHitFlashTimer > 0.0f) ? "[HIT!]" : ""
                ),
                20, static_cast<int>(screenHeight * 0.22f), 18,
                (p1BotHitFlashTimer > 0.0f) ? GREEN : RAYWHITE
            );
        }

        if (!isPaused && !matchEnded && isRoundTransition)
        {
            const char* title = transitionWasTimeOver ? "TIME OVER" : "ROUND END";
            const char* subtitle = TextFormat("ROUND %d  (%d - %d)", currentRound, p1RoundWins, p2RoundWins);
            const char* timerText = TextFormat("%.1f", (roundTransitionTimer > 0.0f) ? roundTransitionTimer : 0.0f);

            int titleFontSize = 68, subtitleFontSize = 30, timerFontSize = 34;
            int titleX = screenWidth / 2 - MeasureText(title, titleFontSize) / 2;
            int titleY = screenHeight / 2 - 110;
            int subX = screenWidth / 2 - MeasureText(subtitle, subtitleFontSize) / 2;
            int subY = screenHeight / 2 - 22;
            int secX = screenWidth / 2 - MeasureText(timerText, timerFontSize) / 2;
            int secY = screenHeight / 2 + 24;

            DrawText(title, titleX + 4, titleY + 4, titleFontSize, (Color){0, 0, 0, 210});
            DrawText(title, titleX, titleY, titleFontSize, (Color){245, 220, 40, 255});
            DrawText(subtitle, subX + 2, subY + 2, subtitleFontSize, (Color){0, 0, 0, 200});
            DrawText(subtitle, subX, subY, subtitleFontSize, RAYWHITE);
            DrawText(timerText, secX + 2, secY + 2, timerFontSize, (Color){0, 0, 0, 190});
            DrawText(timerText, secX, secY, timerFontSize, (Color){230, 232, 238, 255});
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
            DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 125});
            Rectangle pausePanel = { screenWidth * 0.5f - 175.0f, screenHeight * 0.5f - 175.0f, 350.0f, 350.0f };
            DrawRectangleRec(pausePanel, (Color){12, 14, 20, 185});
            DrawRectangleLinesEx(pausePanel, 3.0f, (Color){245, 220, 40, 215});

            Vector2 iconCenter = { screenWidth * 0.5f, screenHeight * 0.5f - 12.0f };
            float radius = 76.0f;
            DrawCircleLines((int)iconCenter.x, (int)iconCenter.y, radius, (Color){240, 240, 245, 225});
            DrawCircleLines((int)iconCenter.x, (int)iconCenter.y, radius - 2.0f, (Color){240, 240, 245, 225});

            float barWidth = 20.0f, barHeight = 74.0f, barSpacing = 16.0f;
            Rectangle leftBar = { iconCenter.x - (barSpacing * 0.5f + barWidth), iconCenter.y - barHeight * 0.5f, barWidth, barHeight };
            Rectangle rightBar = { iconCenter.x + (barSpacing * 0.5f), iconCenter.y - barHeight * 0.5f, barWidth, barHeight };
            DrawRectangleRec(leftBar, (Color){245, 220, 40, 235});
            DrawRectangleRec(rightBar, (Color){245, 220, 40, 235});

            const char* label = "PAUSA";
            DrawText(label, static_cast<int>(screenWidth * 0.5f) - MeasureText(label, 20) / 2, static_cast<int>(pausePanel.y + pausePanel.height - 58.0f), 20, (Color){235, 235, 240, 225});
            const char* pauseHint = "[SPACE] CONTINUAR   [Q] MENÚ";
            DrawText(pauseHint, static_cast<int>(screenWidth * 0.5f) - MeasureText(pauseHint, 15) / 2, static_cast<int>(pausePanel.y + pausePanel.height - 30.0f), 15, (Color){195, 200, 212, 225});
        }

        if (matchEnded)
        {
            DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 150});
            Rectangle endPanel = { screenWidth * 0.5f - 340.0f, screenHeight * 0.5f - 165.0f, 680.0f, 330.0f };
            const char* titleText = "FIN DE PARTIDA";
            const char* subtitleText = "";
            Color accentColor = (Color){245, 220, 40, 255};

            if (esDosJugadores)
            {
                if (matchOutcome == 1)
                {
                    titleText = "PLAYER 1 WINS";
                    subtitleText = TextFormat("¡Player 1 gana el combate (%d - %d)!", p1RoundWins, p2RoundWins);
                    accentColor = (Color){80, 190, 255, 255};
                }
                else
                {
                    titleText = "PLAYER 2 WINS";
                    subtitleText = TextFormat("¡Player 2 gana el combate (%d - %d)!", p2RoundWins, p1RoundWins);
                    accentColor = (Color){110, 225, 135, 255};
                }
            }
            else
            {
                if (matchOutcome == 1)
                {
                    titleText = "VICTORIA";
                    subtitleText = TextFormat("¡Has ganado el mejor de 3 (%d - %d)!", p1RoundWins, p2RoundWins);
                    accentColor = (Color){80, 220, 110, 255};
                }
                else
                {
                    titleText = "GAME OVER";
                    subtitleText = TextFormat("Has perdido (%d - %d). Vuelve a intentarlo.", p1RoundWins, p2RoundWins);
                    accentColor = (Color){230, 65, 65, 255};
                }
            }

            DrawRectangleRec(endPanel, (Color){14, 16, 24, 225});
            DrawRectangleLinesEx(endPanel, 3.0f, accentColor);

            int titleFontSize = 48, subtitleFontSize = 24, hintFontSize = 20;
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

    audioManager.Shutdown();

    if (swordPickupIcon.id != 0) UnloadTexture(swordPickupIcon);
    if (spearPickupIcon.id != 0) UnloadTexture(spearPickupIcon);

    CloseWindow();
    return 0;
}