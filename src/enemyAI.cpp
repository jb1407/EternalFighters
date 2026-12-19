#include "enemyAI.hpp"
#include <cmath>
#include <cstdlib>

namespace {
constexpr bool kForceApproachOnly = false;
constexpr unsigned int kAliveMagic = 0x5A17C0DEu;

float DistanceBetween(Vector2 a, Vector2 b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    return std::sqrt(dx * dx + dy * dy);
}

bool IsWithinAttackRange(Vector2 pos, Vector2 targetPos, float atkRange) {
    return DistanceBetween(pos, targetPos) <= atkRange;
}

bool IsValidMove(Move* mv) {
    if (mv == nullptr) return false;
    Animation* anim1 = mv->GetAnimation1();
    if (anim1 == nullptr || anim1->totalFrames <= 0) return false;
    return true;
}
} // namespace

EnemyAI::EnemyAI(float startX, float startY, AssetManager& assets, Difficulty diff)
    : CPUPosition{ startX, startY },
      position{ startX, startY },
      lastTargetPos{ startX, startY },
      CPUOffSet1{ startX, startY },
      CPUOffSet2{ startX, startY },
      moveSet(moveSetData.CharacterMoveSetDefault(assets, &CPUPosition)),
      swordWeaponObj("NeonSwordRed", moveSetData.NeonSwordRedMoves(assets, &CPUPosition, &CPUOffSet1, &CPUOffSet2), 0, true),
      spearWeaponObj("PlasmaPiercer", moveSetData.PlasmaPiercerMoves(assets, &CPUPosition, &CPUOffSet1, &CPUOffSet2), 0, true),
      weapon1Ptr(nullptr),
      weapon2Ptr(nullptr),
      currentWeapon(nullptr) {
    aliveMagic = kAliveMagic;
    size = { 115.0f, 200.0f };
    ApplyDifficultyStats(diff);

    currentAction = AIAction::IDLE;
    comboStage = 0;
    lastSpearThrustPhase = 0;
    playerAttackCounter = 0;
    reactionTimer = 0.0f;
    actionDurationTimer = 0.0f;
    moveDir = { 0.0f, 0.0f };
    hasWeapon = false;
    weaponTimer = 0.0f;
    weapon1Timer = 0.0f;
    weapon2Timer = 0.0f;
    activeWeaponSlot = 1;
    hasActivePickup = false;
    activePickupPos = { 0.0f, 0.0f };

    if (IsValidMove(moveSet.Standing)) {
        cpuCombat.SetCurrentMove(moveSet.Standing);
        hasInitializedCombat = true;
    } else {
        hasInitializedCombat = false;
    }

    decisionTreeRoot = BuildDecisionTree(currentDifficulty);
}

EnemyAI::~EnemyAI() {
    aliveMagic = 0;
    hasInitializedCombat = false;
    weapon1Ptr = nullptr;
    weapon2Ptr = nullptr;
    currentWeapon = nullptr;
    MTreeNode<DecisionKey>::destroy_tree(decisionTreeRoot);
    decisionTreeRoot = nullptr;
}

void EnemyAI::ApplyDifficultyStats(Difficulty diff) {
    currentDifficulty = diff;
    health = 200.0f;
    maxHealth = 200.0f;
    damageMultiplier = 1.0f;

    switch (currentDifficulty) {
        case Difficulty::EASY:
            speed = { 5.5f, 5.5f };
            reactionDelay = 0.35f;
            attackRange = 140.0f;
            alertRange = 300.0f;
            swordPreferredRange = 125.0f;
            damageMultiplier = 1.0f;
            pickupSeekFactor = 1.0f;
            break;

        case Difficulty::MEDIUM:
            speed = { 6.5f, 6.5f };
            reactionDelay = 0.25f;
            attackRange = 165.0f;
            alertRange = 450.0f;
            swordPreferredRange = 145.0f;
            damageMultiplier = 1.00f;
            pickupSeekFactor = 1.30f;
            break;

        case Difficulty::HARD:
            speed = { 8.0f, 8.0f };
            reactionDelay = 0.15f;
            attackRange = 190.0f;
            alertRange = 600.0f;
            swordPreferredRange = 165.0f;
            damageMultiplier = 1.0f;
            pickupSeekFactor = 1.75f;
            break;
    }
}

void EnemyAI::ResetMatch(float startX, float startY, Difficulty diff) {
    if (aliveMagic != kAliveMagic) return;

    CPUPosition = { startX, startY };
    position = CPUPosition;
    lastTargetPos = CPUPosition;
    CPUOffSet1 = CPUPosition;
    CPUOffSet2 = CPUPosition;
    moveDir = { 0.0f, 0.0f };

    ApplyDifficultyStats(diff);

    currentAction = AIAction::IDLE;
    reactionTimer = 0.0f;
    actionDurationTimer = 0.0f;

    hasWeapon = false;
    weaponTimer = 0.0f;
    weapon1Timer = 0.0f;
    weapon2Timer = 0.0f;
    activeWeaponSlot = 1;
    weapon1Ptr = nullptr;
    weapon2Ptr = nullptr;
    currentWeapon = nullptr;
    hasActivePickup = false;
    activePickupPos = { 0.0f, 0.0f };

    hitStunTimer = 0.0f;
    invulnTimer = 0.0f;
    blinkAccum = 0.0f;
    drawVisible = true;
    knockbackDirX = 0.0f;
    knockbackTimer = 0.0f;
    currentKnockbackSpeed = 1450.0f;
    lastHitWasPunch = false;

    comboStage = 0;
    lastSpearThrustPhase = 0;
    attackHitApplied = false;
    lastAttackAction = AIAction::IDLE;
    attackHitbox.SetActive(false);
    playerAttackCounter = 0;

    depthSwapStart = 0;
    depthSwapEnd = 0;
    rotation = 0.0f;
    flipX = false;

    shieldEnergy = maxShieldEnergy;
    shieldCap = maxShieldEnergy;
    shieldCapTimer = 0.0f;
    isShielding = false;
    shieldRegenDelay = 0.0f;

    if (IsValidMove(moveSet.Standing)) {
        cpuCombat.SetCurrentMove(moveSet.Standing);
        cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, true);
        hasInitializedCombat = true;
    }
}

void EnemyAI::SyncActiveWeaponState() {
    if (activeWeaponSlot == 2 && weapon2Ptr != nullptr && weapon2Timer > 0.0f) {
        currentWeapon = weapon2Ptr;
        hasWeapon = true;
        weaponTimer = weapon2Timer;
        return;
    }

    if (weapon1Ptr != nullptr && weapon1Timer > 0.0f) {
        activeWeaponSlot = 1;
        currentWeapon = weapon1Ptr;
        hasWeapon = true;
        weaponTimer = weapon1Timer;
        return;
    }

    if (weapon2Ptr != nullptr && weapon2Timer > 0.0f) {
        activeWeaponSlot = 2;
        currentWeapon = weapon2Ptr;
        hasWeapon = true;
        weaponTimer = weapon2Timer;
        return;
    }

    activeWeaponSlot = 1;
    currentWeapon = nullptr;
    hasWeapon = false;
    weaponTimer = 0.0f;
}

bool EnemyAI::IsAttackAction(AIAction action) const {
    return action == AIAction::ATTACK_PUNCH ||
           action == AIAction::ATTACK_LIGHT ||
           action == AIAction::ATTACK_HEAVY ||
           action == AIAction::SPECIAL_1 ||
           action == AIAction::SPECIAL_2;
}

Move* EnemyAI::GetMoveForAction(AIAction action) const {
    if (action == AIAction::ATTACK_PUNCH) {
        return IsValidMove(moveSet.Punch) ? moveSet.Punch : nullptr;
    }
    if (!hasWeapon || currentWeapon == nullptr) {
        return nullptr;
    }

    MoveSetWeapons activeSet = currentWeapon->GetMoveSet();
    Move* candidate = nullptr;
    switch (action) {
        case AIAction::ATTACK_LIGHT: candidate = activeSet.Normal1;  break;
        case AIAction::ATTACK_HEAVY: candidate = activeSet.Normal2;  break;
        case AIAction::SPECIAL_1:    candidate = activeSet.Special1; break;
        case AIAction::SPECIAL_2:    candidate = activeSet.Special2; break;
        default:                     candidate = nullptr;            break;
    }
    return IsValidMove(candidate) ? candidate : nullptr;
}

void EnemyAI::SelectWeaponByDistance(float distanceToTarget, bool targetInHitStun) {
   SyncActiveWeaponState();
    if (!hasWeapon) {
        currentWeapon = nullptr;
        return;
    }

    const bool w1Valid = (weapon1Ptr != nullptr && weapon1Timer > 0.0f && IsValidMove(weapon1Ptr->GetMoveSet().Normal1));
    const bool w2Valid = (weapon2Ptr != nullptr && weapon2Timer > 0.0f && IsValidMove(weapon2Ptr->GetMoveSet().Normal1));

    if (w1Valid && w2Valid) {
        const bool w1IsSpear = (weapon1Ptr == &spearWeaponObj);
        const bool w2IsSpear = (weapon2Ptr == &spearWeaponObj);

        if (w1IsSpear != w2IsSpear) {
            Weapon* spearSlotPtr = w1IsSpear ? weapon1Ptr : weapon2Ptr;
            Weapon* swordSlotPtr = w1IsSpear ? weapon2Ptr : weapon1Ptr;
            Weapon* chosen = (distanceToTarget > swordPreferredRange) ? spearSlotPtr : swordSlotPtr;

            int desiredSlot = (chosen == weapon2Ptr) ? 2 : 1;
            if (desiredSlot != activeWeaponSlot) {
                // Solo consume 1 espacio si el rival está en hitstun (en medio del combo)
                if (targetInHitStun) {
                    if (weaponSwapCharges < 1.0f) {
                        desiredSlot = activeWeaponSlot; // No alcanza para cambiar en combo
                    } else {
                        weaponSwapCharges -= 1.0f;
                        if (weaponSwapCharges < 0.0f) weaponSwapCharges = 0.0f;
                    }
                }
                activeWeaponSlot = desiredSlot;
            }

            if (activeWeaponSlot == 2) {
                currentWeapon = weapon2Ptr;
                weaponTimer = weapon2Timer;
            } else {
                currentWeapon = weapon1Ptr;
                weaponTimer = weapon1Timer;
            }
            return;
        }
    }

    if (activeWeaponSlot == 2 && w2Valid) {
        currentWeapon = weapon2Ptr;
        weaponTimer = weapon2Timer;
    } else if (w1Valid) {
        activeWeaponSlot = 1;
        currentWeapon = weapon1Ptr;
        weaponTimer = weapon1Timer;
    } else if (w2Valid) {
        activeWeaponSlot = 2;
        currentWeapon = weapon2Ptr;
        weaponTimer = weapon2Timer;
    } else {
        currentWeapon = nullptr;
    }
}

MTreeNode<DecisionKey>* EnemyAI::BuildDecisionTree(Difficulty diff) {
    switch (diff) {
        case Difficulty::EASY:   return BuildEasyTree();
        case Difficulty::MEDIUM: return BuildMediumTree();
        case Difficulty::HARD:   return BuildHardTree();
    }
    return BuildMediumTree();
}

// Subárbol común de encadenamiento:
// comboStage == 1 (tras Punch):    probabilidad de seguir con Thrust o cortar (IDLE)
// comboStage == 2 (tras Thrust):   probabilidad de seguir con RotaryCut o cortar (IDLE)
// comboStage == 3 (tras RotaryCut): probabilidad de rematar con Special1/Special2 o cortar (IDLE)
MTreeNode<DecisionKey>* EnemyAI::BuildComboChainSubtree(
    MTreeNode<DecisionKey>* fallbackNeutralNode,
    int followUpChance,
    int specialChance
) {
    auto* leafStopAfterPunch  = new MTreeNode<DecisionKey>(DecisionKey(AIAction::IDLE));
    auto* leafChainThrust     = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_LIGHT));

    auto* leafStopAfterThrust = new MTreeNode<DecisionKey>(DecisionKey(AIAction::IDLE));
    auto* leafChainRotary     = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_HEAVY));

    auto* leafStopAfterRotary = new MTreeNode<DecisionKey>(DecisionKey(AIAction::IDLE));
    auto* leafSpecial1        = new MTreeNode<DecisionKey>(DecisionKey(AIAction::SPECIAL_1));
    auto* leafSpecial2        = new MTreeNode<DecisionKey>(DecisionKey(AIAction::SPECIAL_2));

    const float atkRange = attackRange;

    // 1. Elección entre CrimsonOrbit (50%) y NeonBurst (50%) al rematar
    auto* nodePickSpecial = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 50;
        }
    ));
    nodePickSpecial->append_child(leafSpecial1);
    leafSpecial1->add_right_sibling(leafSpecial2);

    // 2. Tras RotaryCut (stage 3): margen de rango amplio y buena chance de rematar con especial
    auto* nodeRotaryFollowUp = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange, specialChance](Vector2 pos, Vector2 pPos, bool, int, int) {
            return IsWithinAttackRange(pos, pPos, atkRange * 1.45f) && ((std::rand() % 100) < specialChance);
        }
    ));
    nodeRotaryFollowUp->append_child(nodePickSpecial);
    nodePickSpecial->add_right_sibling(leafStopAfterRotary);

    // 3. Tras Thrust (stage 2): ¿encadena a RotaryCut o termina el combo?
    auto* nodeThrustFollowUp = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange, followUpChance](Vector2 pos, Vector2 pPos, bool, int, int) {
            return IsWithinAttackRange(pos, pPos, atkRange * 1.25f) && ((std::rand() % 100) < followUpChance);
        }
    ));
    nodeThrustFollowUp->append_child(leafChainRotary);
    leafChainRotary->add_right_sibling(leafStopAfterThrust);

    // 4. Tras Punch (stage 1): ¿encadena a Thrust o termina el combo?
    int punchToThrustChance = followUpChance / 2;
    auto* nodePunchFollowUp = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange, punchToThrustChance](Vector2 pos, Vector2 pPos, bool, int, int) {
            return IsWithinAttackRange(pos, pPos, atkRange * 1.10f) && ((std::rand() % 100) < punchToThrustChance);
        }
    ));
    nodePunchFollowUp->append_child(leafChainThrust);
    leafChainThrust->add_right_sibling(leafStopAfterPunch);

    // Enrutador por etapa del combo
    auto* nodeStage3 = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int stage) { return stage == 3; }
    ));
    nodeStage3->append_child(nodeRotaryFollowUp);
    nodeRotaryFollowUp->add_right_sibling(fallbackNeutralNode);

    auto* nodeStage2 = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int stage) { return stage == 2; }
    ));
    nodeStage2->append_child(nodeThrustFollowUp);
    nodeThrustFollowUp->add_right_sibling(nodeStage3);

    auto* nodeStage1 = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int stage) { return stage == 1; }
    ));
    nodeStage1->append_child(nodePunchFollowUp);
    nodePunchFollowUp->add_right_sibling(nodeStage2);

    return nodeStage1;
}

MTreeNode<DecisionKey>* EnemyAI::BuildEasyTree() {
    auto* leafStartPunch  = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_PUNCH));
    auto* leafStartThrust = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_LIGHT));
    auto* leafIdle        = new MTreeNode<DecisionKey>(DecisionKey(AIAction::IDLE));
    auto* leafApproach    = new MTreeNode<DecisionKey>(DecisionKey(AIAction::APPROACH));

    const float atkRange = attackRange;

    // Inicio de ataque desde neutro: 40% Puño, 60% Estocada base (Thrust)
    auto* nodeStarterAttack = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 40;
        }
    ));
    nodeStarterAttack->append_child(leafStartPunch);
    leafStartPunch->add_right_sibling(leafStartThrust);

    // Dentro del rango: 65% inicia cadena, 35% IDLE
    auto* nodeCloseAttackChance = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 65;
        }
    ));
    nodeCloseAttackChance->append_child(nodeStarterAttack);
    nodeStarterAttack->add_right_sibling(leafIdle);

    // Fuera del rango: APPROACH
    auto* nodeCheckRange = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange](Vector2 pos, Vector2 pPos, bool, int, int) {
            return IsWithinAttackRange(pos, pPos, atkRange);
        }
    ));
    nodeCheckRange->append_child(nodeCloseAttackChance);
    nodeCloseAttackChance->add_right_sibling(leafApproach);

    // En EASY: baja probabilidad de encadenar (35%) y baja de especial (20%)
    return BuildComboChainSubtree(nodeCheckRange, 35, 20);
}

MTreeNode<DecisionKey>* EnemyAI::BuildMediumTree() {
    auto* leafRetreatClose    = new MTreeNode<DecisionKey>(DecisionKey(AIAction::RETREAT));
    auto* leafRetreatPressure = new MTreeNode<DecisionKey>(DecisionKey(AIAction::RETREAT));
    auto* leafStartPunch      = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_PUNCH));
    auto* leafStartThrust     = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_LIGHT));
    auto* leafDashForward     = new MTreeNode<DecisionKey>(DecisionKey(AIAction::DASH_FORWARD));
    auto* leafApproach        = new MTreeNode<DecisionKey>(DecisionKey(AIAction::APPROACH));

    const float atkRange = attackRange;

    // Inicio de ataque desde neutro: 30% Puño, 70% Estocada base (Thrust)
    auto* nodeStarterAttack = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 30;
        }
    ));
    nodeStarterAttack->append_child(leafStartPunch);
    leafStartPunch->add_right_sibling(leafStartThrust);

    // A corta distancia: 40% retrocede para dar aire, 60% inicia ataque
    auto* nodeCloseMix = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 40;
        }
    ));
    nodeCloseMix->append_child(leafRetreatClose);
    leafRetreatClose->add_right_sibling(nodeStarterAttack);

    // A mayor distancia: APPROACH (45%) - DASH_FORWARD (55%)
    auto* nodeFarMovement = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 55;
        }
    ));
    nodeFarMovement->append_child(leafDashForward);
    leafDashForward->add_right_sibling(leafApproach);

    // Rango cercano táctico
    auto* nodeCloseRange = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange](Vector2 pos, Vector2 pPos, bool, int, int) {
            float closeLimit = (atkRange > 150.0f) ? atkRange : 150.0f;
            return DistanceBetween(pos, pPos) <= closeLimit;
        }
    ));
    nodeCloseRange->append_child(nodeCloseMix);
    nodeCloseMix->add_right_sibling(nodeFarMovement);

    // Retroceso solo si encadenas varios ataques seguidos (atkCount >= 6)
    auto* nodeCheckPressure = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int atkCount, int) {
            return atkCount >= 6;
        }
    ));
    nodeCheckPressure->append_child(leafRetreatPressure);
    leafRetreatPressure->add_right_sibling(nodeCloseRange);

    // En MEDIUM: 65% encadena a RotaryCut, 50% remata con especial
    return BuildComboChainSubtree(nodeCheckPressure, 65, 50);
}

MTreeNode<DecisionKey>* EnemyAI::BuildHardTree() {
    auto* leafBlock         = new MTreeNode<DecisionKey>(DecisionKey(AIAction::BLOCK));
    auto* leafRetreat       = new MTreeNode<DecisionKey>(DecisionKey(AIAction::RETREAT));
    auto* leafRetreatGlobal = new MTreeNode<DecisionKey>(DecisionKey(AIAction::RETREAT));
    auto* leafStartPunch    = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_PUNCH));
    auto* leafStartThrust   = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_LIGHT));
    auto* leafDashForward   = new MTreeNode<DecisionKey>(DecisionKey(AIAction::DASH_FORWARD));
    auto* leafApproach      = new MTreeNode<DecisionKey>(DecisionKey(AIAction::APPROACH));

    const float atkRange = attackRange;

    // Inicio de ataque desde neutro: 20% Puño rápido, 80% Estocada base (Thrust)
    auto* nodeStarterAttack = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 20;
        }
    ));
    nodeStarterAttack->append_child(leafStartPunch);
    leafStartPunch->add_right_sibling(leafStartThrust);

    // Probabilidad táctica a corta distancia: solo 10% RETREAT, 90% inicia ataque
    auto* nodeTacticalMix = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 10;
        }
    ));
    nodeTacticalMix->append_child(leafRetreat);
    leafRetreat->add_right_sibling(nodeStarterAttack);

    // Persecución: 70% DASH_FORWARD, 30% APPROACH
    auto* nodeFarAggression = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 70;
        }
    ));
    nodeFarAggression->append_child(leafDashForward);
    leafDashForward->add_right_sibling(leafApproach);

    // Rango táctico cercano (<= atkRange)
    auto* nodeCloseRange = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange](Vector2 pos, Vector2 pPos, bool, int, int) {
            return DistanceBetween(pos, pPos) <= atkRange;
        }
    ));
    nodeCloseRange->append_child(nodeTacticalMix);
    nodeTacticalMix->add_right_sibling(nodeFarAggression);

    // Presión por ataques sostenidos del jugador (atkCount >= 5)
    auto* nodeCheckRetreat = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int atkCount, int) {
            return atkCount >= 5;
        }
    ));
    nodeCheckRetreat->append_child(leafRetreatGlobal);
    leafRetreatGlobal->add_right_sibling(nodeCloseRange);

    // Bloqueo defensivo solo si el jugador ataca muy cerca y con probabilidad moderada (35%)
    auto* nodeCheckBlock = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange](Vector2 pos, Vector2 pPos, bool attacking, int, int) {
            return attacking && DistanceBetween(pos, pPos) <= (atkRange * 0.85f) && ((std::rand() % 100) < 35);
        }
    ));
    nodeCheckBlock->append_child(leafBlock);
    leafBlock->add_right_sibling(nodeCheckRetreat);

    // En HARD: 80% encadena a RotaryCut, 65% remata con CrimsonOrbit / NeonBurst
    return BuildComboChainSubtree(nodeCheckBlock, 80, 65);
}

AIAction EnemyAI::EvaluateTree(Vector2 targetPos, bool isTargetAttacking,
                               bool hasPickupActive, Vector2 pickupPos) {
    if (aliveMagic != kAliveMagic) {
        return AIAction::IDLE;
    }

    hasActivePickup = hasPickupActive;
    activePickupPos = pickupPos;

    if (isTargetAttacking) {
        playerAttackCounter++;
    } else {
        if (playerAttackCounter > 0) {
            playerAttackCounter--;
        }
    }

    Vector2 currentPos = {
        CPUPosition.x + size.x * 0.5f,
        CPUPosition.y + size.y * 0.5f
    };

    // Si tiene al menos una ranura libre y hay pickup activo, evalúa si conviene ir a buscarlo
    if (!HasFullInventory() && hasActivePickup && comboStage == 0) {
        float distToPickup = DistanceBetween(currentPos, activePickupPos);
        float distToPlayer = DistanceBetween(currentPos, targetPos);
        float seekFactor = hasWeapon ? (pickupSeekFactor * 0.65f) : pickupSeekFactor;
        if (distToPickup <= distToPlayer * seekFactor) {
            return AIAction::SEEK_PICKUP;
        }
    }

    if (kForceApproachOnly) {
        return IsValidMove(moveSet.Walk) ? AIAction::APPROACH : AIAction::IDLE;
    }

    if (decisionTreeRoot == nullptr) {
        return AIAction::IDLE;
    }

    MTreeNode<DecisionKey>* current = decisionTreeRoot;

    while (current != nullptr) {
        const DecisionKey& key = current->get_key();

        if (key.type == NodeType::ACTION) {
            return key.action;
        }

        MTreeNode<DecisionKey>* trueBranch = current->get_first_child();
        MTreeNode<DecisionKey>* falseBranch = (trueBranch != nullptr) ? trueBranch->get_right_sibling() : nullptr;

        bool condResult = key.condition
            ? key.condition(currentPos, targetPos, isTargetAttacking, playerAttackCounter, comboStage)
            : false;

        if (condResult) {
            current = trueBranch;
        } else {
            current = (falseBranch != nullptr) ? falseBranch : trueBranch;
        }
    }

    return AIAction::IDLE;
}

void EnemyAI::ApplyHitFrom(float attackerCenterX, float amount, float stunDuration) {
    if (aliveMagic != kAliveMagic || invulnTimer > 0.0f) return;

    TakeDamage(amount);
    float myCenterX = CPUPosition.x + size.x * 0.5f;
    knockbackDirX = (attackerCenterX <= myCenterX) ? 1.0f : -1.0f;
    lastHitWasPunch = (amount <= 1.0f);
    currentKnockbackSpeed = lastHitWasPunch ? 1350.0f : 2200.0f;
    hitStunTimer = stunDuration;
    invulnTimer = 0.0f;
    knockbackTimer = 0.0f;
    blinkAccum = 0.0f;
    drawVisible = true;
    currentAction = AIAction::IDLE;
    comboStage = 0;
    lastSpearThrustPhase = 0;
    attackHitApplied = false;
    attackHitbox.SetActive(false);
    ResetVisualOffsets();
}

void EnemyAI::ApplyHitFrom(float attackerCenterX, float amount, bool isPunchHit, float stunDuration) {
    if (aliveMagic != kAliveMagic || invulnTimer > 0.0f) return;

    TakeDamage(amount);
    float myCenterX = CPUPosition.x + size.x * 0.5f;
    knockbackDirX = (attackerCenterX <= myCenterX) ? 1.0f : -1.0f;
    lastHitWasPunch = isPunchHit;
    currentKnockbackSpeed = isPunchHit ? 1350.0f : 2200.0f;

    currentAction = AIAction::IDLE;
    comboStage = 0;
    lastSpearThrustPhase = 0;
    attackHitApplied = false;
    attackHitbox.SetActive(false);
    ResetVisualOffsets();

    if (isPunchHit) {
        hitStunTimer = 0.0f;
        knockbackTimer = 0.15f;
        invulnTimer = 1.0f;
        blinkAccum = 0.0f;
        drawVisible = true;
    } else {
        if (hitStunTimer <= 0.0f) {
            hitStunTimer = stunDuration;
        }
        invulnTimer = 0.0f;
        knockbackTimer = 0.0f;
        blinkAccum = 0.0f;
        drawVisible = true;
    }
}

void EnemyAI::Update(Vector2 targetPos, bool isTargetAttacking, int screenWidth, int screenHeight,
                     bool hasPickupActive, Vector2 pickupPos) {
    if (aliveMagic != kAliveMagic || !hasInitializedCombat) {
        return;
    }

    float dt = GetFrameTime();
    lastTargetPos = targetPos;
    hasActivePickup = hasPickupActive;
    activePickupPos = pickupPos;

    // Actualización de tope recortado (15s) y recarga lenta del escudo de 3 segmentos
    if (shieldCapTimer > 0.0f) {
        shieldCapTimer -= dt;
        if (shieldCapTimer < 0.0f) shieldCapTimer = 0.0f;
    } else if (shieldCap < maxShieldEnergy) {
        shieldCap = std::min(maxShieldEnergy, shieldCap + 12.0f * dt);
    }

    if (isShielding) {
        shieldEnergy -= 4.5f * dt;
        shieldRegenDelay = 1.2f;
        if (shieldEnergy <= 0.0f) {
            shieldEnergy = 0.0f;
            isShielding = false;
            hitStunTimer = 3.0f; // Rotura de escudo: stun de 3 segundos
            shieldRegenDelay = 2.0f;
        }
    } else if (shieldRegenDelay > 0.0f) {
        shieldRegenDelay -= dt;
        if (shieldRegenDelay < 0.0f) shieldRegenDelay = 0.0f;
    } else if (hitStunTimer <= 0.0f && shieldEnergy < shieldCap) {
        shieldEnergy = std::min(shieldCap, shieldEnergy + 7.5f * dt);
    }

    if (normalComboCooldownTimer > 0.0f) {
        normalComboCooldownTimer -= dt;
        if (normalComboCooldownTimer < 0.0f) normalComboCooldownTimer = 0.0f;
    }

    bool slotExpired = false;
    if (weapon1Ptr != nullptr && weapon1Timer > 0.0f) {
        weapon1Timer -= dt;
        if (weapon1Timer <= 0.0f) {
            weapon1Timer = 0.0f;
            weapon1Ptr = nullptr;
            slotExpired = true;
        }
    }
    if (weapon2Ptr != nullptr && weapon2Timer > 0.0f) {
        weapon2Timer -= dt;
        if (weapon2Timer <= 0.0f) {
            weapon2Timer = 0.0f;
            weapon2Ptr = nullptr;
            slotExpired = true;
        }
    }

    SyncActiveWeaponState();
    if (!hasWeapon && slotExpired) {
        UnequipWeapon();
    }

    if (invulnTimer > 0.0f) {
        invulnTimer -= dt;
        if (invulnTimer < 0.0f) invulnTimer = 0.0f;
        blinkAccum += dt;
        if (blinkAccum >= 0.07f) {
            blinkAccum = 0.0f;
            drawVisible = !drawVisible;
        }
    } else if (hitStunTimer <= 0.0f) {
        blinkAccum = 0.0f;
        drawVisible = true;
    }

    if (hitStunTimer > 0.0f) {
        // Si está recibiendo un combo y tiene al menos 1/3 de escudo, puede usar el "cambiazo" para escapar detrás
        if (shieldEnergy >= (maxShieldEnergy / 3.0f) && (std::rand() % 100) < 6) {
            TryComboEscapeBehind(targetPos, screenWidth, screenHeight);
        }

        if (hitStunTimer > 0.0f) {
            hitStunTimer -= dt;
            drawVisible = true;
            if (hitStunTimer <= 0.0f) {
                hitStunTimer = 0.0f;
                knockbackTimer = lastHitWasPunch ? 0.15f : 0.24f;
                invulnTimer = 1.0f;
                blinkAccum = 0.0f;
                drawVisible = false;
            } else {
                currentAction = AIAction::IDLE;
                attackHitbox.SetActive(false);
                RunMove(moveSet.Standing, 0.0f, 0.0f);
                return;
            }
        }
    }

    if (knockbackTimer > 0.0f) {
        knockbackTimer -= dt;
        if (knockbackTimer < 0.0f) knockbackTimer = 0.0f;
        CPUPosition.x += knockbackDirX * currentKnockbackSpeed * dt;
        position = CPUPosition;
        ClampToScreen(screenWidth, screenHeight);
        currentAction = AIAction::IDLE;
        attackHitbox.SetActive(false);
        RunMove(moveSet.Standing, 0.0f, 0.0f);
        return;
    }

    reactionTimer += dt;
    if (actionDurationTimer > 0.0f) {
        actionDurationTimer -= dt;
    }

    if (currentAction == AIAction::SEEK_PICKUP && !hasActivePickup) {
        currentAction = AIAction::IDLE;
        actionDurationTimer = 0.0f;
    }

    const bool isSpearEquipped = hasWeapon && currentWeapon != nullptr &&
                                 ((currentWeapon == &spearWeaponObj) || (currentWeapon->GetWeaponName() == "PlasmaPiercer"));

    bool readyToChainOrFinishAttack = false;
    if (IsAttackAction(currentAction)) {
        Move* activeMove = GetMoveForAction(currentAction);
        if (IsValidMove(activeMove)) {
            int totalFrames = activeMove->GetAnimation1()->totalFrames;
            int currentFrame = cpuCombat.GetAnimState().CurrentFrame1;
            int cancelPercent = isSpearEquipped ? 95 : 75;
            int cancelFrame = (totalFrames * cancelPercent) / 100;
            bool reachedEnd = (currentFrame >= totalFrames - 1);
            bool pastCancel = (currentFrame >= cancelFrame) && (!isSpearEquipped || actionDurationTimer <= 0.0f);

            if (reachedEnd || pastCancel) {
                readyToChainOrFinishAttack = true;
            }
        } else {
            readyToChainOrFinishAttack = true;
        }
    }

    bool canDecideNeutral = (!IsAttackAction(currentAction) && reactionTimer >= reactionDelay && actionDurationTimer <= 0.0f);

    if (readyToChainOrFinishAttack || canDecideNeutral) {
        Vector2 enemyCenter = {
            CPUPosition.x + size.x * 0.5f,
            CPUPosition.y + size.y * 0.5f
        };

        if (hasWeapon && comboStage == 0 && !IsAttackAction(currentAction)) {
            SelectWeaponByDistance(DistanceBetween(enemyCenter, targetPos), isTargetAttacking);
        }

        AIAction prevAction = currentAction;
        AIAction nextAction = EvaluateTree(targetPos, isTargetAttacking, hasActivePickup, activePickupPos);
        bool isWeaponAction = (nextAction == AIAction::ATTACK_LIGHT ||
                               nextAction == AIAction::ATTACK_HEAVY ||
                               nextAction == AIAction::SPECIAL_1 ||
                               nextAction == AIAction::SPECIAL_2);
        if (!hasWeapon && isWeaponAction) {
            nextAction = (IsWithinAttackRange(enemyCenter, targetPos, attackRange) && IsValidMove(moveSet.Punch))
                             ? AIAction::ATTACK_PUNCH
                             : AIAction::IDLE;
            comboStage = 0;
        }

        bool isSpecialFinisherFromHeavy = (prevAction == AIAction::ATTACK_HEAVY) &&
                                          (nextAction == AIAction::SPECIAL_1 || nextAction == AIAction::SPECIAL_2);
        if (IsAttackAction(prevAction) && IsAttackAction(nextAction) && !attackHitApplied && !isSpecialFinisherFromHeavy) {
            nextAction = AIAction::IDLE;
            comboStage = 0;
        }

        const bool wasNormal = (prevAction == AIAction::ATTACK_PUNCH ||
                                prevAction == AIAction::ATTACK_LIGHT ||
                                prevAction == AIAction::ATTACK_HEAVY);
        const bool isNextNormal = (nextAction == AIAction::ATTACK_PUNCH ||
                                   nextAction == AIAction::ATTACK_LIGHT ||
                                   nextAction == AIAction::ATTACK_HEAVY);
        const bool isNextSpecial = (nextAction == AIAction::SPECIAL_1 ||
                                    nextAction == AIAction::SPECIAL_2);

        Move* prevMove = GetMoveForAction(prevAction);
        Move* nextMove = GetMoveForAction(nextAction);
        const bool chainAllowed = (prevMove != nullptr && nextMove != nullptr &&
                                   nextAction != AIAction::ATTACK_LIGHT &&
                                   prevMove->CanChainInto(nextMove->GetAtName()));

        if (IsAttackAction(prevAction) && IsAttackAction(nextAction) && !chainAllowed) {
            nextAction = AIAction::IDLE;
            comboStage = 0;
            if (wasNormal) {
                normalComboCooldownTimer = 0.75f;
            }
        } else if (normalComboCooldownTimer > 0.0f && isNextNormal) {
            nextAction = AIAction::IDLE;
            comboStage = 0;
        } else if (wasNormal && !isNextNormal && !isNextSpecial) {
            normalComboCooldownTimer = 0.75f;
        }

        if (isWeaponAction && GetMoveForAction(nextAction) == nullptr) {
            nextAction = AIAction::IDLE;
            comboStage = 0;
        }

        currentAction = nextAction;
        isShielding = (currentAction == AIAction::BLOCK && shieldEnergy > 1.0f);
        reactionTimer = 0.0f;

        if (currentAction == AIAction::SEEK_PICKUP) {
            comboStage = 0;
            lastSpearThrustPhase = 0;
            attackHitApplied = false;
        } else if (currentAction == AIAction::ATTACK_PUNCH) {
            comboStage = 1;
            lastSpearThrustPhase = 0;
            actionDurationTimer = 0.25f;
        } else if (currentAction == AIAction::ATTACK_LIGHT) {
            comboStage = 2;
            lastSpearThrustPhase = 0;
            actionDurationTimer = isSpearEquipped ? 0.55f : 0.25f;
        } else if (currentAction == AIAction::ATTACK_HEAVY) {
            comboStage = 3;
            lastSpearThrustPhase = 0;
            actionDurationTimer = isSpearEquipped ? 0.65f : 0.35f;
        } else if (currentAction == AIAction::SPECIAL_1 || currentAction == AIAction::SPECIAL_2) {
            comboStage = 0;
            normalComboCooldownTimer = 0.0f;
            lastSpearThrustPhase = 0;
            actionDurationTimer = isSpearEquipped ? 0.85f : 0.55f;
        } else if (currentAction == AIAction::RETREAT || currentAction == AIAction::BLOCK) {
            comboStage = 0;
            lastSpearThrustPhase = 0;
            attackHitApplied = false;
            actionDurationTimer = 0.35f;
        } else if (currentAction == AIAction::DASH_FORWARD) {
            comboStage = 0;
            lastSpearThrustPhase = 0;
            attackHitApplied = false;
            actionDurationTimer = 0.35f;
        } else {
            comboStage = 0;
            lastSpearThrustPhase = 0;
            attackHitApplied = false;
        }
    }

    if (!hasWeapon && (currentAction == AIAction::ATTACK_LIGHT ||
                       currentAction == AIAction::ATTACK_HEAVY ||
                       currentAction == AIAction::SPECIAL_1 ||
                       currentAction == AIAction::SPECIAL_2)) {
        currentAction = AIAction::IDLE;
        comboStage = 0;
        lastSpearThrustPhase = 0;
        attackHitApplied = false;
        attackHitbox.SetActive(false);
        ResetVisualOffsets();
    }

    ExecuteAction(currentAction, targetPos, dt, screenWidth, screenHeight);
}
void EnemyAI::ClampToScreen(int screenWidth, int screenHeight) {
    if (CPUPosition.x < 0.0f) CPUPosition.x = 0.0f;
    if (CPUPosition.y < 0.0f) CPUPosition.y = 0.0f;
    if (CPUPosition.x + size.x > (float)screenWidth) CPUPosition.x = (float)screenWidth - size.x;
    if (CPUPosition.y + size.y > (float)screenHeight) CPUPosition.y = (float)screenHeight - size.y;

    position = CPUPosition;
}

void EnemyAI::ResetVisualOffsets() {
    depthSwapStart = 0;
    depthSwapEnd = 0;
    CPUOffSet1 = CPUPosition;
    CPUOffSet2 = CPUPosition;
}

void EnemyAI::ConfigureWeaponVisuals(Move* mv) {
    float dirSign = flipX ? -1.0f : 1.0f;
    ResetVisualOffsets();

    if (!hasWeapon || currentWeapon == nullptr || mv == nullptr) {
        return;
    }

    auto applyLayerOffset = [&](Vector2& layerPos, float baseX, float baseY, float flipXOff, float flipYOff) {
        layerPos.x = CPUPosition.x + (baseX * dirSign) + (flipX ? flipXOff : 0.0f);
        layerPos.y = CPUPosition.y + baseY + (flipX ? flipYOff : 0.0f);
    };

    MoveSetWeapons activeSet = currentWeapon->GetMoveSet();
    const bool isSpear = (currentWeapon == &spearWeaponObj) || (currentWeapon->GetWeaponName() == "PlasmaPiercer");

    if (isSpear) {
        if (mv == activeSet.Normal1) {
            depthSwapStart = 0;
            depthSwapEnd = 999;
            applyLayerOffset(CPUOffSet1, -70.0f, -100.0f, -200.0f, -125.0f);
        } else if (mv == activeSet.Normal2) {
            depthSwapStart = 0;
            depthSwapEnd = 999;
            applyLayerOffset(CPUOffSet1, -70.0f, -100.0f, -200.0f, -125.0f);
        } else if (mv == activeSet.Special1) {
            depthSwapStart = 0;
            depthSwapEnd = 999;
            applyLayerOffset(CPUOffSet1, -50.0f, 75.0f, -50.0f, 0.0f);
        } else if (mv == activeSet.Special2) {
            depthSwapStart = 0;
            depthSwapEnd = 999;
            applyLayerOffset(CPUOffSet1, -50.0f, 0.0f, -125.0f, 0.0f);
        }
        return;
    }

    if (mv == activeSet.Normal1) {
        depthSwapStart = 0;
        depthSwapEnd = 0;
        applyLayerOffset(CPUOffSet1, 5.0f, 125.0f, -115.0f, 0.0f);
    } else if (mv == activeSet.Normal2) {
        depthSwapStart = 5;
        depthSwapEnd = 12;
        applyLayerOffset(CPUOffSet1, -160.0f, -90.0f, -250.0f, 20.0f);
    } else if (mv == activeSet.Special1) {
        depthSwapStart = 4;
        depthSwapEnd = 14;
        applyLayerOffset(CPUOffSet1, -110.0f, -60.0f, -140.0f, 0.0f);
        applyLayerOffset(CPUOffSet2, -130.0f, -55.0f, -150.0f, 0.0f);
    } else if (mv == activeSet.Special2) {
        depthSwapStart = 0;
        depthSwapEnd = 0;
        applyLayerOffset(CPUOffSet1, 0.0f, 0.0f, 0.0f, 0.0f);
        applyLayerOffset(CPUOffSet2, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

void EnemyAI::FaceTarget(Vector2 targetPos) {
    float enemyCenterX = CPUPosition.x + size.x * 0.5f;
    if (targetPos.x < enemyCenterX - 0.5f) flipX = true;
    else if (targetPos.x > enemyCenterX + 0.5f) flipX = false;
}

void EnemyAI::UpdateAttackHitbox(Vector2 targetCenter) {
    if (aliveMagic != kAliveMagic || !hasInitializedCombat) {
        attackHitbox.SetActive(false);
        return;
    }

    bool isAttacking = IsAttackAction(currentAction);

    if (isAttacking && currentAction != lastAttackAction) {
        attackHitApplied = false;
        lastSpearThrustPhase = 0;
    }
    lastAttackAction = isAttacking ? currentAction : AIAction::IDLE;

    if (!isAttacking) {
        attackHitbox.SetActive(false);
        attackHitApplied = false;
        lastSpearThrustPhase = 0;
        return;
    }

    int frame = GetCurrentFrame1();
    float w = 200.0f;
    float h = 35.0f;
    float offsetY = 120.0f;
    float gapX = 5.0f;
    bool centerOnEnemy = false;
    bool windowActive = false;

    const bool isSpear = hasWeapon && currentWeapon != nullptr &&
                         ((currentWeapon == &spearWeaponObj) || (currentWeapon->GetWeaponName() == "PlasmaPiercer"));

    if (IsUsingPunch()) {
        w = 55.0f;
        h = 45.0f;
        offsetY = 100.0f;
        gapX = 5.0f;
        windowActive = (frame >= 2 && frame <= 3);
    } else if (isSpear && IsUsingThrust()) {
        bool firstThrustWindow  = (frame >= 5 && frame <= 6);
        bool secondThrustWindow = (frame >= 18 && frame <= 19);
        int currentPhase = firstThrustWindow ? 1 : (secondThrustWindow ? 2 : 0);

        if (currentPhase != lastSpearThrustPhase) {
            if (currentPhase == 2) {
                attackHitApplied = false;
            }
            lastSpearThrustPhase = currentPhase;
        }

        w = 115.0f;
        h = 32.0f;
        offsetY = 120.0f;
        gapX = 35.0f;
        windowActive = firstThrustWindow || secondThrustWindow;
    } else if (IsUsingThrust()) {
        w = 200.0f;
        h = 35.0f;
        offsetY = 120.0f;
        gapX = 5.0f;
        windowActive = (frame >= 2 && frame <= 4);
    } else if (IsUsingRotaryCut()) {
        if (frame >= 1 && frame <= 2) {
            w = 140.0f;
            h = 120.0f;
            offsetY = 10.0f;
            gapX = -15.0f;
            windowActive = true;
        } else if (frame >= 3 && frame <= 4) {
            w = 200.0f;
            h = 200.0f;
            offsetY = 0.0f;
            gapX = 10.0f;
            windowActive = true;
        } else if (frame >= 5 && frame <= 6) {
            w = 140.0f;
            h = 140.0f;
            offsetY = 55.0f;
            gapX = 0.0f;
            windowActive = true;
        }
    } else if (IsUsingCrimsonOrbit() || IsUsingNeonBurst() || currentAction == AIAction::SPECIAL_2) {
        centerOnEnemy = true;
        w = 240.0f;
        h = 220.0f;
        windowActive = (frame >= 4 && frame <= 8);
    }

    attackHitbox.SetActive(windowActive);
    if (!windowActive) {
        return;
    }

    float hitX = 0.0f;
    float hitY = 0.0f;

    if (centerOnEnemy) {
        hitX = (CPUPosition.x + size.x * 0.5f) - (w * 0.5f);
        hitY = (CPUPosition.y + size.y * 0.5f) - (h * 0.5f);
    } else {
        float enemyCenterX = CPUPosition.x + size.x * 0.5f;
        bool enemyFacesLeft = (enemyCenterX > targetCenter.x);
        hitX = enemyFacesLeft
                   ? (CPUPosition.x - w - gapX)
                   : (CPUPosition.x + size.x + gapX);
        hitY = CPUPosition.y + offsetY;
    }

    attackHitbox = Hitbox(hitX, hitY, w, h, true);
}

bool EnemyAI::TryApplyAttackHit(const Rectangle& playerHurtboxRect, int& outDamage, float& outEnergyGain) {
    if (aliveMagic != kAliveMagic || !attackHitbox.IsActive() || attackHitApplied) {
        return false;
    }

    if (attackHitbox.CheckCollision(playerHurtboxRect)) {
        if (currentAction == AIAction::SPECIAL_2) {
            outDamage = 7;
            outEnergyGain = 3.0f;
        } else if (currentAction == AIAction::SPECIAL_1) {
            outDamage = 5;
            outEnergyGain = 3.0f;
        } else if (currentAction == AIAction::ATTACK_HEAVY) {
            outDamage = 5;
            outEnergyGain = 2.0f;
        } else if (currentAction == AIAction::ATTACK_LIGHT) {
            outDamage = 3;
            outEnergyGain = 2.0f;
        } else {
            outDamage = 1;
            outEnergyGain = 1.0f;
        }
        attackHitApplied = true;
        return true;
    }

    return false;
}

void EnemyAI::RunMove(Move* targetMove, float dx, float dy) {
    if (aliveMagic != kAliveMagic || !hasInitializedCombat) return;
    if (!IsValidMove(targetMove)) {
        currentAction = AIAction::IDLE;
        comboStage = 0;
        ResetVisualOffsets();
        return;
    }

    Move* current = cpuCombat.GetCurrentMove();
    Animation* anim1 = targetMove->GetAnimation1();

    bool isWeaponMove = (targetMove != moveSet.Standing &&
                         targetMove != moveSet.Walk &&
                         targetMove != moveSet.WalkUP &&
                         targetMove != moveSet.WalkDown &&
                         targetMove != moveSet.Punch &&
                         targetMove != moveSet.BackWard);

    if (isWeaponMove) {
        ConfigureWeaponVisuals(targetMove);
    } else {
        ResetVisualOffsets();
    }

    if (current != targetMove) {
        cpuCombat.SetCurrentMove(targetMove);
        cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, true);
    }

    if (!cpuCombat.ValidateMove()) {
        currentAction = AIAction::IDLE;
        comboStage = 0;
        lastSpearThrustPhase = 0;
        attackHitApplied = false;
        attackHitbox.SetActive(false);
        ResetVisualOffsets();
        if (IsValidMove(moveSet.Standing) && cpuCombat.GetCurrentMove() != moveSet.Standing) {
            cpuCombat.SetCurrentMove(moveSet.Standing);
            cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, true);
        }
        return;
    }

    bool finishedAnim = (cpuCombat.GetAnimState().CurrentFrame1 >= anim1->totalFrames - 1);

    CPUPosition.x += dx;
    CPUPosition.y += dy;
    position = CPUPosition;

    if (isWeaponMove) {
        ConfigureWeaponVisuals(targetMove);
    } else {
        ResetVisualOffsets();
    }

    cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, false, true, false);

    if (finishedAnim) {
        attackHitbox.SetActive(false);
        attackHitApplied = false;
        lastSpearThrustPhase = 0;
        cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, true);
        ResetVisualOffsets();
        if (IsAttackAction(currentAction) && comboStage == 0) {
            currentAction = AIAction::IDLE;
        }
    }
}

void EnemyAI::ResetRound(float startX, float startY) {
    if (aliveMagic != kAliveMagic) return;

    CPUPosition = { startX, startY };
    position = CPUPosition;
    lastTargetPos = CPUPosition;
    CPUOffSet1 = CPUPosition;
    CPUOffSet2 = CPUPosition;
    moveDir = { 0.0f, 0.0f };

    health = maxHealth;

    currentAction = AIAction::IDLE;
    reactionTimer = 0.0f;
    actionDurationTimer = 0.0f;

    UnequipWeapon();
    hasActivePickup = false;
    activePickupPos = { 0.0f, 0.0f };

    hitStunTimer = 0.0f;
    invulnTimer = 0.0f;
    blinkAccum = 0.0f;
    drawVisible = true;
    knockbackDirX = 0.0f;
    knockbackTimer = 0.0f;
    currentKnockbackSpeed = 1450.0f;
    lastHitWasPunch = false;

    comboStage = 0;
    lastSpearThrustPhase = 0;
    attackHitApplied = false;
    lastAttackAction = AIAction::IDLE;
    attackHitbox.SetActive(false);
    playerAttackCounter = 0;

    depthSwapStart = 0;
    depthSwapEnd = 0;
    rotation = 0.0f;
    flipX = false;

    shieldEnergy = maxShieldEnergy;
    shieldCap = maxShieldEnergy;
    shieldCapTimer = 0.0f;
    isShielding = false;
    shieldRegenDelay = 0.0f;

    if (IsValidMove(moveSet.Standing)) {
        cpuCombat.SetCurrentMove(moveSet.Standing);
        cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, true);
        hasInitializedCombat = true;
    }
}

void EnemyAI::ExecuteAction(AIAction action, Vector2 targetPos, float dt, int screenWidth, int screenHeight) {
    (void)dt;
    if (aliveMagic != kAliveMagic || !hasInitializedCombat) return;

    Vector2 enemyCenter = {
        CPUPosition.x + size.x * 0.5f,
        CPUPosition.y + size.y * 0.5f
    };
    float dx = targetPos.x - enemyCenter.x;
    float dy = targetPos.y - enemyCenter.y;
    float dist = std::sqrt(dx * dx + dy * dy);

    switch (action) {
        case AIAction::SEEK_PICKUP: {
            if (!HasFullInventory() && hasActivePickup) {
                float pDx = activePickupPos.x - enemyCenter.x;
                float pDy = activePickupPos.y - enemyCenter.y;
                float pDist = std::sqrt(pDx * pDx + pDy * pDy);
                if (pDist > 4.0f) {
                    moveDir = { pDx / pDist, pDy / pDist };
                    if (std::fabs(pDx) > 0.5f) {
                        flipX = (activePickupPos.x < enemyCenter.x);
                    }
                    float vx = moveDir.x * speed.x;
                    float vy = moveDir.y * speed.y;
                    RunMove(moveSet.Walk, vx, vy);
                } else {
                    moveDir = { 0.0f, 0.0f };
                    RunMove(moveSet.Standing, 0.0f, 0.0f);
                }
            } else {
                moveDir = { 0.0f, 0.0f };
                FaceTarget(targetPos);
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::APPROACH: {
            if (dist > 0.0001f) {
                moveDir = { dx / dist, dy / dist };
                if (std::fabs(dx) > 0.5f) {
                    flipX = (targetPos.x < enemyCenter.x);
                }
                float vx = moveDir.x * speed.x;
                float vy = moveDir.y * speed.y;
                RunMove(moveSet.Walk, vx, vy);
            } else {
                moveDir = { 0.0f, 0.0f };
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::DASH_FORWARD: {
            if (dist > 0.0001f) {
                moveDir = { dx / dist, dy / dist };
                if (std::fabs(dx) > 0.5f) {
                    flipX = (targetPos.x < enemyCenter.x);
                }
                float vx = moveDir.x * (speed.x * 2.2f);
                float vy = moveDir.y * (speed.y * 2.2f);
                RunMove(moveSet.BackWard, vx, vy);
            } else {
                moveDir = { 0.0f, 0.0f };
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::RETREAT: {
            float awayX = enemyCenter.x - targetPos.x;
            float awayY = enemyCenter.y - targetPos.y;
            float awayLen = std::sqrt(awayX * awayX + awayY * awayY);
            if (awayLen > 0.0001f) {
                moveDir = { awayX / awayLen, awayY / awayLen };
                if (std::fabs(dx) > 0.5f) {
                    flipX = (targetPos.x < enemyCenter.x);
                }
                float vx = moveDir.x * (speed.x * 1.4f);
                float vy = moveDir.y * (speed.y * 1.4f);
                RunMove(moveSet.BackWard, vx, vy);
            } else {
                moveDir = { 0.0f, 0.0f };
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);

            if (CPUPosition.x <= 0.0f ||
                CPUPosition.x >= (float)screenWidth - size.x ||
                CPUPosition.y <= 0.0f ||
                CPUPosition.y >= (float)screenHeight - size.y) {
                actionDurationTimer = 0.0f;
            }
            break;
        }

        case AIAction::ATTACK_PUNCH: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            RunMove(moveSet.Punch, 0.0f, 0.0f);
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::ATTACK_LIGHT: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            Move* mv = GetMoveForAction(AIAction::ATTACK_LIGHT);
            RunMove((mv != nullptr) ? mv : moveSet.Standing, 0.0f, 0.0f);
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::ATTACK_HEAVY: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            Move* mv = GetMoveForAction(AIAction::ATTACK_HEAVY);
            RunMove((mv != nullptr) ? mv : moveSet.Standing, 0.0f, 0.0f);
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::SPECIAL_1: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            Move* mv = GetMoveForAction(AIAction::SPECIAL_1);
            RunMove((mv != nullptr) ? mv : moveSet.Standing, 0.0f, 0.0f);
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::SPECIAL_2: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            Move* mv = GetMoveForAction(AIAction::SPECIAL_2);
            RunMove((mv != nullptr) ? mv : moveSet.Standing, 0.0f, 0.0f);
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::BLOCK:
        case AIAction::IDLE:
        default: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            RunMove(moveSet.Standing, 0.0f, 0.0f);
            ClampToScreen(screenWidth, screenHeight);
            break;
        }
    }
}

void EnemyAI::EquipWeapon(PickupType pickedType, float duration) {
    if (aliveMagic != kAliveMagic) return;

    const float validDuration = (duration > 0.0f) ? duration : 15.0f;
    Weapon* incoming = (pickedType == PickupType::SPEAR) ? &spearWeaponObj : &swordWeaponObj;
    if (!IsValidMove(incoming->GetMoveSet().Normal1)) {
        incoming = IsValidMove(swordWeaponObj.GetMoveSet().Normal1)
                       ? &swordWeaponObj
                       : (IsValidMove(spearWeaponObj.GetMoveSet().Normal1) ? &spearWeaponObj : nullptr);
    }
    if (incoming == nullptr) return;

    // 1. Si ya tiene esta arma en ranura 1 o 2, refresca su timer y la selecciona
    if (weapon1Ptr == incoming) {
        weapon1Timer = validDuration;
        activeWeaponSlot = 1;
        SyncActiveWeaponState();
        return;
    }
    if (weapon2Ptr == incoming) {
        weapon2Timer = validDuration;
        activeWeaponSlot = 2;
        SyncActiveWeaponState();
        return;
    }

    // 2. Si ranura 1 está libre, guarda ahí
    if (weapon1Ptr == nullptr) {
        weapon1Ptr = incoming;
        weapon1Timer = validDuration;
        activeWeaponSlot = 1;
        SyncActiveWeaponState();
        return;
    }

    // 3. Si ranura 2 está libre, guarda ahí
    if (weapon2Ptr == nullptr) {
        weapon2Ptr = incoming;
        weapon2Timer = validDuration;
        activeWeaponSlot = 2;
        SyncActiveWeaponState();
        return;
    }

    // 4. Si ambas ranuras están ocupadas, reemplaza la ranura no activa (o ranura 1 si está activa)
    if (activeWeaponSlot == 1) {
        weapon2Ptr = incoming;
        weapon2Timer = validDuration;
        activeWeaponSlot = 2;
    } else {
        weapon1Ptr = incoming;
        weapon1Timer = validDuration;
        activeWeaponSlot = 1;
    }
    SyncActiveWeaponState();
}

void EnemyAI::DrawEnemy() const {
    if (aliveMagic != kAliveMagic || !hasInitializedCombat) return;
    if (invulnTimer > 0.0f && !drawVisible) return;
    if (cpuCombat.GetCurrentMove() != nullptr) {
        const_cast<CombatManager&>(cpuCombat).ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, false, false, true);
    }
}

void EnemyAI::UnequipWeapon() {
    if (aliveMagic != kAliveMagic) return;
    hasWeapon = false;
    weaponTimer = 0.0f;
    weapon1Timer = 0.0f;
    weapon2Timer = 0.0f;
    activeWeaponSlot = 1;
    weapon1Ptr = nullptr;
    weapon2Ptr = nullptr;
    currentWeapon = nullptr;
    comboStage = 0;
    lastSpearThrustPhase = 0;
    attackHitApplied = false;
    attackHitbox.SetActive(false);

    if (currentAction == AIAction::ATTACK_LIGHT ||
        currentAction == AIAction::ATTACK_HEAVY ||
        currentAction == AIAction::SPECIAL_1 ||
        currentAction == AIAction::SPECIAL_2) {
        currentAction = AIAction::IDLE;
        actionDurationTimer = 0.0f;
        cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, true);
        ResetVisualOffsets();
        if (IsValidMove(moveSet.Standing)) {
            cpuCombat.SetCurrentMove(moveSet.Standing);
        }
    }
}

void EnemyAI::TakeDamage(float amount) {
    float finalDamage = amount * damageMultiplier;
    health -= finalDamage;
    if (health < 0.0f) health = 0.0f;
}

bool EnemyAI::TryComboEscapeBehind(Vector2 targetPos, int screenWidth, int screenHeight) {
    const float thirdCost = maxShieldEnergy / 3.0f;
    if (hitStunTimer <= 0.0f || shieldEnergy < thirdCost) return false;

    shieldEnergy -= thirdCost;
    shieldCap = std::min(shieldCap, shieldEnergy);
    shieldCapTimer = 15.0f;
    shieldRegenDelay = 1.5f;

    bool targetIsLeft = (targetPos.x < CPUPosition.x + size.x * 0.5f);
    float behindOffset = targetIsLeft ? -130.0f : 130.0f;
    CPUPosition.x = targetPos.x + behindOffset - size.x * 0.5f;
    CPUPosition.y = targetPos.y - size.y * 0.5f;
    ClampToScreen(screenWidth, screenHeight);

    flipX = (targetPos.x < CPUPosition.x + size.x * 0.5f);
    hitStunTimer = 0.0f;
    knockbackTimer = 0.0f;
    invulnTimer = 0.25f;
    isShielding = false;
    currentAction = AIAction::IDLE;
    comboStage = 0;
    ResetVisualOffsets();
    return true;
}
float EnemyAI::GetWeaponSwapCharges() const { return weaponSwapCharges; }
float EnemyAI::GetMaxWeaponSwapCharges() const { return maxWeaponSwapCharges; }

void EnemyAI::AddSwapChargeFromDamage(float energyGain) {
        float gain = energyGain * 0.55f * 0.05f;
        weaponSwapCharges += gain;
        if (weaponSwapCharges > maxWeaponSwapCharges) weaponSwapCharges = maxWeaponSwapCharges;
    }

bool EnemyAI::TrySwapWeaponSlot(bool targetIsInHitStun) {
        if (!hasWeapon) return false;
        int nextSlot = (activeWeaponSlot == 1) ? 2 : 1;
        bool nextValid = (nextSlot == 2)
            ? (weapon2Ptr != nullptr && weapon2Timer > 0.0f && IsValidMove(weapon2Ptr->GetMoveSet().Normal1))
            : (weapon1Ptr != nullptr && weapon1Timer > 0.0f && IsValidMove(weapon1Ptr->GetMoveSet().Normal1));
        if (!nextValid) return false;

        if (targetIsInHitStun) {
            if (weaponSwapCharges < 1.0f) return false;
            weaponSwapCharges -= 1.0f;
            if (weaponSwapCharges < 0.0f) weaponSwapCharges = 0.0f;
        }
        activeWeaponSlot = nextSlot;
        SyncActiveWeaponState();
        return true;
    }