#ifndef ENEMYAI_HPP
#define ENEMYAI_HPP

#include <raylib.h>
#include <functional>
#include "CombatSystem.hpp"
#include "PlayerAndWeapons.hpp"
#include "WeaponPickup.hpp"
#include "mtreenode.hpp"

using namespace Designar;

enum class Difficulty {
    EASY,
    MEDIUM,
    HARD
};

enum class AIAction {
    IDLE,
    APPROACH,
    SEEK_PICKUP,
    DASH_FORWARD,
    RETREAT,
    ATTACK_PUNCH,
    ATTACK_LIGHT,
    ATTACK_HEAVY,
    SPECIAL_1,
    SPECIAL_2,
    BLOCK
};

enum class NodeType {
    CONDITION,
    ACTION
};

struct DecisionKey {
    NodeType type;
    AIAction action;
    std::function<bool(Vector2 pos, Vector2 targetPos, bool isTargetAttacking, int atkCount, int comboStage)> condition;

    DecisionKey(AIAction act)
        : type(NodeType::ACTION), action(act), condition(nullptr) {}

    DecisionKey(std::function<bool(Vector2, Vector2, bool, int, int)> cond)
        : type(NodeType::CONDITION), action(AIAction::IDLE), condition(cond) {}
};

class EnemyAI {
private:
    Vector2 CPUPosition;
    Vector2 position;
    Vector2 lastTargetPos = { 0.0f, 0.0f };
    Vector2 CPUOffSet1;
    Vector2 CPUOffSet2;
    Vector2 speed;
    Vector2 size;
    Vector2 moveDir = { 0.0f, 0.0f };

    float health = 200.0f;
    float maxHealth = 200.0f;
    float damageMultiplier = 1.0f;

    AIAction currentAction = AIAction::IDLE;
    float attackRange = 70.0f;
    float alertRange = 600.0f;
    float swordPreferredRange = 145.0f;

    float reactionTimer = 0.0f;
    float reactionDelay = 0.25f;
    float actionDurationTimer = 0.0f;
    float normalComboCooldownTimer = 0.0f;

    // Estado de inventario de dos ranuras, temporizadores y pickup en el campo
    bool hasWeapon = false;
    float weaponTimer = 0.0f;
    float weapon1Timer = 0.0f;
    float weapon2Timer = 0.0f;
    int activeWeaponSlot = 1;
    bool hasActivePickup = false;
    Vector2 activePickupPos = { 0.0f, 0.0f };

    // Sistema de movimiento y animaciones (fuente única en Weapon*)
    MoveSetData moveSetData;
    MoveSetBase moveSet;
    Weapon swordWeaponObj;
    Weapon spearWeaponObj;
    Weapon* weapon1Ptr = nullptr;
    Weapon* weapon2Ptr = nullptr;
    Weapon* currentWeapon = nullptr;

    CombatManager cpuCombat{ nullptr, nullptr, CombatMode::UnArmed };
    float pickupSeekFactor = 1.0f;

    float hitStunTimer = 0.0f;
    float invulnTimer = 0.0f;
    float blinkAccum = 0.0f;
    bool drawVisible = true;
    float knockbackDirX = 0.0f;
    float knockbackTimer = 0.0f;
    float currentKnockbackSpeed = 1450.0f;
    bool lastHitWasPunch = false;

    // Estado del combo encadenable:
    // 0 = neutro, 1 = tras Punch, 2 = tras Thrust (Normal1), 3 = tras RotaryCut (Normal2)
    int comboStage = 0;
    int lastSpearThrustPhase = 0;
    unsigned int aliveMagic = 0;
    bool hasInitializedCombat = false;
    float weaponSwapCharges = 2.0f;
    const float maxWeaponSwapCharges = 2.0f;

    Hitbox attackHitbox{ 0.0f, 0.0f, 200.0f, 35.0f, false };
    bool attackHitApplied = false;
    AIAction lastAttackAction = AIAction::IDLE;

    int playerAttackCounter = 0;
    Difficulty currentDifficulty = Difficulty::MEDIUM;

    int depthSwapStart = 0;
    int depthSwapEnd = 0;
    float rotation = 0.0f;
    bool flipX = false;

    float shieldEnergy = 100.0f;
    const float maxShieldEnergy = 100.0f;
    float shieldCap = 100.0f;
    float shieldCapTimer = 0.0f;
    bool isShielding = false;
    float shieldRegenDelay = 0.0f;

    MTreeNode<DecisionKey>* decisionTreeRoot = nullptr;

    void ApplyDifficultyStats(Difficulty diff);
    void SyncActiveWeaponState();
    MTreeNode<DecisionKey>* BuildComboChainSubtree(MTreeNode<DecisionKey>* fallbackNeutralNode, int followUpChance, int specialChance);
    MTreeNode<DecisionKey>* BuildEasyTree();
    MTreeNode<DecisionKey>* BuildMediumTree();
    MTreeNode<DecisionKey>* BuildHardTree();
    MTreeNode<DecisionKey>* BuildDecisionTree(Difficulty diff);

    bool IsAttackAction(AIAction action) const;
    Move* GetMoveForAction(AIAction action) const;
    void SelectWeaponByDistance(float distanceToTarget, bool targetInHitStun);
    void ClampToScreen(int screenWidth, int screenHeight);
    void ConfigureWeaponVisuals(Move* mv);
    void ResetVisualOffsets();
    void RunMove(Move* targetMove, float dx, float dy);
    void FaceTarget(Vector2 targetPos);
    

public:
    EnemyAI(float startX, float startY, AssetManager& assets, Difficulty diff = Difficulty::MEDIUM);
    ~EnemyAI();

    void ResetMatch(float startX, float startY, Difficulty diff);
    void Update(Vector2 targetPos, bool isTargetAttacking, int screenWidth, int screenHeight,
                bool hasPickupActive = false, Vector2 pickupPos = { 0.0f, 0.0f });
    AIAction EvaluateTree(Vector2 targetPos, bool isTargetAttacking,
                          bool hasPickupActive = false, Vector2 pickupPos = { 0.0f, 0.0f });
    void ExecuteAction(AIAction action, Vector2 targetPos, float dt, int screenWidth, int screenHeight);
    void ResetRound(float startX, float startY);

    void TakeDamage(float amount);
    bool IsDead() const { return health <= 0.0f; }
    void UpdateAttackHitbox(Vector2 targetCenter);

    Vector2 GetPosition() const { return position; }
    float GetHealth() const { return health; }
    float GetMaxHealth() const { return maxHealth; }
    float GetDamageMultiplier() const { return damageMultiplier; }
    AIAction GetCurrentAction() const { return currentAction; }
    Difficulty GetDifficulty() const { return currentDifficulty; }
    int GetComboStage() const { return comboStage; }
    bool GetFlipX() const { return flipX; }
    Move* GetCurrentMove() const { return cpuCombat.GetCurrentMove(); }
    int GetCurrentFrame1() const { return cpuCombat.GetAnimState().CurrentFrame1; }
    Weapon* GetCurrentWeapon() const { return hasWeapon ? currentWeapon : nullptr; }
    Weapon* GetWeapon1() const { return (weapon1Ptr != nullptr && weapon1Timer > 0.0f) ? weapon1Ptr : nullptr; }
    Weapon* GetWeapon2() const { return (weapon2Ptr != nullptr && weapon2Timer > 0.0f) ? weapon2Ptr : nullptr; }
    float GetWeapon1Timer() const { return weapon1Timer; }
    float GetWeapon2Timer() const { return weapon2Timer; }
    int GetActiveWeaponSlot() const { return activeWeaponSlot; }
    bool HasFullInventory() const {
        return (weapon1Ptr != nullptr && weapon1Timer > 0.0f) &&
               (weapon2Ptr != nullptr && weapon2Timer > 0.0f);
    }
    void DrawEnemy() const;

    void EquipWeapon(PickupType pickedType, float duration = 15.0f);
    void EquipWeapon(float duration = 15.0f);
    void UnequipWeapon();
    bool HasWeapon() const { return hasWeapon; }
    float GetWeaponTimer() const { return weaponTimer; }

    bool IsUsingPunch() const { return cpuCombat.GetCurrentMove() == moveSet.Punch; }
    bool IsUsingThrust() const {
        Move* m = cpuCombat.GetCurrentMove();
        if (m == nullptr) return false;
        MoveSetWeapons s = swordWeaponObj.GetMoveSet();
        MoveSetWeapons p = spearWeaponObj.GetMoveSet();
        return m == s.Normal1 || m == p.Normal1;
    }
    bool IsUsingRotaryCut() const {
        Move* m = cpuCombat.GetCurrentMove();
        if (m == nullptr) return false;
        MoveSetWeapons s = swordWeaponObj.GetMoveSet();
        MoveSetWeapons p = spearWeaponObj.GetMoveSet();
        return m == s.Normal2 || m == p.Normal2;
    }
    bool IsUsingCrimsonOrbit() const {
        Move* m = cpuCombat.GetCurrentMove();
        if (m == nullptr) return false;
        MoveSetWeapons s = swordWeaponObj.GetMoveSet();
        MoveSetWeapons p = spearWeaponObj.GetMoveSet();
        return m == s.Special1 || m == p.Special1;
    }
    bool IsUsingNeonBurst() const {
        Move* m = cpuCombat.GetCurrentMove();
        if (m == nullptr) return false;
        MoveSetWeapons s = swordWeaponObj.GetMoveSet();
        MoveSetWeapons p = spearWeaponObj.GetMoveSet();
        return m == s.Special2 || m == p.Special2;
    }
    bool TryApplyAttackHit(const Rectangle& playerHurtboxRect, int& outDamage, float& outEnergyGain);
    void ApplyHitFrom(float attackerCenterX, float amount, float stunDuration = 1.0f);
    bool IsStunned() const { return hitStunTimer > 0.0f; }
    bool IsInvulnerable() const { return invulnTimer > 0.0f; }
    void ApplyHitFrom(float attackerCenterX, float amount, bool isPunchHit, float stunDuration = 0.5f);

    const Hitbox& GetAttackHitbox() const { return attackHitbox; }
    void DrawAttackHitbox(Color color = ORANGE) const { attackHitbox.Draw(color); }

    float GetWeaponSwapCharges() const;
    float GetMaxWeaponSwapCharges() const;
    void AddSwapChargeFromDamage(float energyGain);
    bool TrySwapWeaponSlot(bool targetIsInHitStun);

    float GetShieldEnergy() const { return shieldEnergy; }
    float GetMaxShieldEnergy() const { return maxShieldEnergy; }
    float GetShieldCap() const { return shieldCap; }
    float GetShieldCapTimer() const { return shieldCapTimer; }
    bool IsShielding() const { return isShielding; }
    bool TryComboEscapeBehind(Vector2 targetPos, int screenWidth, int screenHeight);
};

#endif