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

    Thrust->AddAllowedFollowUp("RotaryCut");
    Thrust->AddAllowedFollowUp("Tear");
    RotaryCut->AddAllowedFollowUp("CrimsonOrbit");
    RotaryCut->AddAllowedFollowUp("NeonBurst");
    RotaryCut->AddAllowedFollowUp("SomberDischarge");
    RotaryCut->AddAllowedFollowUp("PurpleSeal");
    CrimsonOrbit->AddAllowedFollowUp("RotaryCut");
    CrimsonOrbit->AddAllowedFollowUp("Tear");
    NeonBurst->AddAllowedFollowUp("RotaryCut");
    NeonBurst->AddAllowedFollowUp("Tear");

    AllMoves.push_back(Thrust);
    AllMoves.push_back(RotaryCut);
    AllMoves.push_back(CrimsonOrbit);
    AllMoves.push_back(NeonBurst);
    AllMoves.push_back(PiercedByLight);

    return MoveSetWeapons{Thrust, RotaryCut, CrimsonOrbit, NeonBurst, PiercedByLight};
}

MoveSetWeapons MoveSetData::PlasmaPiercerMoves(AssetManager& AssetManager, Vector2* V1, Vector2* V2, Vector2* V3)
{
    Move* DoubleThrown = new Move("Assault", AssetManager.Search("PP_Normal1(Character)"), AssetManager.Search("PP_Normal1(PP)"), nullptr, V1, V2, nullptr);
    Move* Tear = new Move("Tear", AssetManager.Search("PP_Normal2(Character)"), AssetManager.Search("PP_Normal2(PP)"), nullptr, V1, V2, nullptr);
    Move* SomberDischarge = new Move("SomberDischarge", AssetManager.Search("PP_Special1(Character)"), AssetManager.Search("PP_Special1(PP)"), nullptr, V1, V2, nullptr);
    Move* PurpleSeal = new Move("PurpleSeal", AssetManager.Search("PP_Special2(Character)"), AssetManager.Search("PP_Special2(PP)"), nullptr, V1, V2, nullptr);

    DoubleThrown->AddAllowedFollowUp("Tear");
    DoubleThrown->AddAllowedFollowUp("RotaryCut");
    Tear->AddAllowedFollowUp("SomberDischarge");
    Tear->AddAllowedFollowUp("PurpleSeal");
    Tear->AddAllowedFollowUp("CrimsonOrbit");
    Tear->AddAllowedFollowUp("NeonBurst");
    SomberDischarge->AddAllowedFollowUp("Tear");
    SomberDischarge->AddAllowedFollowUp("RotaryCut");
    PurpleSeal->AddAllowedFollowUp("Tear");
    PurpleSeal->AddAllowedFollowUp("RotaryCut");


    AllMoves.push_back(DoubleThrown);
    AllMoves.push_back(Tear);
    AllMoves.push_back(SomberDischarge);
    AllMoves.push_back(PurpleSeal);

    return MoveSetWeapons{DoubleThrown, Tear, SomberDischarge, PurpleSeal, nullptr};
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
    PlayerHurtbox = Hitbox(PlayerPosition.x, PlayerPosition.y, 115.0f, 200.0f, true);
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

int Combat::GetFrameCounterMove() const { return FrameCounterMove; }
bool Combat::GetIsBackward() const { return IsBackward; }
const CombatManager& Combat::GetCombatManager() const { return PlayerCombat; }

const Hitbox& Combat::GetPlayerHurtbox() const { return PlayerHurtbox; }
const Hitbox& Combat::GetPunchHitbox() const { return PunchHitbox; }
const Hitbox& Combat::GetSwordHitbox() const { return SwordHitbox; }

void Combat::ForceNeutralOnHitStunP1()
{
    if (P == nullptr) return;

    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    PlayerCombat.SetPrevMove(nullptr);
    PlayerCombat.SetCurrentMove(nullptr);

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    IsBackward = false;
    PunchActiveTimer = 0.0f;
    PunchHitApplied = false;
    PunchHitbox.SetActive(false);

    LastSwordMove = nullptr;
    SwordHitApplied = false;
    SwordHitbox.SetActive(false);

    CurrentSpecialCounted = false;
    Weapon1SpecialsInCombo = 0;
    Weapon2SpecialsInCombo = 0;

    P->SetIsAttack(false);
}

void Combat::RenderStunnedPoseP1()
{
    if (P == nullptr) return;

    Move* standing = P->GetMoveBase().Standing;
    if (standing == nullptr) return;

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    PlayerCombat.SetCurrentMove(standing);
    if (!PlayerCombat.ValidateMove()) return;
    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
}

void Combat::ForceNeutralOnHitStunP2()
{
    if (P == nullptr) return;

    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    PlayerCombat.SetPrevMove(nullptr);
    PlayerCombat.SetCurrentMove(nullptr);

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    Player2OffSet1 = Player2Position;
    Player2OffSet2 = Player2Position;

    IsBackward = false;
    PunchActiveTimer = 0.0f;
    PunchHitApplied = false;
    PunchHitbox.SetActive(false);

    LastSwordMove = nullptr;
    SwordHitApplied = false;
    SwordHitbox.SetActive(false);

    CurrentSpecialCounted = false;
    Weapon1SpecialsInCombo = 0;
    Weapon2SpecialsInCombo = 0;

    P->SetIsAttack(false);
}

void Combat::RenderStunnedPoseP2()
{
    if (P == nullptr) return;

    Move* standing = P->GetMoveBase().Standing;
    if (standing == nullptr) return;

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    Player2OffSet1 = Player2Position;
    Player2OffSet2 = Player2Position;

    PlayerCombat.SetCurrentMove(standing);
    if (!PlayerCombat.ValidateMove()) return;
    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
}

void Combat::UpdatePlayerHurtbox()
{
    float hurtboxHeight = IsBackward ? 100.0f : 200.0f;
    float hurtboxOffsetY = IsBackward ? 100.0f : 0.0f;
    PlayerHurtbox = Hitbox(PlayerPosition.x, PlayerPosition.y + hurtboxOffsetY, 115.0f, hurtboxHeight, true);
}

void Combat::UpdatePlayerHitboxes(float dt, const Rectangle& targetHurtboxRect, const std::function<void(float)>& onDealDamage)
{
    if (P == nullptr) return;

    // 1. Punch temporal
    Move* currentMove = PlayerCombat.GetCurrentMove();
    Move* basePunch = P->GetMoveBase().Punch;

    if (currentMove != basePunch && !P->GetIsAttack())
    {
        PunchActiveTimer = 0.0f;
        PunchHitApplied = false;
        PunchHitbox.SetActive(false);
    }

    if (IsKeyPressed(KEY_I) && (currentMove == nullptr || currentMove == basePunch))
    {
        PunchActiveTimer = 0.22f;
        PunchHitApplied = false;
    }

    if (PunchActiveTimer > 0.0f)
    {
        PunchActiveTimer -= dt;
        if (PunchActiveTimer < 0.0f)
            PunchActiveTimer = 0.0f;
    }

    bool punchWindowActive = (PunchActiveTimer > 0.0f && PunchActiveTimer < 0.18f);
    PunchHitbox.SetActive(punchWindowActive);
    if (punchWindowActive)
    {
        float hitX = FlipX
                         ? (PlayerPosition.x - PunchHitbox.GetRect().width - 5.0f)
                         : (PlayerPosition.x + 115.0f + 5.0f);
        float hitY = PlayerPosition.y + 100.0f;
        PunchHitbox.UpdatePosition(hitX, hitY, 0.0f, 0.0f);

        if (!PunchHitApplied && PunchHitbox.CheckCollision(targetHurtboxRect))
        {
            if (onDealDamage) onDealDamage(10.0f);
            PunchHitApplied = true;
        }
    }
    else if (PunchActiveTimer == 0.0f)
    {
        PunchHitApplied = false;
    }

    // 2. Hitbox de espada NeonSwordRed
    Weapon* activeWeapon = (P->GetActualWeapon() == Weapon1) ? P->GetWeapon1() : P->GetWeapon2();
    Move* activeMove = PlayerCombat.GetCurrentMove();
    int animFrame1 = PlayerCombat.GetAnimState().CurrentFrame1;

    if (activeMove != LastSwordMove)
    {
        LastSwordMove = activeMove;
        SwordHitApplied = false;
    }

    bool swordWindowActive = false;
    bool centerOnPlayer = false;
    float swordW = 130.0f;
    float swordH = 55.0f;
    float swordOffsetY = 55.0f;
    float swordGapX = 5.0f;
    float swordDamage = 15.0f;

    if (P->GetIsAttack() && activeWeapon != nullptr && activeMove != nullptr)
    {
        MoveSetWeapons nsrMoves = activeWeapon->GetMoveSet();

        if (activeMove == nsrMoves.Normal1)
        { // Thrust
            swordW = 200.0f;
            swordH = 35.0f;
            swordOffsetY = 120.0f;
            swordGapX = 5.0f;
            swordDamage = 15.0f;
            swordWindowActive = (animFrame1 >= 2 && animFrame1 <= 7);
        }
        else if (activeMove == nsrMoves.Normal2)
        { // RotaryCut (trayectoria por frames)
            swordDamage = 20.0f;

            if (animFrame1 >= 1 && animFrame1 <= 2)
            {
                swordW = 140.0f;
                swordH = 120.0f;
                swordOffsetY = 10.0f;
                swordGapX = -15.0f;
                swordWindowActive = true;
            }
            else if (animFrame1 >= 3 && animFrame1 <= 5)
            {
                swordW = 200.0f;
                swordH = 200.0f;
                swordOffsetY = 0.0f;
                swordGapX = 10.0f;
                swordWindowActive = true;
            }
            else if (animFrame1 >= 6 && animFrame1 <= 8)
            {
                swordW = 140.0f;
                swordH = 140.0f;
                swordOffsetY = 55.0f;
                swordGapX = 0.0f;
                swordWindowActive = true;
            }
        }
        else if (activeMove == nsrMoves.Special1)
        { // CrimsonOrbit (efecto circular/envolvente)
            centerOnPlayer = true;
            swordW = 240.0f;
            swordH = 220.0f;
            swordDamage = 25.0f;
            swordWindowActive = (animFrame1 >= 2 && animFrame1 <= 11);
        }
        else if (activeMove == nsrMoves.Special2)
        { // NeonBurst (efecto circular/ráfaga)
            centerOnPlayer = true;
            swordW = 240.0f;
            swordH = 220.0f;
            swordDamage = 28.0f;
            swordWindowActive = (animFrame1 >= 2 && animFrame1 <= 11);
        }
        else if (activeMove == nsrMoves.Ultimate)
        { // PiercedByLight
            swordW = 240.0f;
            swordH = 90.0f;
            swordOffsetY = 55.0f;
            swordGapX = 0.0f;
            swordDamage = 35.0f;
            swordWindowActive = (animFrame1 >= 3 && animFrame1 <= 12);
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

        if (centerOnPlayer)
        {
            sHitX = (PlayerPosition.x + 57.5f) - (swordW * 0.5f);
            sHitY = (PlayerPosition.y + 100.0f) - (swordH * 0.5f);
        }
        else
        {
            sHitX = FlipX
                              ? (PlayerPosition.x - swordW - swordGapX)
                              : (PlayerPosition.x + 115.0f + swordGapX);
            sHitY = PlayerPosition.y + swordOffsetY;
        }

        SwordHitbox = Hitbox(sHitX, sHitY, swordW, swordH, true);

        if (!SwordHitApplied && SwordHitbox.CheckCollision(targetHurtboxRect))
        {
            if (onDealDamage) onDealDamage(swordDamage);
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

void Combat::UpdateMoveBasePlayer1()
{
    if (P == nullptr) return;

    MoveSetBase base = P->GetMoveBase();
    Move* current = PlayerCombat.GetCurrentMove();

    const bool moveLeft  = IsKeyDown(KEY_A);
    const bool moveRight = IsKeyDown(KEY_D);
    const bool moveUp    = IsKeyDown(KEY_W);
    const bool moveDown  = IsKeyDown(KEY_S);

    const float walkSpeedX = (float)GetScreenWidth() / 150.0f;
    const float walkSpeedY = (float)GetScreenHeight() / 80.0f;
    const float dashSpeedX = (float)GetScreenWidth() / 95.0f;
    const float dashSpeedY = (float)GetScreenHeight() / 65.0f;

    // 1. Estados activos: Punch o BackWard
    if (P->GetIsAttack() || IsBackward)
    {
        if (current == base.Punch && base.Punch != nullptr && base.Punch->GetAnimation1() != nullptr)
        {
            int lastFrame = base.Punch->GetAnimation1()->totalFrames - 1;

            if (PlayerCombat.GetAnimState().CurrentFrame1 >= lastFrame)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
                PlayerCombat.SetPrevMove(nullptr);
                PlayerCombat.SetCurrentMove(nullptr);
                IsBackward = false;
                P->SetIsAttack(false);
                return;
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false);
            return;
        }

        if (current == base.BackWard && base.BackWard != nullptr && base.BackWard->GetAnimation1() != nullptr)
        {
            if (moveLeft)       FlipX = true;
            else if (moveRight) FlipX = false;

            float dx = 0.0f;
            float dy = 0.0f;

            if (moveLeft)  dx -= dashSpeedX;
            if (moveRight) dx += dashSpeedX;
            if (moveUp)    dy -= dashSpeedY;
            if (moveDown)  dy += dashSpeedY;

            // Si no se pulsa dirección explícita, retrocede en sentido contrario a FlipX
            if (dx == 0.0f && dy == 0.0f)
            {
                dx = FlipX ? dashSpeedX : -dashSpeedX;
            }
            else if (dx != 0.0f && dy != 0.0f)
            {
                const float invSqrt2 = 0.70710678f;
                dx *= invSqrt2;
                dy *= invSqrt2;
            }

            PlayerPosition.x += dx;
            PlayerPosition.y += dy;

            int lastFrame = base.BackWard->GetAnimation1()->totalFrames - 1;
            if (PlayerCombat.GetAnimState().CurrentFrame1 >= lastFrame)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
                PlayerCombat.SetPrevMove(nullptr);
                PlayerCombat.SetCurrentMove(nullptr);
                IsBackward = false;
                P->SetIsAttack(false);
                return;
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false);
            return;
        }

        // Si estaba marcado como atacando/retrocediendo pero el movimiento ya no coincide
        IsBackward = false;
        P->SetIsAttack(false);
    }

    // 2. Disparadores de nuevas acciones (Punch con I / BackWard con O)
    if (IsKeyPressed(KEY_I) && base.Punch != nullptr)
    {
        if (current != nullptr && current != base.Punch)
        {
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        }

        if (moveLeft)       FlipX = true;
        else if (moveRight) FlipX = false;

        PlayerCombat.SetPrevMove(nullptr);
        PlayerCombat.SetCurrentMove(base.Punch);
        if (!PlayerCombat.ValidateMove()) return;

        P->SetIsAttack(true);
        IsBackward = false;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false);
        return;
    }

    if (IsKeyPressed(KEY_O) && base.BackWard != nullptr)
    {
        if (current != nullptr && current != base.BackWard)
        {
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        }

        if (moveLeft)       FlipX = true;
        else if (moveRight) FlipX = false;

        PlayerCombat.SetPrevMove(nullptr);
        PlayerCombat.SetCurrentMove(base.BackWard);
        if (!PlayerCombat.ValidateMove()) return;

        IsBackward = true;
        P->SetIsAttack(false);
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false);
        return;
    }

    // 3. Movimiento base (recto y diagonal) o estado neutro (Standing)
    Move* nextMove = base.Standing;
    float dx = 0.0f;
    float dy = 0.0f;

    if (moveLeft)  dx -= walkSpeedX;
    if (moveRight) dx += walkSpeedX;
    if (moveUp)    dy -= walkSpeedY;
    if (moveDown)  dy += walkSpeedY;

    const bool hasHorizontal = (moveLeft != moveRight);
    const bool hasVertical   = (moveUp != moveDown);

    if (hasHorizontal)
    {
        FlipX = moveLeft;
        nextMove = base.Walk;
    }
    else if (hasVertical)
    {
        if (moveUp) nextMove = base.WalkUP;
        else        nextMove = base.WalkDown;
    }

    if (dx != 0.0f && dy != 0.0f)
    {
        const float invSqrt2 = 0.70710678f;
        dx *= invSqrt2;
        dy *= invSqrt2;
    }

    if (nextMove == nullptr) return;

    if (current != nextMove)
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        PlayerCombat.SetCurrentMove(nextMove);
        if (!PlayerCombat.ValidateMove()) return;
    }

    if (nextMove->GetAnimation1() != nullptr)
    {
        int lastFrame = nextMove->GetAnimation1()->totalFrames - 1;
        if (PlayerCombat.GetAnimState().CurrentFrame1 >= lastFrame)
        {
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        }
    }

    PlayerPosition.x += dx;
    PlayerPosition.y += dy;
    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false);
}

bool Combat::HasRecentSequence(const std::deque<DirEntry>& DB, int Count, InputDir D0, InputDir D1, InputDir D2, InputDir D3, InputDir D4, InputDir D5)
{
    if(Count < 1 || Count > 6) return false;
    if(DB.size() < Count) return false;

    InputDir sequence[6] = {D0, D1, D2, D3, D4, D5};
    int targetIndex = Count - 1; // Empezamos buscando la última dirección de la secuencia

    for (int i = DB.size() - 1; i >= 0; --i)
    {
        if (DB[i].Dir == sequence[targetIndex])
        {
            targetIndex--;
            if (targetIndex < 0)
            {
                return true; // Se encontraron todas las direcciones en orden
            }
        }
    }

    return false;

}

//Player1
void Combat::VisualSettingsP1(int DepthStart, int DepthEnd,  float Rtation, int Cancel, Vector2 V1, Vector2 V2, Vector2 V3)
{
    DepthSwapStart = DepthStart;
    DepthSwapEnd = DepthEnd;
    Rotation = Rtation;
    CancelFrame = Cancel;
    if(V1.x != 0)PlayerPosition.x = PlayerPosition.x + V1.x;
    if(V2.x != 0)PlayerOffSet1.x = PlayerPosition.x + V2.x;
    if(V3.x != 0)PlayerOffSet2.x = PlayerPosition.x + V3.x;

    if(V1.y != 0){PlayerPosition.y = PlayerPosition.y + V1.y;}
    if(V2.y != 0){PlayerOffSet1.y = PlayerPosition.y + V2.y;}
    if(V3.y != 0){PlayerOffSet2.y = PlayerPosition.y + V3.y;}
}

void Combat::UpdateMoveNSRPlayer1()
{
    static std::deque<DirEntry> DirBuffer;

    Weapon* ActiveWeapon = nullptr;
    if(P->GetActualWeapon() == Weapon1 && P->GetWeapon1()->GetWeaponName() == "NeonSwordRed") ActiveWeapon = P->GetWeapon1();
    else if (P->GetActualWeapon() == Weapon2 && P->GetWeapon2()->GetWeaponName() == "NeonSwordRed") ActiveWeapon = P->GetWeapon2();

    if(ActiveWeapon == nullptr){UpdateMoveBasePlayer1(); return;}
    if(IsBackward){UpdateMoveBasePlayer1(); return;}

    MoveSetWeapons NSR;
    if(ActiveWeapon->GetWeaponName() == "NeonSwordRed") NSR = ActiveWeapon->GetMoveSet();

    static int BufferFrameCounter = 0;

    if(BufferFrameCounter > (float)GetFPS()*BufferWindow)
    {
        DirBuffer.clear();
        BufferFrameCounter = 0;
    }

    Move* RequestedMove = nullptr;

    if(BufferFrameCounter <= (float)GetFPS()*BufferWindow)
    {
        KeyboardKey ForwardKey = KEY_D;
        KeyboardKey BackwardKey = KEY_A;
        if(FlipX)
        {
            ForwardKey = KEY_A;
            BackwardKey = KEY_D;
        }

        if(IsKeyPressed(ForwardKey)) DirBuffer.push_back({Forward});
        if(IsKeyPressed(BackwardKey)) DirBuffer.push_back({Backward});
        if(IsKeyPressed(KEY_W)) DirBuffer.push_back({Up});
        if(IsKeyPressed(KEY_S)) DirBuffer.push_back({Down});

        while(DirBuffer.size() > 8){DirBuffer.pop_front();}

        if(IsKeyPressed(KEY_U))
        {
            if(HasRecentSequence(DirBuffer, 3, Forward, Down, Forward)){RequestedMove = NSR.Special1;}
            else if(HasRecentSequence(DirBuffer, 3, Forward, Backward, Forward)){RequestedMove = NSR.Special2;}
            else if(P->GetIsAttack()){RequestedMove = NSR.Normal2;}
            else{RequestedMove = NSR.Normal1;}
        }
        BufferFrameCounter++;
    }

    static bool Special2TeleportApplied = false;

    if(!P->GetIsAttack() && RequestedMove == NSR.Normal1) //No está atacando o no logró encadenar, entonces reinicia con normal1
    {
        MoveEndOrReset = true;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        PlayerCombat.SetPrevMove(nullptr);
        PlayerCombat.SetCurrentMove(RequestedMove);

        if(IsKeyPressed(KEY_A)) FlipX = true;
        else if(IsKeyPressed(KEY_D)) FlipX = false;

        if(!PlayerCombat.ValidateMove()){UpdateMoveBasePlayer1(); return;}

        SwordHitApplied = false;
        Special2TeleportApplied = false;
        Weapon1SpecialsInCombo = 0;
        Weapon2SpecialsInCombo = 0;
        CurrentSpecialCounted = false;
        DirBuffer.clear();
        BufferFrameCounter = 0;
        P->SetIsAttack(true);

        DepthSwapStart = 0;
        DepthSwapEnd = 0;
        MoveEndOrReset = false;
        Rotation = 0.0f;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        return;
    }

    if(P->GetIsAttack() && PlayerCombat.GetCurrentMove() != nullptr)
    {
        int AnimTotalFrames = 0;
        int CurrentLayerFrame = 0;
        static int CurrentFrame = 0; //puede ser global, pues siempre será menor a los frames totales

        static Vector2 SaveBeforePosition = PlayerPosition;
        static Vector2 SaveBeforeOffset1 = PlayerOffSet1;
        static Vector2 SaveBeforeOffset2 = PlayerOffSet2;

        Move* CurrentMove = PlayerCombat.GetCurrentMove();
        
        if(CurrentMove == NSR.Normal1) 
        {
            SaveBeforePosition = PlayerPosition;
            SaveBeforeOffset1 = PlayerOffSet1;
            SaveBeforeOffset2 = PlayerOffSet2;
            AnimTotalFrames = CurrentMove->GetAnimation1()->totalFrames; 
            if(FlipX){VisualSettingsP1(0, 0, 0, 5, {0, 0}, {-(float)GetScreenWidth()/9.34f, (float)GetScreenHeight()/7.3f}, {0 ,0});}
            else{VisualSettingsP1(0, 0, 0, 5, {0, 0}, {-(float)GetScreenWidth()/250.0f, (float)GetScreenHeight()/7.3f}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame1;
        }
        else if(PlayerCombat.GetCurrentMove() == NSR.Normal2) 
        {
            SaveBeforePosition = PlayerPosition;
            SaveBeforeOffset1 = PlayerOffSet1;
            SaveBeforeOffset2 = PlayerOffSet2;
            AnimTotalFrames = CurrentMove->GetAnimation1()->totalFrames; 
            if(FlipX){VisualSettingsP1(3, 8, 0, 9, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP1(3, 8, 0, 9, {0, 0}, {0, 0}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame1;
        }
        else if(PlayerCombat.GetCurrentMove() == NSR.Special1) 
        {
            SaveBeforePosition = PlayerPosition;
            SaveBeforeOffset1 = PlayerOffSet1;
            SaveBeforeOffset2 = PlayerOffSet2;
            AnimTotalFrames = CurrentMove->GetAnimation3()->totalFrames; 
            if(FlipX){VisualSettingsP1(2, 9, 0, 18, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP1(2, 9, 0, 18, {0, 0}, {0, 0}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame3;
        }
        else if(PlayerCombat.GetCurrentMove() == NSR.Special2) 
        {
            SaveBeforePosition = PlayerPosition;
            SaveBeforeOffset1 = PlayerOffSet1;
            SaveBeforeOffset2 = PlayerOffSet2;
            AnimTotalFrames = CurrentMove->GetAnimation1()->totalFrames;
            if(FlipX){VisualSettingsP1(0, 0, 0, 20, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP1(0, 0, 0, 20, {0, 0}, {0, 0}, {0 ,0});} 
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame1;
            float F = PlayerCombat.GetAnimState().CurrentFrame1*PlayerCombat.GetCurrentMove()->GetAnimation1()->frameSpeed;

            if(CurrentLayerFrame == 7 && !Special2TeleportApplied)//no aplico esto en las demas animaciones dado que special 2 es un caso particular donde el personaje se "teletransporta"
            {
                if(FlipX){VisualSettingsP1(0, 0, 0, 20, {-(float)GetScreenWidth()/4.0f, 0}, {-(float)GetScreenWidth()/10.0f, 0}, {-(float)GetScreenWidth()/10.0f ,0});}
                else{VisualSettingsP1(0, 0, 0, 20, {(float)GetScreenWidth()/4.0f, 0}, {(float)GetScreenWidth()/15.0f, 0}, {(float)GetScreenWidth()/10.0f ,0});}
                Special2TeleportApplied = true;
            }
        }
        else{UpdateMoveBasePlayer1(); return;}

        const bool IsCurrentSpecial = (CurrentMove == NSR.Special1 || CurrentMove == NSR.Special2);
        const bool isRequestedSpecial = (RequestedMove == NSR.Special1 || RequestedMove == NSR.Special2);

        int activeWeaponSpecialCount = 0;

        if (IsCurrentSpecial && !CurrentSpecialCounted)
        {
            if (P->GetActualWeapon() == Weapon1) Weapon1SpecialsInCombo++;
            else if (P->GetActualWeapon() == Weapon2) Weapon2SpecialsInCombo++;
            CurrentSpecialCounted = true;
        }

        if (P->GetActualWeapon() == Weapon1){activeWeaponSpecialCount = Weapon1SpecialsInCombo;}
        else if (P->GetActualWeapon() == Weapon2){activeWeaponSpecialCount = Weapon2SpecialsInCombo;}

        if(RequestedMove != nullptr && SwordHitApplied && CurrentLayerFrame >= CancelFrame)
        {
            if (isRequestedSpecial && activeWeaponSpecialCount >= 2)
            {
                MoveEndOrReset = true;
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
                PlayerCombat.SetPrevMove(nullptr);
                PlayerCombat.SetCurrentMove(nullptr);
                DepthSwapStart = 0;
                DepthSwapEnd = 0;
                CancelFrame = 0;
                SwordHitApplied = false;
                Special2TeleportApplied = false;
                Weapon1SpecialsInCombo = 0;
                Weapon2SpecialsInCombo = 0;
                CurrentSpecialCounted = false;
                CurrentFrame = 0;
                DirBuffer.clear();
                BufferFrameCounter = 0;
                P->SetIsAttack(false);
                UpdateMoveBasePlayer1();
                return;
            }

            MoveEndOrReset = false;
            if(CurrentMove->CanChainInto(RequestedMove->GetAtName()))
            {
                MoveEndOrReset = true;
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
                PlayerCombat.SetPrevMove(PlayerCombat.GetCurrentMove());
                PlayerCombat.SetCurrentMove(RequestedMove);
                
                if(!PlayerCombat.ValidateMove())
                {
                    CurrentFrame = 0;
                    Special2TeleportApplied = false;
                    Weapon1SpecialsInCombo = 0;
                    Weapon2SpecialsInCombo = 0;
                    CurrentSpecialCounted = false;
                    P->SetIsAttack(false);
                    UpdateMoveBasePlayer1();
                    return;
                }

                SwordHitApplied = false;
                Special2TeleportApplied = false;
                CurrentSpecialCounted = false;
                CurrentFrame = 0;
                DirBuffer.clear();
                BufferFrameCounter = 0;
            }
        }
        else if (AnimTotalFrames > 0 && CurrentLayerFrame >= AnimTotalFrames - 1)
        {
            MoveEndOrReset = true;
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
            PlayerCombat.SetPrevMove(nullptr);
            PlayerCombat.SetCurrentMove(nullptr);
            DepthSwapStart = 0;
            DepthSwapEnd = 0;
            CancelFrame = 0;
            SwordHitApplied = false;
            Special2TeleportApplied = false;
            Weapon1SpecialsInCombo = 0;
            Weapon2SpecialsInCombo = 0;
            CurrentSpecialCounted = false;
            CurrentFrame = 0;
            DirBuffer.clear();
            BufferFrameCounter = 0;
            P->SetIsAttack(false);
            UpdateMoveBasePlayer1();
            return;
        }
        
        MoveEndOrReset = false;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        CurrentFrame++;

        if (!(CurrentMove == NSR.Special2 && Special2TeleportApplied && CurrentLayerFrame >= 7))
        {
            PlayerPosition = SaveBeforePosition;
            PlayerOffSet1 = SaveBeforeOffset1;
            PlayerOffSet2 = SaveBeforeOffset2;
        }

        return;
    }
    else{UpdateMoveBasePlayer1(); return;}
    
}

void Combat::UpdateMovePPlayer1()
{
     static std::deque<DirEntry> DirBuffer;

    Weapon* ActiveWeapon = nullptr;
    if(P->GetActualWeapon() == Weapon1 && P->GetWeapon1()->GetWeaponName() == "PlasmaPiercer") ActiveWeapon = P->GetWeapon1();
    else if (P->GetActualWeapon() == Weapon2 && P->GetWeapon2()->GetWeaponName() == "PlasmaPiercer") ActiveWeapon = P->GetWeapon2();

    if(ActiveWeapon == nullptr){UpdateMoveBasePlayer1(); return;}
    if(IsBackward){UpdateMoveBasePlayer1(); return;}

    MoveSetWeapons PP;
    if(ActiveWeapon->GetWeaponName() == "PlasmaPiercer") PP = ActiveWeapon->GetMoveSet();

    static int BufferFrameCounter = 0;

    if(BufferFrameCounter > (float)GetFPS()*BufferWindow)
    {
        DirBuffer.clear();
        BufferFrameCounter = 0;
    }

    Move* RequestedMove = nullptr;

    if(BufferFrameCounter <= (float)GetFPS()*BufferWindow)
    {
        KeyboardKey ForwardKey = KEY_D;
        KeyboardKey BackwardKey = KEY_A;
        if(FlipX)
        {
            ForwardKey = KEY_A;
            BackwardKey = KEY_D;
        }

        if(IsKeyPressed(ForwardKey)) DirBuffer.push_back({Forward});
        if(IsKeyPressed(BackwardKey)) DirBuffer.push_back({Backward});
        if(IsKeyPressed(KEY_W)) DirBuffer.push_back({Up});
        if(IsKeyPressed(KEY_S)) DirBuffer.push_back({Down});

        while(DirBuffer.size() > 8){DirBuffer.pop_front();}

        if(IsKeyPressed(KEY_U))
        {
            if(HasRecentSequence(DirBuffer, 3, Backward, Backward, Forward)){RequestedMove = PP.Special1;}
            else if(HasRecentSequence(DirBuffer, 3, Up, Backward, Down)){RequestedMove = PP.Special2;}
            else if(P->GetIsAttack()){RequestedMove = PP.Normal2;}
            else{RequestedMove = PP.Normal1;}
        }
        BufferFrameCounter++;
    }

    if(!P->GetIsAttack() && RequestedMove == PP.Normal1) //No está atacando o no logró encadenar, entonces reinicia con normal1
    {
        MoveEndOrReset = true;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        PlayerCombat.SetPrevMove(nullptr);
        PlayerCombat.SetCurrentMove(RequestedMove);

        if(IsKeyPressed(KEY_A)) FlipX = true;
        else if(IsKeyPressed(KEY_D)) FlipX = false;

        if(!PlayerCombat.ValidateMove()){UpdateMoveBasePlayer1(); return;}

        PiercerHitApplied = false;
        Weapon1SpecialsInCombo = 0;
        Weapon2SpecialsInCombo = 0;
        CurrentSpecialCounted = false;
        DirBuffer.clear();
        BufferFrameCounter = 0;
        P->SetIsAttack(true);

        DepthSwapStart = 0;
        DepthSwapEnd = 0;
        MoveEndOrReset = false;
        Rotation = 0.0f;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        return;
    }

    if(P->GetIsAttack() && PlayerCombat.GetCurrentMove() != nullptr)
    {
        int AnimTotalFrames = 0;
        int CurrentLayerFrame = 0;
        static int CurrentFrame = 0; //puede ser global, pues siempre será menor a los frames totales

        Move* CurrentMove = PlayerCombat.GetCurrentMove();
        
        if(CurrentMove == PP.Normal1) 
        {
            AnimTotalFrames = CurrentMove->GetAnimation1()->totalFrames; 
            if(FlipX){VisualSettingsP1(0, 0, 0, 18, {0, 0}, {-(float)GetScreenWidth()/9.34f, (float)GetScreenHeight()/7.3f}, {0 ,0});}
            else{VisualSettingsP1(0, 0, 0, 18, {0, 0}, {-(float)GetScreenWidth()/250.0f, (float)GetScreenHeight()/7.3f}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame1;
        }
        else if(PlayerCombat.GetCurrentMove() == PP.Normal2) 
        {
            AnimTotalFrames = CurrentMove->GetAnimation1()->totalFrames; 
            if(FlipX){VisualSettingsP1(3, 8, 0, 10, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP1(3, 8, 0, 10, {0, 0}, {0, 0}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame1;
        }
        else if(PlayerCombat.GetCurrentMove() == PP.Special1) 
        {
            AnimTotalFrames = CurrentMove->GetAnimation2()->totalFrames; 
            if(FlipX){VisualSettingsP1(2, 9, 0, 8, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP1(2, 9, 0, 8, {0, 0}, {0, 0}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame2;
        }
        else if(PlayerCombat.GetCurrentMove() == PP.Special2) 
        {
            AnimTotalFrames = CurrentMove->GetAnimation2()->totalFrames;
            if(FlipX){VisualSettingsP1(0, 0, 0, 10, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP1(0, 0, 0, 10, {0, 0}, {0, 0}, {0 ,0});} 
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame2;
        }
        else{UpdateMoveBasePlayer1(); return;}

        const bool IsCurrentSpecial = (CurrentMove == PP.Special1 || CurrentMove == PP.Special2);
        const bool isRequestedSpecial = (RequestedMove == PP.Special1 || RequestedMove == PP.Special2);

        int activeWeaponSpecialCount = 0;

        if (IsCurrentSpecial && !CurrentSpecialCounted)
        {
            if (P->GetActualWeapon() == Weapon1) Weapon1SpecialsInCombo++;
            else if (P->GetActualWeapon() == Weapon2) Weapon2SpecialsInCombo++;
            CurrentSpecialCounted = true;
        }

        if (P->GetActualWeapon() == Weapon1){activeWeaponSpecialCount = Weapon1SpecialsInCombo;}
        else if (P->GetActualWeapon() == Weapon2){activeWeaponSpecialCount = Weapon2SpecialsInCombo;}

        if(RequestedMove != nullptr && PiercerHitApplied && CurrentLayerFrame >= CancelFrame)
        {
            if (isRequestedSpecial && activeWeaponSpecialCount >= 2)
            {
                MoveEndOrReset = true;
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
                PlayerCombat.SetPrevMove(nullptr);
                PlayerCombat.SetCurrentMove(nullptr);
                DepthSwapStart = 0;
                DepthSwapEnd = 0;
                CancelFrame = 0;
                PiercerHitApplied = false;
                Weapon1SpecialsInCombo = 0;
                Weapon2SpecialsInCombo = 0;
                CurrentSpecialCounted = false;
                CurrentFrame = 0;
                DirBuffer.clear();
                BufferFrameCounter = 0;
                P->SetIsAttack(false);
                UpdateMoveBasePlayer1();
                return;
            }

            MoveEndOrReset = false;
            if(CurrentMove->CanChainInto(RequestedMove->GetAtName()))
            {
                MoveEndOrReset = true;
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
                PlayerCombat.SetPrevMove(PlayerCombat.GetCurrentMove());
                PlayerCombat.SetCurrentMove(RequestedMove);
                
                if(!PlayerCombat.ValidateMove())
                {
                    CurrentFrame = 0;
                    Weapon1SpecialsInCombo = 0;
                    Weapon2SpecialsInCombo = 0;
                    CurrentSpecialCounted = false;
                    P->SetIsAttack(false);
                    UpdateMoveBasePlayer1();
                    return;
                }

                PiercerHitApplied = false;
                CurrentSpecialCounted = false;
                CurrentFrame = 0;
                DirBuffer.clear();
                BufferFrameCounter = 0;
            }
        }
        else if (AnimTotalFrames > 0 && CurrentLayerFrame >= AnimTotalFrames - 1)
        {
            MoveEndOrReset = true;
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
            PlayerCombat.SetPrevMove(nullptr);
            PlayerCombat.SetCurrentMove(nullptr);
            DepthSwapStart = 0;
            DepthSwapEnd = 0;
            CancelFrame = 0;
            PiercerHitApplied = false;
            Weapon1SpecialsInCombo = 0;
            Weapon2SpecialsInCombo = 0;
            CurrentSpecialCounted = false;
            CurrentFrame = 0;
            DirBuffer.clear();
            BufferFrameCounter = 0;
            P->SetIsAttack(false);
            UpdateMoveBasePlayer1();
            return;
        }
        
        MoveEndOrReset = false;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        CurrentFrame++;

        return;
    }
    else{UpdateMoveBasePlayer1(); return;}

}

//Player2
void Combat::UpdateMoveBasePlayer2()
{
    if (P == nullptr) return;

    MoveSetBase base = P->GetMoveBase();
    Move* current = PlayerCombat.GetCurrentMove();

    const bool moveLeft  = IsKeyDown(KEY_LEFT);
    const bool moveRight = IsKeyDown(KEY_RIGHT);
    const bool moveUp    = IsKeyDown(KEY_UP);
    const bool moveDown  = IsKeyDown(KEY_DOWN);

    const float walkSpeedX = (float)GetScreenWidth() / 150.0f;
    const float walkSpeedY = (float)GetScreenHeight() / 80.0f;
    const float dashSpeedX = (float)GetScreenWidth() / 95.0f;
    const float dashSpeedY = (float)GetScreenHeight() / 65.0f;

    // 1. Estados activos: Punch o BackWard
    if (P->GetIsAttack() || IsBackward)
    {
        if (current == base.Punch && base.Punch != nullptr && base.Punch->GetAnimation1() != nullptr)
        {
            int lastFrame = base.Punch->GetAnimation1()->totalFrames - 1;

            if (PlayerCombat.GetAnimState().CurrentFrame1 >= lastFrame)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
                PlayerCombat.SetPrevMove(nullptr);
                PlayerCombat.SetCurrentMove(nullptr);
                IsBackward = false;
                P->SetIsAttack(false);
                return;
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false);
            return;
        }

        if (current == base.BackWard && base.BackWard != nullptr && base.BackWard->GetAnimation1() != nullptr)
        {
            if (moveLeft)       FlipX = true;
            else if (moveRight) FlipX = false;

            float dx = 0.0f;
            float dy = 0.0f;

            if (moveLeft)  dx -= dashSpeedX;
            if (moveRight) dx += dashSpeedX;
            if (moveUp)    dy -= dashSpeedY;
            if (moveDown)  dy += dashSpeedY;

            // Si no se pulsa dirección explícita, retrocede en sentido contrario a FlipX
            if (dx == 0.0f && dy == 0.0f)
            {
                dx = FlipX ? dashSpeedX : -dashSpeedX;
            }
            else if (dx != 0.0f && dy != 0.0f)
            {
                const float invSqrt2 = 0.70710678f;
                dx *= invSqrt2;
                dy *= invSqrt2;
            }

            Player2Position.x += dx;
            Player2Position.y += dy;

            int lastFrame = base.BackWard->GetAnimation1()->totalFrames - 1;
            if (PlayerCombat.GetAnimState().CurrentFrame1 >= lastFrame)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
                PlayerCombat.SetPrevMove(nullptr);
                PlayerCombat.SetCurrentMove(nullptr);
                IsBackward = false;
                P->SetIsAttack(false);
                return;
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false);
            return;
        }

        // Si estaba marcado como atacando/retrocediendo pero el movimiento ya no coincide
        IsBackward = false;
        P->SetIsAttack(false);
    }

    // 2. Disparadores de nuevas acciones (Punch con I / BackWard con O)
    if (IsKeyPressed(KEY_KP_5) && base.Punch != nullptr)
    {
        if (current != nullptr && current != base.Punch)
        {
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        }

        if (moveLeft)       FlipX = true;
        else if (moveRight) FlipX = false;

        PlayerCombat.SetPrevMove(nullptr);
        PlayerCombat.SetCurrentMove(base.Punch);
        if (!PlayerCombat.ValidateMove()) return;

        P->SetIsAttack(true);
        IsBackward = false;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false);
        return;
    }

    if (IsKeyPressed(KEY_KP_6) && base.BackWard != nullptr)
    {
        if (current != nullptr && current != base.BackWard)
        {
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        }

        if (moveLeft)       FlipX = true;
        else if (moveRight) FlipX = false;

        PlayerCombat.SetPrevMove(nullptr);
        PlayerCombat.SetCurrentMove(base.BackWard);
        if (!PlayerCombat.ValidateMove()) return;

        IsBackward = true;
        P->SetIsAttack(false);
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false);
        return;
    }

    // 3. Movimiento base (recto y diagonal) o estado neutro (Standing)
    Move* nextMove = base.Standing;
    float dx = 0.0f;
    float dy = 0.0f;

    if (moveLeft)  dx -= walkSpeedX;
    if (moveRight) dx += walkSpeedX;
    if (moveUp)    dy -= walkSpeedY;
    if (moveDown)  dy += walkSpeedY;

    const bool hasHorizontal = (moveLeft != moveRight);
    const bool hasVertical   = (moveUp != moveDown);

    if (hasHorizontal)
    {
        FlipX = moveLeft;
        nextMove = base.Walk;
    }
    else if (hasVertical)
    {
        if (moveUp) nextMove = base.WalkUP;
        else        nextMove = base.WalkDown;
    }

    if (dx != 0.0f && dy != 0.0f)
    {
        const float invSqrt2 = 0.70710678f;
        dx *= invSqrt2;
        dy *= invSqrt2;
    }

    if (nextMove == nullptr) return;

    if (current != nextMove)
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        PlayerCombat.SetCurrentMove(nextMove);
        if (!PlayerCombat.ValidateMove()) return;
    }

    if (nextMove->GetAnimation1() != nullptr)
    {
        int lastFrame = nextMove->GetAnimation1()->totalFrames - 1;
        if (PlayerCombat.GetAnimState().CurrentFrame1 >= lastFrame)
        {
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        }
    }

    Player2Position.x += dx;
    Player2Position.y += dy;
    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false);
}

void Combat::VisualSettingsP2(int DepthStart, int DepthEnd,  float Rtation, int Cancel, Vector2 V1, Vector2 V2, Vector2 V3)
{
    DepthSwapStart = DepthStart;
    DepthSwapEnd = DepthEnd;
    Rotation = Rtation;
    CancelFrame = Cancel;
    if(V1.x != 0)Player2Position.x = Player2Position.x + V1.x;
    if(V2.x != 0)Player2OffSet1.x = Player2Position.x + V2.x;
    if(V3.x != 0)Player2OffSet2.x = Player2Position.x + V3.x;

    if(V1.y != 0){Player2Position.y = Player2Position.y + V1.y;}
    if(V2.y != 0){Player2OffSet1.y = Player2Position.y + V2.y;}
    if(V3.y != 0){Player2OffSet2.y = Player2Position.y + V3.y;}
}

void Combat::UpdateMoveNSRPlayer2()
{
    static std::deque<DirEntry> DirBuffer;

    Weapon* ActiveWeapon = nullptr;
    if(P->GetActualWeapon() == Weapon1 && P->GetWeapon1()->GetWeaponName() == "NeonSwordRed") ActiveWeapon = P->GetWeapon1();
    else if (P->GetActualWeapon() == Weapon2 && P->GetWeapon2()->GetWeaponName() == "NeonSwordRed") ActiveWeapon = P->GetWeapon2();

    if(ActiveWeapon == nullptr){UpdateMoveBasePlayer2(); return;}
    if(IsBackward){UpdateMoveBasePlayer2(); return;}

    MoveSetWeapons NSR;
    if(ActiveWeapon->GetWeaponName() == "NeonSwordRed") NSR = ActiveWeapon->GetMoveSet();

    static int BufferFrameCounter = 0;

    if(BufferFrameCounter > (float)GetFPS()*BufferWindow)
    {
        DirBuffer.clear();
        BufferFrameCounter = 0;
    }

    Move* RequestedMove = nullptr;

    if(BufferFrameCounter <= (float)GetFPS()*BufferWindow)
    {
        KeyboardKey ForwardKey = KEY_RIGHT;
        KeyboardKey BackwardKey = KEY_LEFT;
        if(FlipX)
        {
            ForwardKey = KEY_LEFT;
            BackwardKey = KEY_RIGHT;
        }

        if(IsKeyPressed(ForwardKey)) DirBuffer.push_back({Forward});
        if(IsKeyPressed(BackwardKey)) DirBuffer.push_back({Backward});
        if(IsKeyPressed(KEY_UP)) DirBuffer.push_back({Up});
        if(IsKeyPressed(KEY_DOWN)) DirBuffer.push_back({Down});

        while(DirBuffer.size() > 8){DirBuffer.pop_front();}

        if(IsKeyPressed(KEY_KP_4))
        {
            if(HasRecentSequence(DirBuffer, 3, Forward, Down, Forward)){RequestedMove = NSR.Special1;}
            else if(HasRecentSequence(DirBuffer, 3, Forward, Backward, Forward)){RequestedMove = NSR.Special2;}
            else if(P->GetIsAttack()){RequestedMove = NSR.Normal2;}
            else{RequestedMove = NSR.Normal1;}
        }
        BufferFrameCounter++;
    }

    static bool Special2TeleportApplied = false;

    if(!P->GetIsAttack() && RequestedMove == NSR.Normal1) //No está atacando o no logró encadenar, entonces reinicia con normal1
    {
        MoveEndOrReset = true;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        PlayerCombat.SetPrevMove(nullptr);
        PlayerCombat.SetCurrentMove(RequestedMove);

        if(IsKeyPressed(KEY_LEFT)) FlipX = true;
        else if(IsKeyPressed(KEY_RIGHT)) FlipX = false;

        if(!PlayerCombat.ValidateMove()){UpdateMoveBasePlayer2(); return;}

        SwordHitApplied = false;
        Special2TeleportApplied = false;
        Weapon1SpecialsInCombo = 0;
        Weapon2SpecialsInCombo = 0;
        CurrentSpecialCounted = false;
        DirBuffer.clear();
        BufferFrameCounter = 0;
        P->SetIsAttack(true);

        DepthSwapStart = 0;
        DepthSwapEnd = 0;
        MoveEndOrReset = false;
        Rotation = 0.0f;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        return;
    }

    if(P->GetIsAttack() && PlayerCombat.GetCurrentMove() != nullptr)
    {
        int AnimTotalFrames = 0;
        int CurrentLayerFrame = 0;
        static int CurrentFrame = 0; //puede ser global, pues siempre será menor a los frames totales

        static Vector2 SaveBeforePosition = Player2Position;
        static Vector2 SaveBeforeOffset1 = Player2OffSet1;
        static Vector2 SaveBeforeOffset2 = Player2OffSet2;

        Move* CurrentMove = PlayerCombat.GetCurrentMove();
        
        if(CurrentMove == NSR.Normal1) 
        {
            SaveBeforePosition = Player2Position;
            SaveBeforeOffset1 = Player2OffSet1;
            SaveBeforeOffset2 = Player2OffSet2;
            AnimTotalFrames = CurrentMove->GetAnimation1()->totalFrames; 
            if(FlipX){VisualSettingsP2(0, 0, 0, 5, {0, 0}, {-(float)GetScreenWidth()/9.34f, (float)GetScreenHeight()/7.3f}, {0 ,0});}
            else{VisualSettingsP2(0, 0, 0, 5, {0, 0}, {-(float)GetScreenWidth()/250.0f, (float)GetScreenHeight()/7.3f}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame1;
        }
        else if(PlayerCombat.GetCurrentMove() == NSR.Normal2) 
        {
            SaveBeforePosition = Player2Position;
            SaveBeforeOffset1 = Player2OffSet1;
            SaveBeforeOffset2 = Player2OffSet2;
            AnimTotalFrames = CurrentMove->GetAnimation1()->totalFrames; 
            if(FlipX){VisualSettingsP2(3, 8, 0, 9, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP2(3, 8, 0, 9, {0, 0}, {0, 0}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame1;
        }
        else if(PlayerCombat.GetCurrentMove() == NSR.Special1) 
        {
            SaveBeforePosition = Player2Position;
            SaveBeforeOffset1 = Player2OffSet1;
            SaveBeforeOffset2 = Player2OffSet2;
            AnimTotalFrames = CurrentMove->GetAnimation3()->totalFrames; 
            if(FlipX){VisualSettingsP2(2, 9, 0, 18, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP2(2, 9, 0, 18, {0, 0}, {0, 0}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame3;
        }
        else if(PlayerCombat.GetCurrentMove() == NSR.Special2) 
        {
            SaveBeforePosition = Player2Position;
            SaveBeforeOffset1 = Player2OffSet1;
            SaveBeforeOffset2 = Player2OffSet2;
            AnimTotalFrames = CurrentMove->GetAnimation1()->totalFrames;
            if(FlipX){VisualSettingsP2(0, 0, 0, 20, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP2(0, 0, 0, 20, {0, 0}, {0, 0}, {0 ,0});} 
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame1;
            float F = PlayerCombat.GetAnimState().CurrentFrame1*PlayerCombat.GetCurrentMove()->GetAnimation1()->frameSpeed;

            if(CurrentLayerFrame == 7 && !Special2TeleportApplied)//no aplico esto en las demas animaciones dado que special 2 es un caso particular donde el personaje se "teletransporta"
            {
                if(FlipX){VisualSettingsP2(0, 0, 0, 20, {-(float)GetScreenWidth()/4.0f, 0}, {-(float)GetScreenWidth()/10.0f, 0}, {-(float)GetScreenWidth()/10.0f ,0});}
                else{VisualSettingsP2(0, 0, 0, 20, {(float)GetScreenWidth()/4.0f, 0}, {(float)GetScreenWidth()/15.0f, 0}, {(float)GetScreenWidth()/10.0f ,0});}
                Special2TeleportApplied = true;
            }
        }
        else{UpdateMoveBasePlayer2(); return;}

        const bool IsCurrentSpecial = (CurrentMove == NSR.Special1 || CurrentMove == NSR.Special2);
        const bool isRequestedSpecial = (RequestedMove == NSR.Special1 || RequestedMove == NSR.Special2);

        int activeWeaponSpecialCount = 0;

        if (IsCurrentSpecial && !CurrentSpecialCounted)
        {
            if (P->GetActualWeapon() == Weapon1) Weapon1SpecialsInCombo++;
            else if (P->GetActualWeapon() == Weapon2) Weapon2SpecialsInCombo++;
            CurrentSpecialCounted = true;
        }

        if (P->GetActualWeapon() == Weapon1){activeWeaponSpecialCount = Weapon1SpecialsInCombo;}
        else if (P->GetActualWeapon() == Weapon2){activeWeaponSpecialCount = Weapon2SpecialsInCombo;}

        if(RequestedMove != nullptr && SwordHitApplied && CurrentLayerFrame >= CancelFrame)
        {
            if (isRequestedSpecial && activeWeaponSpecialCount >= 2)
            {
                MoveEndOrReset = true;
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
                PlayerCombat.SetPrevMove(nullptr);
                PlayerCombat.SetCurrentMove(nullptr);
                DepthSwapStart = 0;
                DepthSwapEnd = 0;
                CancelFrame = 0;
                SwordHitApplied = false;
                Special2TeleportApplied = false;
                Weapon1SpecialsInCombo = 0;
                Weapon2SpecialsInCombo = 0;
                CurrentSpecialCounted = false;
                CurrentFrame = 0;
                DirBuffer.clear();
                BufferFrameCounter = 0;
                P->SetIsAttack(false);
                UpdateMoveBasePlayer2();
                return;
            }

            MoveEndOrReset = false;
            if(CurrentMove->CanChainInto(RequestedMove->GetAtName()))
            {
                MoveEndOrReset = true;
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
                PlayerCombat.SetPrevMove(PlayerCombat.GetCurrentMove());
                PlayerCombat.SetCurrentMove(RequestedMove);
                
                if(!PlayerCombat.ValidateMove())
                {
                    CurrentFrame = 0;
                    Special2TeleportApplied = false;
                    Weapon1SpecialsInCombo = 0;
                    Weapon2SpecialsInCombo = 0;
                    CurrentSpecialCounted = false;
                    P->SetIsAttack(false);
                    UpdateMoveBasePlayer2();
                    return;
                }

                SwordHitApplied = false;
                Special2TeleportApplied = false;
                CurrentSpecialCounted = false;
                CurrentFrame = 0;
                DirBuffer.clear();
                BufferFrameCounter = 0;
            }
        }
        else if (AnimTotalFrames > 0 && CurrentLayerFrame >= AnimTotalFrames - 1)
        {
            MoveEndOrReset = true;
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
            PlayerCombat.SetPrevMove(nullptr);
            PlayerCombat.SetCurrentMove(nullptr);
            DepthSwapStart = 0;
            DepthSwapEnd = 0;
            CancelFrame = 0;
            SwordHitApplied = false;
            Special2TeleportApplied = false;
            Weapon1SpecialsInCombo = 0;
            Weapon2SpecialsInCombo = 0;
            CurrentSpecialCounted = false;
            CurrentFrame = 0;
            DirBuffer.clear();
            BufferFrameCounter = 0;
            P->SetIsAttack(false);
            UpdateMoveBasePlayer2();
            return;
        }
        
        MoveEndOrReset = false;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        CurrentFrame++;

        if (!(CurrentMove == NSR.Special2 && Special2TeleportApplied && CurrentLayerFrame >= 7))
        {
            Player2Position = SaveBeforePosition;
            Player2OffSet1 = SaveBeforeOffset1;
            Player2OffSet2 = SaveBeforeOffset2;
        }

        return;
    }
    else{UpdateMoveBasePlayer2(); return;}
    
}

void Combat::UpdateMovePPlayer2()
{
    static std::deque<DirEntry> DirBuffer;

    Weapon* ActiveWeapon = nullptr;
    if(P->GetActualWeapon() == Weapon1 && P->GetWeapon1()->GetWeaponName() == "PlasmaPiercer") ActiveWeapon = P->GetWeapon1();
    else if (P->GetActualWeapon() == Weapon2 && P->GetWeapon2()->GetWeaponName() == "PlasmaPiercer") ActiveWeapon = P->GetWeapon2();

    if(ActiveWeapon == nullptr){UpdateMoveBasePlayer2(); return;}
    if(IsBackward){UpdateMoveBasePlayer2(); return;}

    MoveSetWeapons PP;
    if(ActiveWeapon->GetWeaponName() == "PlasmaPiercer") PP = ActiveWeapon->GetMoveSet();

    static int BufferFrameCounter = 0;

    if(BufferFrameCounter > (float)GetFPS()*BufferWindow)
    {
        DirBuffer.clear();
        BufferFrameCounter = 0;
    }

    Move* RequestedMove = nullptr;

    if(BufferFrameCounter <= (float)GetFPS()*BufferWindow)
    {
        KeyboardKey ForwardKey = KEY_RIGHT;
        KeyboardKey BackwardKey = KEY_LEFT;
        if(FlipX)
        {
            ForwardKey = KEY_LEFT;
            BackwardKey = KEY_RIGHT;
        }

        if(IsKeyPressed(ForwardKey)) DirBuffer.push_back({Forward});
        if(IsKeyPressed(BackwardKey)) DirBuffer.push_back({Backward});
        if(IsKeyPressed(KEY_UP)) DirBuffer.push_back({Up});
        if(IsKeyPressed(KEY_DOWN)) DirBuffer.push_back({Down});

        while(DirBuffer.size() > 8){DirBuffer.pop_front();}

        if(IsKeyPressed(KEY_KP_4))
        {
            if(HasRecentSequence(DirBuffer, 3, Backward, Backward, Forward)){RequestedMove = PP.Special1;}
            else if(HasRecentSequence(DirBuffer, 3, Up, Backward, Down)){RequestedMove = PP.Special2;}
            else if(P->GetIsAttack()){RequestedMove = PP.Normal2;}
            else{RequestedMove = PP.Normal1;}
        }
        BufferFrameCounter++;
    }

    if(!P->GetIsAttack() && RequestedMove == PP.Normal1) //No está atacando o no logró encadenar, entonces reinicia con normal1
    {
        MoveEndOrReset = true;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        PlayerCombat.SetPrevMove(nullptr);
        PlayerCombat.SetCurrentMove(RequestedMove);

        if(IsKeyPressed(KEY_LEFT)) FlipX = true;
        else if(IsKeyPressed(KEY_RIGHT)) FlipX = false;

        if(!PlayerCombat.ValidateMove()){UpdateMoveBasePlayer2(); return;}

        PiercerHitApplied = false;
        Weapon1SpecialsInCombo = 0;
        Weapon2SpecialsInCombo = 0;
        CurrentSpecialCounted = false;
        DirBuffer.clear();
        BufferFrameCounter = 0;
        P->SetIsAttack(true);

        DepthSwapStart = 0;
        DepthSwapEnd = 0;
        MoveEndOrReset = false;
        Rotation = 0.0f;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        return;
    }

    if(P->GetIsAttack() && PlayerCombat.GetCurrentMove() != nullptr)
    {
        int AnimTotalFrames = 0;
        int CurrentLayerFrame = 0;
        static int CurrentFrame = 0; //puede ser global, pues siempre será menor a los frames totales

        Move* CurrentMove = PlayerCombat.GetCurrentMove();
        
        if(CurrentMove == PP.Normal1) 
        {
            AnimTotalFrames = CurrentMove->GetAnimation1()->totalFrames; 
            if(FlipX){VisualSettingsP2(0, 0, 0, 18, {0, 0}, {-(float)GetScreenWidth()/9.34f, (float)GetScreenHeight()/7.3f}, {0 ,0});}
            else{VisualSettingsP2(0, 0, 0, 18, {0, 0}, {-(float)GetScreenWidth()/250.0f, (float)GetScreenHeight()/7.3f}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame1;
        }
        else if(PlayerCombat.GetCurrentMove() == PP.Normal2) 
        {
            AnimTotalFrames = CurrentMove->GetAnimation1()->totalFrames; 
            if(FlipX){VisualSettingsP2(3, 8, 0, 10, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP2(3, 8, 0, 10, {0, 0}, {0, 0}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame1;
        }
        else if(PlayerCombat.GetCurrentMove() == PP.Special1) 
        {
            AnimTotalFrames = CurrentMove->GetAnimation2()->totalFrames; 
            if(FlipX){VisualSettingsP2(2, 9, 0, 8, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP2(2, 9, 0, 8, {0, 0}, {0, 0}, {0 ,0});}
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame2;
        }
        else if(PlayerCombat.GetCurrentMove() == PP.Special2) 
        {
            AnimTotalFrames = CurrentMove->GetAnimation2()->totalFrames;
            if(FlipX){VisualSettingsP2(0, 0, 0, 10, {0, 0}, {0, 0}, {0 ,0});}
            else{VisualSettingsP2(0, 0, 0, 10, {0, 0}, {0, 0}, {0 ,0});} 
            CurrentLayerFrame = PlayerCombat.GetAnimState().CurrentFrame2;
        }
        else{UpdateMoveBasePlayer2(); return;}

        const bool IsCurrentSpecial = (CurrentMove == PP.Special1 || CurrentMove == PP.Special2);
        const bool isRequestedSpecial = (RequestedMove == PP.Special1 || RequestedMove == PP.Special2);

        int activeWeaponSpecialCount = 0;

        if (IsCurrentSpecial && !CurrentSpecialCounted)
        {
            if (P->GetActualWeapon() == Weapon1) Weapon1SpecialsInCombo++;
            else if (P->GetActualWeapon() == Weapon2) Weapon2SpecialsInCombo++;
            CurrentSpecialCounted = true;
        }

        if (P->GetActualWeapon() == Weapon1){activeWeaponSpecialCount = Weapon1SpecialsInCombo;}
        else if (P->GetActualWeapon() == Weapon2){activeWeaponSpecialCount = Weapon2SpecialsInCombo;}

        if(RequestedMove != nullptr && PiercerHitApplied && CurrentLayerFrame >= CancelFrame)
        {
            if (isRequestedSpecial && activeWeaponSpecialCount >= 2)
            {
                MoveEndOrReset = true;
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
                PlayerCombat.SetPrevMove(nullptr);
                PlayerCombat.SetCurrentMove(nullptr);
                DepthSwapStart = 0;
                DepthSwapEnd = 0;
                CancelFrame = 0;
                PiercerHitApplied = false;
                Weapon1SpecialsInCombo = 0;
                Weapon2SpecialsInCombo = 0;
                CurrentSpecialCounted = false;
                CurrentFrame = 0;
                DirBuffer.clear();
                BufferFrameCounter = 0;
                P->SetIsAttack(false);
                UpdateMoveBasePlayer2();
                return;
            }

            MoveEndOrReset = false;
            if(CurrentMove->CanChainInto(RequestedMove->GetAtName()))
            {
                MoveEndOrReset = true;
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
                PlayerCombat.SetPrevMove(PlayerCombat.GetCurrentMove());
                PlayerCombat.SetCurrentMove(RequestedMove);
                
                if(!PlayerCombat.ValidateMove())
                {
                    CurrentFrame = 0;
                    Weapon1SpecialsInCombo = 0;
                    Weapon2SpecialsInCombo = 0;
                    CurrentSpecialCounted = false;
                    P->SetIsAttack(false);
                    UpdateMoveBasePlayer2();
                    return;
                }

                PiercerHitApplied = false;
                CurrentSpecialCounted = false;
                CurrentFrame = 0;
                DirBuffer.clear();
                BufferFrameCounter = 0;
            }
        }
        else if (AnimTotalFrames > 0 && CurrentLayerFrame >= AnimTotalFrames - 1)
        {
            MoveEndOrReset = true;
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
            PlayerCombat.SetPrevMove(nullptr);
            PlayerCombat.SetCurrentMove(nullptr);
            DepthSwapStart = 0;
            DepthSwapEnd = 0;
            CancelFrame = 0;
            PiercerHitApplied = false;
            Weapon1SpecialsInCombo = 0;
            Weapon2SpecialsInCombo = 0;
            CurrentSpecialCounted = false;
            CurrentFrame = 0;
            DirBuffer.clear();
            BufferFrameCounter = 0;
            P->SetIsAttack(false);
            UpdateMoveBasePlayer2();
            return;
        }
        
        MoveEndOrReset = false;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, MoveEndOrReset);
        CurrentFrame++;

        return;
    }
    else{UpdateMoveBasePlayer2(); return;}

}