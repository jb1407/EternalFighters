#ifndef CombatSystem_HPP
#define CombatSystem_HPP

#include <deque>
#include <functional>
#include "PlayerAndWeapons.hpp"
#include "hitbox.hpp"

class AudioManager;

struct CombatControls
{
    KeyboardKey up = KEY_UP;
    KeyboardKey down = KEY_DOWN;
    KeyboardKey left = KEY_LEFT;
    KeyboardKey right = KEY_RIGHT;

    KeyboardKey weaponAttack = KEY_U;
    KeyboardKey punch = KEY_I;
    KeyboardKey backward = KEY_O;
};

class MoveSetData
{
private:
    std::vector<Move*> AllMoves;

public:
    MoveSetData();
    MoveSetData(const MoveSetData&) = delete;
    MoveSetData& operator=(const MoveSetData&) = delete;

    MoveSetBase CharacterMoveSetDefault(AssetManager&, Vector2*);
    MoveSetWeapons NeonSwordRedMoves(AssetManager&, Vector2*, Vector2*, Vector2*);
    MoveSetWeapons PlasmaPiercerMoves(AssetManager&, Vector2*, Vector2*, Vector2*);

    ~MoveSetData();
};

class Combat
{
private:
    struct DirStep
    {
        int dir;        // 1 = Forward, 2 = Backward, 3 = Down, 4 = Up
        float time;
    };

    Player* P;

    int DepthSwapStart;
    int DepthSwapEnd;
    bool FlipX;
    float Rotation;

    int FrameCounterMove = 0;

    bool MoveEndOrReset;
    int FrameMoveEnd;

    CombatManager PlayerCombat{nullptr, nullptr, CombatMode::UnArmed};

    Vector2* PosPtr = &PlayerPosition;
    Vector2* OffSet1Ptr = &PlayerOffSet1;
    Vector2* OffSet2Ptr = &PlayerOffSet2;
    CombatControls Controls{};

    bool IsBackward = false;
    Vector2 DashVelocity = {8, 8};

    Hitbox PlayerHurtbox{0.0f, 0.0f, 115.0f, 200.0f, true};
    Hitbox PunchHitbox{0.0f, 0.0f, 55.0f, 45.0f, false};
    Hitbox SwordHitbox{0.0f, 0.0f, 130.0f, 55.0f, false};

    float PunchActiveTimer = 0.0f;
    bool PunchHitApplied = false;

    Move* LastSwordMove = nullptr;
    bool SwordHitApplied = false;

    std::deque<DirStep> DirBuffer;
    Move* BufferedNext = nullptr;
    int SpecialCount = 0;

    int ComboStep = 0;                  // 0: neutral, 1: N1, 2: N2, 3: Sp1, 4: N2_2, 5: Sp2, 6: N2_3 (ext), 7: Sp3 (final absoluto)
    float ChainWindowTimer = 0.0f;      // 0.8s tras normales, 1.0s tras especiales
    Weapon* LastSpecialWeapon = nullptr;
    bool UsedTwoWeaponExtension = false;
    bool AttackBufferedInCurrentMove = false;

    bool ComboFinisherTriggered = false;
    float ComboRecoveryTimer = 0.0f;
    float NormalChainCooldownTimer = 0.0f;

    bool IsShielding = false;
    float LastPunchPressTime = -10.0f;
    float LastBackwardPressTime = -10.0f;

    bool UltimateReady = false;
    float PreCastFreezeTimer = 0.0f;
    bool PendingUltimateStart = false;
    bool IsExecutingUltimate = false;
    bool UltimateHitConnected = false;
    float UltimateFreezeTimer = 0.0f;

    AudioManager* AudioPtr = nullptr;
    bool NeonBurstSfxPlayed = false;

public:
    Combat() = delete;
    Combat(const Combat&) = delete;
    Combat& operator=(const Combat&) = delete;

    Combat(Player*, int, int, bool, float, bool, int);

    void SetAudioManager(AudioManager* audio) { AudioPtr = audio; }

    void SetPositionPointers(Vector2* pos, Vector2* off1, Vector2* off2);
    void SetControls(const CombatControls& controls);

    void SetDepthSwapStart(int);
    void SetDepthSwapEnd(int);
    void SetMoveEnd(bool);
    void SetFrameMoveEnd(int);
    void SetFlipX(bool);
    void SetRotation(float);

    int GetDepthSwapStart() const;
    int GetDepthSwapEnd() const;
    bool GetMoveEnd() const;
    int GetFrameMoveEnd() const;
    bool GetFlipX() const;
    float GetRotation() const;
    bool GetSwordHitApplied() const;

    int GetFrameCounterMove() const;
    bool GetIsBackward() const;
    const CombatManager& GetCombatManager() const;

    const Hitbox& GetPlayerHurtbox() const;
    const Hitbox& GetPunchHitbox() const;
    const Hitbox& GetSwordHitbox() const;

    void ForceNeutralOnHitStun();
    void OnWeaponSwapped();
    void RenderStunnedPose();

    void UpdatePlayerHurtbox();
    void UpdatePlayerHitboxes(float dt, const Rectangle& targetHurtboxRect, const std::function<void(float, float)>& onDealDamage);

    void DrawPlayer(bool drawStunned);
    void UpdateMoveBasePlayer1();
    void UpdateMoveNSRPlayer1();

    bool IsComboFinisherActive() const { return ComboFinisherTriggered; }
    bool IsInComboRecovery() const { return ComboRecoveryTimer > 0.0f; }
    void ConsumeComboFinisher() { ComboFinisherTriggered = false; }

    bool IsShieldActive() const { return IsShielding; }
    void SetShieldActive(bool active) {
        IsShielding = active;
        if (active) {
            IsBackward = false;
            P->SetIsAttack(false);
        }
    }
    void TriggerDirectionalBackwardInShield(bool moveLeft, bool moveRight, bool moveUp, bool moveDown);
    void DrawShieldBubble(Color bubbleColor, float shieldRatio) const;

    void SetUltimateReady(bool ready) { UltimateReady = ready; }
    bool IsUltimateReady() const { return UltimateReady; }
    bool IsUltimatePreFreezeActive() const { return PreCastFreezeTimer > 0.0f; }
    bool IsUltimateExecuting() const { return IsExecutingUltimate; }
    bool ConsumeUltimateConnected() {
        bool hit = UltimateHitConnected;
        UltimateHitConnected = false;
        return hit;
    }
    void NotifyUltimateHitConnected() { UltimateHitConnected = true; }
};

#endif