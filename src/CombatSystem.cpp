#include "CombatSystem.hpp"
#include <cmath>
#include <deque>
#include <string>

MoveSetData::MoveSetData() {}

MoveSetBase MoveSetData::CharacterMoveSetDefault(AssetManager& AssetManager, Vector2* V1)
{
    Move* C_Standing = new Move("Standing", AssetManager.Search("C_Standing"), nullptr, nullptr, V1, nullptr, nullptr);
    Move* C_Walk = new Move("Walk", AssetManager.Search("C_Walk"), nullptr, nullptr, V1, nullptr, nullptr);
    Move* C_WalkUP = new Move("WalkUP", AssetManager.Search("C_WalkUP"), nullptr, nullptr, V1, nullptr, nullptr);
    Move* C_WalkDown = new Move("WalkDown", AssetManager.Search("C_WalkDown"), nullptr, nullptr, V1, nullptr, nullptr);
    Move* C_Punch = new Move("Punch", AssetManager.Search("C_Punch"), nullptr, nullptr, V1, nullptr, nullptr);
    Move* C_Backward = new Move("BackWard", AssetManager.Search("C_Backward"), nullptr, nullptr, V1, nullptr, nullptr);

    AllMoves.push_back(C_Standing);
    AllMoves.push_back(C_Walk);
    AllMoves.push_back(C_WalkUP);
    AllMoves.push_back(C_WalkDown);
    AllMoves.push_back(C_Punch);
    AllMoves.push_back(C_Backward);

    return MoveSetBase{C_Standing, C_Walk, C_WalkUP, C_WalkDown, C_Punch, C_Backward};
}

MoveSetWeapons MoveSetData::NeonSwordRedMoves(AssetManager& AssetManager, Vector2* V1, Vector2* V2, Vector2* V3)
{
    Move* Thrust = new Move("Thrust", AssetManager.Search("NSR_Normal1(Character)"), AssetManager.Search("NSR_Normal1(Sword)"), nullptr, V1, V2, nullptr);
    Move* RotaryCut = new Move("RotaryCut", AssetManager.Search("NSR_Normal2(Character)"), AssetManager.Search("NSR_Normal2(Sword)"), nullptr, V1, V2, nullptr);
    Move* CrimsonOrbit = new Move("CrimsonOrbit", AssetManager.Search("NSR_Special1(Character)"), AssetManager.Search("NSR_Special1(Sword)"), AssetManager.Search("NSR_Special1(Circle)"), V1, V2, V3);
    Move* NeonBurst = new Move("NeonBurst", AssetManager.Search("NSR_Special2(Character)"), AssetManager.Search("NSR_Special2(Sword)"), AssetManager.Search("NSR_Special2(Courteous)"), V1, V2, V3);
    Move* PiercedByLight = new Move("PiercedByLight", AssetManager.Search("NSR_Ultimate(Character)"), AssetManager.Search("NSR_Ultimate(Sword)"), nullptr, V1, V2, nullptr);

    // Encadenamientos misma arma y cruzados con PlasmaPiercer
    Thrust->AddAllowedFollowUp("RotaryCut");
    Thrust->AddAllowedFollowUp("PP_Normal2");

    RotaryCut->AddAllowedFollowUp("CrimsonOrbit");
    RotaryCut->AddAllowedFollowUp("NeonBurst");
    RotaryCut->AddAllowedFollowUp("PP_Special1");
    RotaryCut->AddAllowedFollowUp("PP_Special2");

    CrimsonOrbit->AddAllowedFollowUp("RotaryCut");
    CrimsonOrbit->AddAllowedFollowUp("PP_Normal2");

    NeonBurst->AddAllowedFollowUp("RotaryCut");
    NeonBurst->AddAllowedFollowUp("PP_Normal2");

    AllMoves.push_back(Thrust);
    AllMoves.push_back(RotaryCut);
    AllMoves.push_back(CrimsonOrbit);
    AllMoves.push_back(NeonBurst);
    AllMoves.push_back(PiercedByLight);

    return MoveSetWeapons{Thrust, RotaryCut, CrimsonOrbit, NeonBurst, PiercedByLight};
}

MoveSetWeapons MoveSetData::PlasmaPiercerMoves(AssetManager& AssetManager, Vector2* V1, Vector2* V2, Vector2* V3)
{
    (void)V3;

    Move* PP_Normal1 = new Move("PP_Normal1", AssetManager.Search("PP_Normal1(Character)"), AssetManager.Search("PP_Normal1(PP)"), nullptr, V1, V2, nullptr);
    Move* PP_Normal2 = new Move("PP_Normal2", AssetManager.Search("PP_Normal2(Character)"), AssetManager.Search("PP_Normal2(PP)"), nullptr, V1, V2, nullptr);
    Move* PP_Special1 = new Move("PP_Special1", AssetManager.Search("PP_Special1(Character)"), AssetManager.Search("PP_Special1(PP)"), nullptr, V1, V2, nullptr);
    Move* PP_Special2 = new Move("PP_Special2", AssetManager.Search("PP_Special2(Character)"), AssetManager.Search("PP_Special2(PP)"), nullptr, V1, V2, nullptr);

    // Encadenamientos misma arma y cruzados con NeonSwordRed
    PP_Normal1->AddAllowedFollowUp("PP_Normal2");
    PP_Normal1->AddAllowedFollowUp("RotaryCut");

    PP_Normal2->AddAllowedFollowUp("PP_Special1");
    PP_Normal2->AddAllowedFollowUp("PP_Special2");
    PP_Normal2->AddAllowedFollowUp("CrimsonOrbit");
    PP_Normal2->AddAllowedFollowUp("NeonBurst");

    PP_Special1->AddAllowedFollowUp("PP_Normal2");
    PP_Special1->AddAllowedFollowUp("RotaryCut");

    PP_Special2->AddAllowedFollowUp("PP_Normal2");
    PP_Special2->AddAllowedFollowUp("RotaryCut");

    AllMoves.push_back(PP_Normal1);
    AllMoves.push_back(PP_Normal2);
    AllMoves.push_back(PP_Special1);
    AllMoves.push_back(PP_Special2);

    return MoveSetWeapons{PP_Normal1, PP_Normal2, PP_Special1, PP_Special2, nullptr};
}

MoveSetData::~MoveSetData()
{
    for (Move* movePtr : AllMoves)
    {
        delete movePtr;
    }
    AllMoves.clear();
}

Combat::Combat(Player* p, int depthSwapStart, int depthSwapEnd, bool flipX, float rotation, bool moveEndOrReset, int frameMoveEnd)
    : P(p),
      DepthSwapStart(depthSwapStart),
      DepthSwapEnd(depthSwapEnd),
      FlipX(flipX),
      Rotation(rotation),
      MoveEndOrReset(moveEndOrReset),
      FrameMoveEnd(frameMoveEnd)
{
    PlayerHurtbox = Hitbox(PosPtr->x, PosPtr->y, 115.0f, 200.0f, true);
}

void Combat::SetDepthSwapStart(int start) { DepthSwapStart = start; }
void Combat::SetDepthSwapEnd(int end) { DepthSwapEnd = end; }
void Combat::SetMoveEnd(bool finished) { MoveEndOrReset = finished; }
void Combat::SetFrameMoveEnd(int frameEnd) { FrameMoveEnd = frameEnd; }
void Combat::SetFlipX(bool flip) { FlipX = flip; }
void Combat::SetRotation(float rot) { Rotation = rot; }

int Combat::GetDepthSwapStart() const { return DepthSwapStart; }
int Combat::GetDepthSwapEnd() const { return DepthSwapEnd; }
bool Combat::GetMoveEnd() const { return MoveEndOrReset; }
int Combat::GetFrameMoveEnd() const { return FrameMoveEnd; }
bool Combat::GetFlipX() const { return FlipX; }
float Combat::GetRotation() const { return Rotation; }
bool Combat::GetSwordHitApplied() const { return SwordHitApplied; }

int Combat::GetFrameCounterMove() const { return FrameCounterMove; }
bool Combat::GetIsBackward() const { return IsBackward; }
const CombatManager& Combat::GetCombatManager() const { return PlayerCombat; }

const Hitbox& Combat::GetPlayerHurtbox() const { return PlayerHurtbox; }
const Hitbox& Combat::GetPunchHitbox() const { return PunchHitbox; }
const Hitbox& Combat::GetSwordHitbox() const { return SwordHitbox; }

void Combat::SetPositionPointers(Vector2* pos, Vector2* off1, Vector2* off2)
{
    PosPtr = (pos != nullptr) ? pos : &PlayerPosition;
    OffSet1Ptr = (off1 != nullptr) ? off1 : PosPtr;
    OffSet2Ptr = (off2 != nullptr) ? off2 : PosPtr;
    PlayerHurtbox = Hitbox(PosPtr->x, PosPtr->y, 115.0f, 200.0f, true);
}

void Combat::SetControls(const CombatControls& controls)
{
    Controls = controls;
}

void Combat::ForceNeutralOnHitStun()
{
    if (P == nullptr) return;

    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    PlayerCombat.SetPrevMove(nullptr);
    PlayerCombat.SetCurrentMove(nullptr);

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    *OffSet1Ptr = *PosPtr;
    *OffSet2Ptr = *PosPtr;

    IsBackward = false;
    PunchActiveTimer = 0.0f;
    PunchHitApplied = false;
    PunchHitbox.SetActive(false);

    LastSwordMove = nullptr;
    SwordHitApplied = false;
    SwordHitbox.SetActive(false);

    DirBuffer.clear();
    BufferedNext = nullptr;
    SpecialCount = 0;
    ComboStep = 0;
    ChainWindowTimer = 0.0f;
    LastSpecialWeapon = nullptr;
    UsedTwoWeaponExtension = false;
    AttackBufferedInCurrentMove = false;
    ComboFinisherTriggered = false;
    ComboRecoveryTimer = 0.0f;

    PreCastFreezeTimer = 0.0f;
    PendingUltimateStart = false;
    IsExecutingUltimate = false;
    UltimateHitConnected = false;
    UltimateFreezeTimer = 0.0f;

    P->SetIsAttack(false);
}

void Combat::RenderStunnedPose()
{
    if (P == nullptr) return;

    Move* standing = P->GetMoveBase().Standing;
    if (standing == nullptr) return;

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    *OffSet1Ptr = *PosPtr;
    *OffSet2Ptr = *PosPtr;

    PlayerCombat.SetCurrentMove(standing);
    if (!PlayerCombat.ValidateMove()) return;
    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
}

void Combat::UpdatePlayerHurtbox()
{
    float hurtboxHeight = IsBackward ? 100.0f : 200.0f;
    float hurtboxOffsetY = IsBackward ? 100.0f : 0.0f;
    PlayerHurtbox = Hitbox(PosPtr->x, PosPtr->y + hurtboxOffsetY, 115.0f, hurtboxHeight, true);
}

void Combat::UpdatePlayerHitboxes(float dt, const Rectangle& targetHurtboxRect, const std::function<void(float, float)>& onDealDamage)
{
    (void)dt;
    if (P == nullptr) return;

    Move* currentMove = PlayerCombat.GetCurrentMove();
    Move* basePunch = P->GetMoveBase().Punch;
    int animFrame1 = PlayerCombat.GetAnimState().CurrentFrame1;

    bool punchWindowActive = (P->GetIsAttack()
                              && currentMove == basePunch
                              && basePunch != nullptr
                              && basePunch->GetAnimation1() != nullptr
                              && animFrame1 >= 2
                              && animFrame1 <= 3);

    PunchHitbox.SetActive(punchWindowActive);
    if (punchWindowActive)
    {
        float punchW = 55.0f;
        float punchH = 45.0f;

        // Ambos valores positivos mueven la cajita hacia la derecha (+X)
        float rightPunchShiftX = 30.0f; // Ajuste extra a la derecha cuando mira a la derecha (FlipX == false)
        float leftPunchShiftX  = 20.0f; // Ajuste extra a la derecha cuando mira a la izquierda (FlipX == true)
        float punchOffsetY     = 100.0f;

        float hitX = FlipX
                         ? (PosPtr->x - punchW - 5.0f + leftPunchShiftX)
                         : (PosPtr->x + 115.0f + 5.0f + rightPunchShiftX);
        float hitY = PosPtr->y + punchOffsetY;

        PunchHitbox = Hitbox(hitX, hitY, punchW, punchH, true);

        if (!PunchHitApplied && PunchHitbox.CheckCollision(targetHurtboxRect))
        {
            if (onDealDamage) onDealDamage(1.0f, 1.0f);
            PunchHitApplied = true;
        }
    }
    else
    {
        PunchActiveTimer = 0.0f;
        PunchHitApplied = false;
    }

    Weapon* activeWeapon = (P->GetActualWeapon() == Weapon1) ? P->GetWeapon1() : P->GetWeapon2();
    Move* activeMove = PlayerCombat.GetCurrentMove();

    if (activeMove != LastSwordMove)
    {
        LastSwordMove = activeMove;
        SwordHitApplied = false;
    }

    bool swordWindowActive = false;
    bool centerOnPlayer = false;
    bool isSwordNormal1Box = false;
    bool isSpearSpecial1Box = false;
    float swordW = 200.0f;
    float swordH = 55.0f;
    float swordOffsetY = 55.0f;
    float swordGapX = 5.0f;
    float swordDamage = 3.0f;
    float swordEnergyGain = 2.0f;

    const bool isPlasmaPiercer = (activeWeapon != nullptr && activeWeapon->GetWeaponName() == "PlasmaPiercer");

    MoveSetWeapons nsrMoves{};
    if (activeWeapon != nullptr)
    {
        nsrMoves = activeWeapon->GetMoveSet();
    }

    if (P->GetIsAttack() && activeWeapon != nullptr && activeMove != nullptr)
    {
        if (activeMove == nsrMoves.Normal1)
        {
            swordDamage = 3.0f;
            swordEnergyGain = 2.0f;

            if (isPlasmaPiercer)
            {
                bool firstThrustWindow  = (animFrame1 >= 5 && animFrame1 < 6);
                bool secondThrustWindow = (animFrame1 >= 18 && animFrame1 < 19);

                // Rastrea la fase para reiniciar SwordHitApplied al llegar a la segunda estocada
                static int lastSpearThrustPhase = 0; // 0: fuera/giro, 1: 1ra estocada, 2: 2da estocada
                int currentPhase = firstThrustWindow ? 1 : (secondThrustWindow ? 2 : 0);

                if (currentPhase != lastSpearThrustPhase)
                {
                    if (currentPhase == 2)
                    {
                        SwordHitApplied = false;
                    }
                    lastSpearThrustPhase = currentPhase;
                }

                swordWindowActive = firstThrustWindow || secondThrustWindow;
                swordW = 200.0f;
                swordH = 55.0f;
                swordOffsetY = 120.0f;
                swordGapX = 5.0f;
            }
            else
            {
                swordWindowActive = (animFrame1 >= 2 && animFrame1 <= 4);
                // Barra completa de la espada para Normal1 con desplazamiento simétrico por lado
                isSwordNormal1Box = true;
                swordW = 200.0f;
                swordH = 32.0f;
            }
        }
        else if (activeMove == nsrMoves.Normal2)
        {
            swordDamage = 5.0f;
            swordEnergyGain = 2.0f;

            if (animFrame1 >= 1 && animFrame1 <= 2)
            {
                swordW = 140.0f;
                swordH = 120.0f;
                swordOffsetY = 10.0f;
                swordGapX = -15.0f;
                swordWindowActive = true;
            }
            else if (animFrame1 >= 3 && animFrame1 <= 4)
            {
                swordW = 200.0f;
                swordH = 200.0f;
                swordOffsetY = 0.0f;
                swordGapX = 10.0f;
                swordWindowActive = true;
            }
            else if (animFrame1 >= 5 && animFrame1 <= 6)
            {
                swordW = 140.0f;
                swordH = 140.0f;
                swordOffsetY = 55.0f;
                swordGapX = 0.0f;
                swordWindowActive = true;
            }
        }
        else if (activeMove == nsrMoves.Special1)
        {
            swordDamage = 7.0f;
            swordEnergyGain = 3.0f;
            swordWindowActive = (animFrame1 >= 4 && animFrame1 <= 8);

            if (isPlasmaPiercer)
            {
                isSpearSpecial1Box = true;
                swordW = 55.0f;
                swordH = 45.0f;
            }
            else
            {
                centerOnPlayer = true;
                swordW = 240.0f;
                swordH = 220.0f;
            }
        }
        else if (activeMove == nsrMoves.Special2)
        {
            centerOnPlayer = true;
            swordW = 240.0f;
            swordH = 220.0f;
            swordDamage = 7.0f;
            swordEnergyGain = 3.0f;
            swordWindowActive = (animFrame1 >= 4 && animFrame1 <= 8);
        }
        else if (activeMove == nsrMoves.Ultimate)
        {
            swordW = 240.0f;
            swordH = 90.0f;
            swordOffsetY = 55.0f;
            swordGapX = 0.0f;
            swordDamage = 0.0f; // El 30% de vida máxima se aplica en la cinemática al fotograma >= 30
            swordEnergyGain = 0.0f;
            swordWindowActive = (animFrame1 >= 4 && animFrame1 <= 8);
        }
    }
    else
    {
        SwordHitbox.SetActive(false);
        SwordHitApplied = false;
    }

    if (swordWindowActive)
    {
        float sHitX = 0.0f;
        float sHitY = 0.0f;

        if (isSpearSpecial1Box)
        {
            // Ajustes de la cajita de estocada para PP_Special1:
            // - Mirando a la derecha (FlipX == false): negativo mueve más a la izquierda
            // - Mirando a la izquierda (FlipX == true): positivo mueve más a la derecha (más pegado a la lanza)
            float rightSpearSp1ShiftX = 250.0f;
            float leftSpearSp1ShiftX  = -200.0f;
            float spearSp1OffsetY     = 135.0f;

            sHitX = FlipX
                        ? (PosPtr->x - swordW - 5.0f + leftSpearSp1ShiftX)
                        : (PosPtr->x + 115.0f + 5.0f + rightSpearSp1ShiftX);
            sHitY = PosPtr->y + spearSp1OffsetY;
        }
        else if (isPlasmaPiercer)
        {
            swordW = 55.0f;
            swordH = 75.0f;

            // Ajustes del cuadradito de 55x45 para la punta de la lanza
            float rightSpearShiftX = 250.0f;   // +X mueve más a la derecha al mirar a la derecha (FlipX == false)
            float leftSpearShiftX  = -200.0f;     // +X mueve más a la derecha al mirar a la izquierda (FlipX == true)
            float spearOffsetY     = 140.0f;   // Altura en Y desde PosPtr->y

            sHitX = FlipX
                        ? (PosPtr->x - swordW - 5.0f + leftSpearShiftX)
                        : (PosPtr->x + 115.0f + 5.0f + rightSpearShiftX);
            sHitY = PosPtr->y + spearOffsetY;
        }
        else if (isSwordNormal1Box)
        {
            // Barra completa (200x32) para Normal1 de la espada:
            float rightSwordShiftX  = 0.0f;
            float rightSwordOffsetY = 120.0f;

            float leftSwordShiftX   = 40.0f;
            float leftSwordOffsetY  = 120.0f;

            sHitX = FlipX
                        ? (PosPtr->x - swordW - 5.0f + leftSwordShiftX)
                        : (PosPtr->x + 115.0f + 5.0f + rightSwordShiftX);
            sHitY = FlipX
                        ? (PosPtr->y + leftSwordOffsetY)
                        : (PosPtr->y + rightSwordOffsetY);
        }
        else if (centerOnPlayer)
        {
            sHitX = (PosPtr->x + 57.5f) - (swordW * 0.5f);
            sHitY = (PosPtr->y + 100.0f) - (swordH * 0.5f);
        }
        else
        {
            sHitX = FlipX
                        ? (PosPtr->x - swordW - swordGapX)
                        : (PosPtr->x + 115.0f + swordGapX);
            sHitY = PosPtr->y + swordOffsetY;
        }

        SwordHitbox = Hitbox(sHitX, sHitY, swordW, swordH, true);

        if (!SwordHitApplied && SwordHitbox.CheckCollision(targetHurtboxRect))
        {
            if (activeMove == nsrMoves.Ultimate)
            {
                UltimateHitConnected = true;
            }
            if (onDealDamage) onDealDamage(swordDamage, swordEnergyGain);
            SwordHitApplied = true;
        }
    }
    else
    {
        SwordHitbox.SetActive(false);
    }
}

void Combat::DrawPlayer(bool drawStunned)
{
    if (P == nullptr) return;

    if (drawStunned)
    {
        Move* standing = P->GetMoveBase().Standing;
        if (standing == nullptr) return;
        PlayerCombat.SetCurrentMove(standing);
        if (!PlayerCombat.ValidateMove()) return;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, false, true);
        return;
    }

    if (PlayerCombat.ValidateMove())
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, false, true);
    }
}

void Combat::OnWeaponSwapped()
{
    if (P == nullptr) return;

    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    PlayerCombat.SetPrevMove(nullptr);
    PlayerCombat.SetCurrentMove(nullptr);

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    *OffSet1Ptr = *PosPtr;
    *OffSet2Ptr = *PosPtr;

    IsBackward = false;
    PunchActiveTimer = 0.0f;
    PunchHitApplied = false;
    PunchHitbox.SetActive(false);

    LastSwordMove = nullptr;
    SwordHitApplied = false;
    SwordHitbox.SetActive(false);

    BufferedNext = nullptr;
    AttackBufferedInCurrentMove = false;

    PreCastFreezeTimer = 0.0f;
    PendingUltimateStart = false;
    IsExecutingUltimate = false;
    UltimateHitConnected = false;
    UltimateFreezeTimer = 0.0f;

    P->SetIsAttack(false);
}

void Combat::UpdateMoveBasePlayer1()
{
    MoveSetBase base = P->GetMoveBase();
    Move* current = PlayerCombat.GetCurrentMove();

    const bool moveLeft  = IsKeyDown(Controls.left);
    const bool moveRight = IsKeyDown(Controls.right);
    const bool moveUp    = IsKeyDown(Controls.up);
    const bool moveDown  = IsKeyDown(Controls.down);

    float now = (float)GetTime();
    if (IsKeyPressed(Controls.punch))    LastPunchPressTime = now;
    if (IsKeyPressed(Controls.backward)) LastBackwardPressTime = now;

    const float simultaneousWindow = 0.16f;
    bool pressedTogether =
        ((IsKeyPressed(Controls.punch) && (now - LastBackwardPressTime) <= simultaneousWindow) ||
         (IsKeyPressed(Controls.backward) && (now - LastPunchPressTime) <= simultaneousWindow));

    if (pressedTogether && !IsShielding && P->GetShieldEnergy() > 0)
    {
        IsShielding = true;
        IsBackward = false;
        P->SetIsAttack(false);
        Move* standing = base.Standing;
        if (standing != nullptr)
        {
            PlayerCombat.SetCurrentMove(standing);
        }
        return;
    }

    if (IsShielding)
    {
        if (moveLeft || moveRight || moveUp || moveDown || IsKeyPressed(Controls.backward))
        {
            TriggerDirectionalBackwardInShield(moveLeft, moveRight, moveUp, moveDown);
            return;
        }
        if (IsKeyPressed(Controls.weaponAttack) || IsKeyPressed(Controls.punch))
        {
            IsShielding = false;
        }
        else
        {
            Move* standing = base.Standing;
            if (standing != nullptr)
            {
                PlayerCombat.SetCurrentMove(standing);
                if (PlayerCombat.ValidateMove())
                {
                    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, false, true);
                }
            }
            return;
        }
    }
    
    // Evita que P->GetIsAttack() quede colgado si ya no está ejecutando Punch ni BackWard
    if (P->GetIsAttack() && current != base.Punch && current != base.BackWard)
    {
        P->SetIsAttack(false);
        PunchActiveTimer = 0.0f;
        PunchHitApplied = false;
        PunchHitbox.SetActive(false);
    }

    if (P->GetIsAttack() || IsBackward)
    {
        if (current == base.Punch)
        {
            if (PlayerCombat.GetAnimState().CurrentFrame1 >= base.Punch->GetAnimation1()->totalFrames - 1)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
                IsBackward = false;
                P->SetIsAttack(false);
                PunchActiveTimer = 0.0f;
                PunchHitApplied = false;
                PunchHitbox.SetActive(false);
                return;
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }

        if (current == base.BackWard)
        {
            const bool hasHorizontal = (moveLeft != moveRight);
            const bool hasVertical   = (moveUp != moveDown);

            float vx = 0.0f;
            float vy = 0.0f;

            if (hasHorizontal)
            {
                vx = moveLeft ? -DashVelocity.x : DashVelocity.x;
            }
            else if (!hasVertical)
            {
                vx = FlipX ? DashVelocity.x : -DashVelocity.x;
            }

            if (hasVertical)
            {
                vy = moveUp ? -DashVelocity.y : DashVelocity.y;
            }

            if (vx != 0.0f && vy != 0.0f)
            {
                const float invSqrt2 = 0.70710678f;
                vx *= invSqrt2;
                vy *= invSqrt2;
            }

            const float backwardSpeedScale = 2.2f;
            PosPtr->x += vx * backwardSpeedScale;
            PosPtr->y += vy * backwardSpeedScale;

            if (PlayerCombat.GetAnimState().CurrentFrame1 >= base.BackWard->GetAnimation1()->totalFrames - 1)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
                IsBackward = false;
                P->SetIsAttack(false);
                return;
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }
    }

    if (IsKeyPressed(Controls.punch))
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        PlayerCombat.SetCurrentMove(base.Punch);
        if (!PlayerCombat.ValidateMove()) return;

        if (moveLeft && !moveRight)      FlipX = true;
        else if (moveRight && !moveLeft) FlipX = false;

        PunchActiveTimer = 0.0f;
        PunchHitApplied = false;
        PunchHitbox.SetActive(false);

        P->SetIsAttack(true);
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
        return;
    }

    if (IsKeyPressed(Controls.backward))
    {
        if (current != base.BackWard)
        {
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        }

        PlayerCombat.SetCurrentMove(base.BackWard);
        if (!PlayerCombat.ValidateMove()) return;

        IsBackward = true;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
        return;
    }

    Move* nextMove = base.Standing;
    float dx = 0.0f;
    float dy = 0.0f;

    if (moveLeft)  dx -= (float)GetScreenWidth() / 150.0f;
    if (moveRight) dx += (float)GetScreenWidth() / 150.0f;
    if (moveUp)    dy -= (float)GetScreenHeight() / 80.0f;
    if (moveDown)  dy += (float)GetScreenHeight() / 80.0f;

    const bool hasHorizontal = (moveLeft != moveRight);
    const bool hasVertical   = (moveUp != moveDown);

    if (hasHorizontal)
    {
        FlipX = moveLeft;
        nextMove = base.Walk;
    }
    else if (hasVertical)
    {
        nextMove = moveUp ? base.WalkUP : base.WalkDown;
    }

    if (dx != 0.0f && dy != 0.0f)
    {
        const float invSqrt2 = 0.70710678f;
        dx *= invSqrt2;
        dy *= invSqrt2;
    }

    if (current != nextMove)
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    }

    PlayerCombat.SetCurrentMove(nextMove);
    if (!PlayerCombat.ValidateMove()) return;

    if (PlayerCombat.GetAnimState().CurrentFrame1 == nextMove->GetAnimation1()->totalFrames - 1)
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    }

    PosPtr->x += dx;
    PosPtr->y += dy;
    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
}

void Combat::UpdateMoveNSRPlayer1()
{
    static const float normalChainWindow = 0.80f;      // Base para normales (0.8s)
    static const float specialChainWindow = 1.00f;     // Tras detectar/ejecutar un especial (1.0s)
    static const float normalRechainCooldown = 0.75f;  // Cooldown tras Normal2 sin especial o encadenamiento inválido
    static const float finisherRecoveryTime = 1.50f;   // Tiempo sin poder atacar tras rematar el combo
    static const int cancelPercent = 50;

    float dt = GetFrameTime();

    if (NormalChainCooldownTimer > 0.0f)
    {
        NormalChainCooldownTimer -= dt;
        if (NormalChainCooldownTimer < 0.0f) NormalChainCooldownTimer = 0.0f;
    }

    // Si el atacante acaba de cerrar un combo con remate final, bloquea cualquier ataque hasta que pase el cooldown
    if (ComboRecoveryTimer > 0.0f)
    {
        ComboRecoveryTimer -= dt;
        if (ComboRecoveryTimer < 0.0f) ComboRecoveryTimer = 0.0f;

        DirBuffer.clear();
        BufferedNext = nullptr;
        AttackBufferedInCurrentMove = false;

        MoveSetBase base = P->GetMoveBase();
        Move* current = PlayerCombat.GetCurrentMove();
        const bool moveLeft  = IsKeyDown(Controls.left);
        const bool moveRight = IsKeyDown(Controls.right);
        const bool moveUp    = IsKeyDown(Controls.up);
        const bool moveDown  = IsKeyDown(Controls.down);

        Move* nextMove = base.Standing;
        float dx = 0.0f;
        float dy = 0.0f;

        if (moveLeft)  dx -= (float)GetScreenWidth() / 150.0f;
        if (moveRight) dx += (float)GetScreenWidth() / 150.0f;
        if (moveUp)    dy -= (float)GetScreenHeight() / 80.0f;
        if (moveDown)  dy += (float)GetScreenHeight() / 80.0f;

        const bool hasHorizontal = (moveLeft != moveRight);
        const bool hasVertical   = (moveUp != moveDown);

        if (hasHorizontal)
        {
            FlipX = moveLeft;
            nextMove = base.Walk;
        }
        else if (hasVertical)
        {
            nextMove = moveUp ? base.WalkUP : base.WalkDown;
        }

        if (dx != 0.0f && dy != 0.0f)
        {
            const float invSqrt2 = 0.70710678f;
            dx *= invSqrt2;
            dy *= invSqrt2;
        }

        if (current != nextMove)
        {
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        }

        PlayerCombat.SetCurrentMove(nextMove);
        if (PlayerCombat.ValidateMove())
        {
            if (PlayerCombat.GetAnimState().CurrentFrame1 == nextMove->GetAnimation1()->totalFrames - 1)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
            }
            PosPtr->x += dx;
            PosPtr->y += dy;
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
        }
        return;
    }

    Weapon* activeWeapon = (P->GetActualWeapon() == Weapon1) ? P->GetWeapon1() : P->GetWeapon2();
    if (activeWeapon == nullptr)
    {
        AttackBufferedInCurrentMove = false;
        ComboStep = 0;
        SpecialCount = 0;
        ChainWindowTimer = 0.0f;
        LastSpecialWeapon = nullptr;
        UsedTwoWeaponExtension = false;
        ComboFinisherTriggered = false;
        PendingUltimateStart = false;
        PreCastFreezeTimer = 0.0f;
        IsExecutingUltimate = false;
        UpdateMoveBasePlayer1();
        return;
    }

    if (IsBackward)
    {
        AttackBufferedInCurrentMove = false;
        ComboStep = 0;
        SpecialCount = 0;
        ChainWindowTimer = 0.0f;
        LastSpecialWeapon = nullptr;
        UsedTwoWeaponExtension = false;
        ComboFinisherTriggered = false;
        PendingUltimateStart = false;
        PreCastFreezeTimer = 0.0f;
        IsExecutingUltimate = false;
        UpdateMoveBasePlayer1();
        return;
    }

    MoveSetWeapons nsr = activeWeapon->GetMoveSet();
    const bool isPlasmaPiercer = (activeWeapon->GetWeaponName() == "PlasmaPiercer");
    float now = (float)GetTime();

    if (ChainWindowTimer > 0.0f)
    {
        ChainWindowTimer -= dt;
        if (ChainWindowTimer < 0.0f) ChainWindowTimer = 0.0f;
    }

    const bool moveLeft  = IsKeyDown(Controls.left);
    const bool moveRight = IsKeyDown(Controls.right);

    float dirBufferWindow = (ChainWindowTimer > 0.0f) ? ChainWindowTimer : normalChainWindow;
    while (!DirBuffer.empty() && (now - DirBuffer.front().time) > dirBufferWindow)
    {
        DirBuffer.pop_front();
    }

    KeyboardKey fwdKey  = FlipX ? Controls.left : Controls.right;
    KeyboardKey backKey = FlipX ? Controls.right : Controls.left;

    if (IsKeyPressed(fwdKey))        DirBuffer.push_back({1, now});
    if (IsKeyPressed(backKey))       DirBuffer.push_back({2, now});
    if (IsKeyPressed(Controls.down)) DirBuffer.push_back({3, now});
    if (IsKeyPressed(Controls.up))   DirBuffer.push_back({4, now});

    while (DirBuffer.size() > 10) DirBuffer.pop_front();

    auto hasSequence = [&](int a, int b, int c) -> bool {
        int step = 0;
        for (const auto& item : DirBuffer)
        {
            if ((now - item.time) > dirBufferWindow) continue;
            if (step == 0 && item.dir == a)      step = 1;
            else if (step == 1 && item.dir == b) step = 2;
            else if (step == 2 && item.dir == c) return true;
        }
        return false;
    };

    auto hasUltimateSequence = [&]() -> bool {
        int step = 0;
        for (const auto& item : DirBuffer)
        {
            if ((now - item.time) > 1.25f) continue;
            if (step == 0 && item.dir == 3)      step = 1; // Abajo
            else if (step == 1 && item.dir == 2) step = 2; // Atrás
            else if (step == 2 && item.dir == 3) step = 3; // Abajo
            else if (step == 3 && item.dir == 1) return true; // Adelante
        }
        return false;
    };

    auto isSpecialMove = [&](Move* mv) -> bool {
        if (mv == nullptr) return false;
        const std::string name = mv->GetAtName();
        return (name == "CrimsonOrbit" || name == "NeonBurst" || name == "PP_Special1" || name == "PP_Special2");
    };

    auto isNormal1Move = [&](Move* mv) -> bool {
        if (mv == nullptr) return false;
        const std::string name = mv->GetAtName();
        return (name == "Thrust" || name == "PP_Normal1");
    };

    auto isNormal2Move = [&](Move* mv) -> bool {
        if (mv == nullptr) return false;
        const std::string name = mv->GetAtName();
        return (name == "RotaryCut" || name == "PP_Normal2");
    };

    auto resolveSpecialFromBuffer = [&]() -> Move* {
        if (isPlasmaPiercer)
        {
            if (hasSequence(1, 2, 1) && nsr.Special2 != nullptr) return nsr.Special2;
            if (hasSequence(1, 3, 1) && nsr.Special1 != nullptr) return nsr.Special1;
            return nullptr;
        }
        if (hasSequence(1, 3, 1) && nsr.Special1 != nullptr) return nsr.Special1;
        if (hasSequence(1, 2, 1) && nsr.Special2 != nullptr) return nsr.Special2;
        return nullptr;
    };

    auto configureMoveVisuals = [&](Move* mv, bool flip) {
        if (mv == nullptr) return;
        float dirSign = flip ? -1.0f : 1.0f;

        DepthSwapStart = 0;
        DepthSwapEnd   = 0;
        *OffSet1Ptr    = *PosPtr;
        *OffSet2Ptr    = *PosPtr;

        auto applyLayerOffset = [&](Vector2& layerPos, float baseX, float baseY, float flipXOff, float flipYOff) {
            layerPos.x = PosPtr->x + (baseX * dirSign) + (flip ? flipXOff : 0.0f);
            layerPos.y = PosPtr->y + baseY + (flip ? flipYOff : 0.0f);
        };

        const std::string moveName = mv->GetAtName();

        if (moveName == "PP_Normal1")
        {
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            applyLayerOffset(*OffSet1Ptr, -152.0f, -125.0f, -418.0f, 3.0f);
        }
        else if (moveName == "PP_Normal2")
        {
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            applyLayerOffset(*OffSet1Ptr, -165.0f, -99.0f, -382.0f, 2.0f);
        }
        else if (moveName == "PP_Special1")
        {
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            applyLayerOffset(*OffSet1Ptr, -120.0f, 97.0f, -350.0f, 0.0f);
        }
        else if (moveName == "PP_Special2")
        {
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            applyLayerOffset(*OffSet1Ptr, -145.0f, 30.0f, -525.0f, 3.0f);
        }
        else if (moveName == "Thrust")
        {
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            applyLayerOffset(*OffSet1Ptr, 5.0f, 125.0f, -150.0f, -0.0f);
        }
        else if (moveName == "RotaryCut")
        {
            DepthSwapStart = 3;
            DepthSwapEnd   = 12;
            applyLayerOffset(*OffSet1Ptr, -170.0f, -90.0f, -350.0f, -3.0f);
        }
        else if (moveName == "CrimsonOrbit")
        {
            DepthSwapStart = 4;
            DepthSwapEnd   = 10;
            applyLayerOffset(*OffSet1Ptr, -40.0f, -70.0f, -210.0f, 1.0f);
            applyLayerOffset(*OffSet2Ptr, 90.0f, -10.0f, 0.0f, 0.0f);
        }
        else if (moveName == "NeonBurst")
        {
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            applyLayerOffset(*OffSet1Ptr, -200.0f, -10.0f, -260.0f, 5.0f);
            applyLayerOffset(*OffSet2Ptr, 100.0f, 0.0f, -125.0f, 0.0f);
        }
        else if (moveName == "PiercedByLight")
        {
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            applyLayerOffset(*OffSet1Ptr, -7.0f, 123.0f, -170.0f, 1.0f);
            applyLayerOffset(*OffSet2Ptr, 0.0f, 200.0f, 0.0f, 0.0f);
        }
    };

    auto isValidChain = [&](Move* from, Move* to) -> bool {
        if (from == nullptr || to == nullptr) return false;
        if (isNormal1Move(to)) return false;
        return from->CanChainInto(to->GetAtName());
    };

    auto resolveNextComboMove = [&](Move* curr, int stepNow) -> Move* {
        if (curr == nullptr || ChainWindowTimer <= 0.0f || ComboFinisherTriggered) return nullptr;

        if (stepNow == 1 && isNormal1Move(curr) && NormalChainCooldownTimer <= 0.0f)
        {
            return isValidChain(curr, nsr.Normal2) ? nsr.Normal2 : nullptr;
        }

        if (stepNow == 2 && isNormal2Move(curr))
        {
            Move* sp = resolveSpecialFromBuffer();
            if (!isValidChain(curr, sp))
            {
                NormalChainCooldownTimer = normalRechainCooldown;
                return nullptr;
            }
            return sp;
        }

        if (stepNow == 3 && isSpecialMove(curr) && NormalChainCooldownTimer <= 0.0f)
        {
            return isValidChain(curr, nsr.Normal2) ? nsr.Normal2 : nullptr;
        }

        if (stepNow == 4 && isNormal2Move(curr))
        {
            Move* sp = resolveSpecialFromBuffer();
            if (!isValidChain(curr, sp))
            {
                NormalChainCooldownTimer = normalRechainCooldown;
                return nullptr;
            }
            return sp;
        }

        if (stepNow == 5 && isSpecialMove(curr) && !UsedTwoWeaponExtension && NormalChainCooldownTimer <= 0.0f)
        {
            if (LastSpecialWeapon != nullptr && activeWeapon != LastSpecialWeapon)
            {
                return isValidChain(curr, nsr.Normal2) ? nsr.Normal2 : nullptr;
            }
            return nullptr;
        }

        if (stepNow == 6 && isNormal2Move(curr))
        {
            Move* sp = resolveSpecialFromBuffer();
            if (!isValidChain(curr, sp))
            {
                NormalChainCooldownTimer = normalRechainCooldown;
                return nullptr;
            }
            return sp;
        }

        return nullptr;
    };

    auto startMove = [&](Move* next, bool allowFlipChange, int nextStep) {
        if (next == nullptr) return;

        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);

        if (allowFlipChange)
        {
            if (moveLeft && !moveRight)      FlipX = true;
            else if (moveRight && !moveLeft) FlipX = false;
        }

        configureMoveVisuals(next, FlipX);

        if (next == nsr.Ultimate)
        {
            ComboFinisherTriggered = true;
            ChainWindowTimer = 0.0f;
            NormalChainCooldownTimer = 0.0f;
        }
        else if (isSpecialMove(next))
        {
            SpecialCount++;
            ChainWindowTimer = specialChainWindow;
            NormalChainCooldownTimer = 0.0f;

            if (nextStep == 3)
            {
                LastSpecialWeapon = activeWeapon;
            }
            else if (nextStep == 5)
            {
                if (LastSpecialWeapon != nullptr && activeWeapon != LastSpecialWeapon)
                {
                    UsedTwoWeaponExtension = true;
                    LastSpecialWeapon = activeWeapon;
                }
                else
                {
                    ComboFinisherTriggered = true;
                    ChainWindowTimer = 0.0f;
                }
            }
            else if (nextStep >= 7 || SpecialCount >= 3)
            {
                ComboFinisherTriggered = true;
                ChainWindowTimer = 0.0f;
            }
        }
        else
        {
            ChainWindowTimer = normalChainWindow;
        }

        ComboStep = nextStep;
        SwordHitApplied = false;
        AttackBufferedInCurrentMove = false;
        PlayerCombat.SetPrevMove(PlayerCombat.GetCurrentMove());
        PlayerCombat.SetCurrentMove(next);
        if (!PlayerCombat.ValidateMove()) return;

        P->SetIsAttack(true);
        BufferedNext = nullptr;

        if (isSpecialMove(next) || next == nsr.Ultimate)
        {
            DirBuffer.clear();
        }
    };

    auto animFinished = [&](Move* mv, const AnimationState& st) -> bool {
        if (mv == nullptr) return true;
        bool f1 = (mv->GetAnimation1() == nullptr) || (st.CurrentFrame1 >= mv->GetAnimation1()->totalFrames - 1);
        bool f2 = (mv->GetAnimation2() == nullptr) || (st.CurrentFrame2 >= mv->GetAnimation2()->totalFrames - 1);
        bool f3 = (mv->GetAnimation3() == nullptr) || (st.CurrentFrame3 >= mv->GetAnimation3()->totalFrames - 1);
        return f1 && f2 && f3;
    };

    // Pausa previa de 0.6s al activar la Ultimate de NeonSwordRed
    if (PreCastFreezeTimer > 0.0f)
    {
        PreCastFreezeTimer -= dt;
        if (PreCastFreezeTimer <= 0.0f)
        {
            PreCastFreezeTimer = 0.0f;
            if (PendingUltimateStart && activeWeapon != nullptr && !isPlasmaPiercer && nsr.Ultimate != nullptr)
            {
                PendingUltimateStart = false;
                IsExecutingUltimate = true;
                UltimateHitConnected = false;
                startMove(nsr.Ultimate, true, 7);
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            }
            else
            {
                PendingUltimateStart = false;
                IsExecutingUltimate = false;
            }
        }
        return;
    }

    // Activación exclusiva de NeonSwordRed con energía llena, sin requerir encadenamiento previo
    if (!isPlasmaPiercer && nsr.Ultimate != nullptr && UltimateReady &&
        !PendingUltimateStart && !IsExecutingUltimate &&
        IsKeyPressed(Controls.weaponAttack) && hasUltimateSequence())
    {
        UltimateReady = false;
        PendingUltimateStart = true;
        PreCastFreezeTimer = 0.30f;
        DirBuffer.clear();
        BufferedNext = nullptr;
        AttackBufferedInCurrentMove = false;
        return;
    }

    Move* current = PlayerCombat.GetCurrentMove();

    if (P->GetIsAttack() && current != nullptr)
    {
        AnimationState state = PlayerCombat.GetAnimState();

        if (isNormal1Move(current) || current == nsr.Ultimate)
        {
            configureMoveVisuals(current, FlipX);
        }

        const bool isCurrentUltimate = (current == nsr.Ultimate);

        if (!ComboFinisherTriggered && !isCurrentUltimate && IsKeyPressed(Controls.weaponAttack))
        {
            AttackBufferedInCurrentMove = true;
        }

        if (!ComboFinisherTriggered && !isCurrentUltimate && AttackBufferedInCurrentMove && BufferedNext == nullptr && ChainWindowTimer > 0.0f && SwordHitApplied)
        {
            Move* candidate = resolveNextComboMove(current, ComboStep);
            if (isValidChain(current, candidate))
            {
                if (isSpecialMove(candidate) && ChainWindowTimer < specialChainWindow)
                {
                    ChainWindowTimer = specialChainWindow;
                }
                BufferedNext = candidate;
            }
            else
            {
                AttackBufferedInCurrentMove = false;
                if (isNormal1Move(current) || isNormal2Move(current))
                {
                    NormalChainCooldownTimer = normalRechainCooldown;
                }
            }
        }

        int total1 = current->GetAnimation1() ? current->GetAnimation1()->totalFrames : 1;
        int cancelFrame = (total1 * cancelPercent) / 100;

        if (!ComboFinisherTriggered && !isCurrentUltimate && BufferedNext != nullptr && ChainWindowTimer > 0.0f && SwordHitApplied && state.CurrentFrame1 >= cancelFrame)
        {
            startMove(BufferedNext, false, ComboStep + 1);
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }

        if (animFinished(current, state))
        {
            if (!ComboFinisherTriggered && !isCurrentUltimate && BufferedNext != nullptr && ChainWindowTimer > 0.0f && SwordHitApplied)
            {
                startMove(BufferedNext, false, ComboStep + 1);
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
                return;
            }

            bool wasFinisher = ComboFinisherTriggered;
            bool endedOnNormal = isNormal1Move(current) || isNormal2Move(current);
            bool endedUltimateWithoutHit = isCurrentUltimate && !UltimateHitConnected;

            IsExecutingUltimate = false;
            UltimateHitConnected = false;

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
            PlayerCombat.SetPrevMove(nullptr);
            PlayerCombat.SetCurrentMove(nullptr);
            DepthSwapStart              = 0;
            DepthSwapEnd                = 0;
            *OffSet1Ptr                 = *PosPtr;
            *OffSet2Ptr                 = *PosPtr;
            BufferedNext                = nullptr;
            AttackBufferedInCurrentMove = false;
            SpecialCount                = 0;
            ComboStep                   = 0;
            ChainWindowTimer            = 0.0f;
            LastSpecialWeapon           = nullptr;
            UsedTwoWeaponExtension      = false;
            ComboFinisherTriggered      = false;
            SwordHitApplied             = false;
            P->SetIsAttack(false);

            if (wasFinisher && !endedUltimateWithoutHit)
            {
                ComboRecoveryTimer = finisherRecoveryTime;
            }
            else if ((endedOnNormal || endedUltimateWithoutHit) && NormalChainCooldownTimer < normalRechainCooldown)
            {
                NormalChainCooldownTimer = normalRechainCooldown;
            }
            return;
        }

        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
        return;
    }

    AttackBufferedInCurrentMove = false;

    if (IsKeyPressed(Controls.weaponAttack) && NormalChainCooldownTimer <= 0.0f && ComboRecoveryTimer <= 0.0f)
    {
        SpecialCount = 0;
        ComboStep = 0;
        LastSpecialWeapon = nullptr;
        UsedTwoWeaponExtension = false;
        ComboFinisherTriggered = false;
        SwordHitApplied = false;

        if (nsr.Normal1 != nullptr)
        {
            startMove(nsr.Normal1, true, 1);
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }
    }

    UpdateMoveBasePlayer1();
}

void Combat::TriggerDirectionalBackwardInShield(bool moveLeft, bool moveRight, bool moveUp, bool moveDown)
{
    if (P == nullptr || !IsShielding) return;
    MoveSetBase base = P->GetMoveBase();
    if (base.BackWard == nullptr || base.BackWard->GetAnimation1() == nullptr) return;

    const bool hasHorizontal = (moveLeft != moveRight);
    const bool hasVertical   = (moveUp != moveDown);

    float vx = 0.0f;
    float vy = 0.0f;

    if (hasHorizontal)
    {
        FlipX = moveLeft;
        vx = moveLeft ? -DashVelocity.x : DashVelocity.x;
    }
    else if (!hasVertical)
    {
        vx = FlipX ? DashVelocity.x : -DashVelocity.x;
    }

    if (hasVertical)
    {
        vy = moveUp ? -DashVelocity.y : DashVelocity.y;
    }

    if (vx != 0.0f && vy != 0.0f)
    {
        const float invSqrt2 = 0.70710678f;
        vx *= invSqrt2;
        vy *= invSqrt2;
    }

    const float backwardSpeedScale = 2.2f;
    PosPtr->x += vx * backwardSpeedScale;
    PosPtr->y += vy * backwardSpeedScale;
    *OffSet1Ptr = *PosPtr;
    *OffSet2Ptr = *PosPtr;

    IsShielding = false;
    IsBackward = true;
    P->SetIsAttack(false);

    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    PlayerCombat.SetCurrentMove(base.BackWard);
    if (PlayerCombat.ValidateMove())
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
    }
}

void Combat::DrawShieldBubble(Color bubbleColor, float shieldRatio) const
{
    if (!IsShielding || PosPtr == nullptr) return;

    float clampedRatio = std::max(0.15f, std::min(1.0f, shieldRatio));
    Vector2 center{ PosPtr->x + 57.5f, PosPtr->y + 100.0f };
    float radius = 92.0f + (24.0f * clampedRatio);

    DrawCircleV(center, radius, Fade(bubbleColor, 0.16f + 0.14f * clampedRatio));
    DrawCircleLinesV(center, radius, Fade(bubbleColor, 0.85f));
    DrawCircleLinesV(center, radius - 3.0f, Fade(WHITE, 0.35f));
}

// ============================================================================
// NOTAS DE IMPLEMENTACION: SISTEMA DE CADENAS DE COMBO (1 Y 2 ARMAS)
// ============================================================================
// 1. Ventanas de encadenamiento (independientes del hitstun del rival):
//    - normalChainWindow  (0.80f): ventana base tras ejecutar un ataque normal
//      (Thrust / PP_Normal1 o RotaryCut / PP_Normal2).
//    - specialChainWindow (1.00f): ventana ampliada a 1 segundo entero tras
//      detectar o ejecutar un ataque especial (CrimsonOrbit, NeonBurst o
//      PP_Special1), para facilitar el siguiente eslabon del combo.
//    - ChainWindowTimer: temporizador activo que descuenta con GetFrameTime()
//      cada frame; si llega a 0.0f sin encadenar, se cierra la cadena.
//
// 2. Estado del combo en Combat (CombatSystem.hpp):
//    - ComboStep: lleva la etapa actual de la secuencia:
//        * Paso 1: Normal 1 (Thrust / PP_Normal1)
//        * Paso 2: Normal 2 (RotaryCut / PP_Normal2)
//        * Paso 3: Special (1 o 2 segun secuencia direccional en DirBuffer)
//        * Paso 4: Normal 2 (RotaryCut / PP_Normal2)
//        * Paso 5: Special (1 o 2 segun secuencia direccional en DirBuffer)
//        * Paso 6 y 7 (extension de 2 armas): Normal 2 -> Special (final absoluto)
//    - LastSpecialWeapon: guarda el puntero al arma con la que se ejecuto el
//      especial previo para comparar si en el Paso 5 se repite arma o se usa
//      un arma distinta.
//    - UsedTwoWeaponExtension: evita que la extension extra de 2 armas se
//      active mas de una vez por combo.
//    - AttackBufferedInCurrentMove: registra si se pulso el boton de ataque
//      durante el movimiento en curso para bufar el siguiente movimiento.
//
// 3. Flujo con 1 arma vs. 2 armas y cambio de arma:
//    - Con 1 arma: N1 -> N2 -> Special -> N2 -> Special y finaliza ahi.
//    - Con 2 armas: si al llegar al Special del Paso 5 el arma activa es
//      distinta a LastSpecialWeapon (y no se ha usado la extension), habilita
//      un N2 extra (Paso 6) y un Special final (Paso 7) como final absoluto.
//      Si repite la misma arma, cierra en el Paso 5.
//    - OnWeaponSwapped(): limpia el movimiento/hitbox/buffer actual al cambiar
//      de arma en medio de un combo, pero conserva ComboStep, ChainWindowTimer,
//      LastSpecialWeapon y UsedTwoWeaponExtension para continuar la cadena.
//    - ForceNeutralOnHitStun(): resetea todo el estado del combo (paso,
//      temporizador, arma del ultimo especial y extension) al recibir stun o
//      forzar neutral.
//
// 4. Encadenamientos cruzados en MoveSetData:
//    - NeonSwordRedMoves y PlasmaPiercerMoves permiten seguimientos tanto dentro
//      de la misma arma como hacia/desde la otra arma (Normal2 <-> Special)
//      para que CanChainInto() no bloquee los cambios de arma mid-combo.
// ============================================================================