#ifndef CombatSystem_HPP
#define CombatSystem_HPP

#include <deque>
#include <functional>
#include "PlayerAndWeapons.hpp"
#include "hitbox.hpp"

class MoveSetData
{
private:
    std::vector<Move*> AllMoves;

public:
    MoveSetData();
    MoveSetData(const MoveSetData&) = delete;
    MoveSetData& operator=(const MoveSetData&) = delete;

    MoveSetBase CharacterMoveSetDefault(AssetManager&, Vector2*); // Está preparado para recibir tanto el vector del jugador como el del Bot
    MoveSetWeapons NeonSwordRedMoves(AssetManager&, Vector2*, Vector2*, Vector2*);
    MoveSetWeapons PlasmaPiercerMoves(AssetManager&, Vector2*, Vector2*, Vector2*);

    ~MoveSetData();
};

enum InputDir
{
    None = 0,
    Forward,
    Backward,
    Up,
    Down
};

struct DirEntry
{
    InputDir Dir;
};

class Combat // Las animaciones tienen múltiples propiedades. Las mismas así como la información de los inputs se manejarán aquí (uno por jugador)
{
    private:

    Player* P; // Todos los datos del jugador

    int DepthSwapStart; // Propiedades clave de la animación al momento de ejecutarse
    int DepthSwapEnd;
    bool FlipX;
    float Rotation;

    // Se maneja internamente
    int FrameCounterMove = 0; //Para ayudar a manejar las animaciones de forma externa
    int CancelFrame = 0; //individual para cada movimiento. Frame a partir del cual, se puede cancelar un movimiento
    float BufferWindow = 0.90f; //tiempo en el que recibe entradas por teclado.
    InputDir Idir;
    DirEntry DirE;
    int Weapon1SpecialsInCombo = 0;
    int Weapon2SpecialsInCombo = 0;
    bool CurrentSpecialCounted = false;
    bool HasRecentSequence(const std::deque<DirEntry>& DB, int Count, InputDir D0, InputDir D1, InputDir D2 = None, InputDir D3 = None, InputDir D4 = None, InputDir D5 = None);
    void VisualSettingsP1(int, int,  float, int, Vector2, Vector2, Vector2);
    void VisualSettingsP2(int, int, float, int, Vector2, Vector2, Vector2);

    bool MoveEndOrReset; // Maneja el finished o reseteo de la animación
    int FrameMoveEnd; // Indica en qué frame la animación  terminar (en caso de ser cancelable) -> creo que va a eliminarse

    CombatManager PlayerCombat{nullptr, nullptr, CombatMode::UnArmed};

    bool IsBackward = false;
    Vector2 DashVelocity = {0, 0};

    // Hurtbox y hitboxes gestionadas por el sistema de combate del jugador
    Hitbox PlayerHurtbox{0.0f, 0.0f, 115.0f, 200.0f, true};
    Hitbox PunchHitbox{0.0f, 0.0f, 55.0f, 45.0f, false};
    Hitbox SwordHitbox{0.0f, 0.0f, 130.0f, 55.0f, false};

    //los usa el bot
    float PunchActiveTimer = 0.0f;
    bool PunchHitApplied = false;

    Move* LastSwordMove = nullptr;
    bool SwordHitApplied = false;
    bool PiercerHitApplied = false;
    bool IsPlayer2 = false;

    public:

    Combat() = delete;
    Combat(const Combat&) = delete;
    Combat& operator=(const Combat&) = delete;

    Combat(Player*, int, int, bool, float, bool, int);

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

    int GetFrameCounterMove() const;
    bool GetIsBackward() const;
    const CombatManager& GetCombatManager() const;

    const Hitbox& GetPlayerHurtbox() const;
    const Hitbox& GetPunchHitbox() const;
    const Hitbox& GetSwordHitbox() const;

    void ForceNeutralOnHitStun();
    void RenderStunnedPose();

    void UpdatePlayerHurtbox();
    void UpdatePlayerHitboxes(float dt, const Rectangle& targetHurtboxRect, const std::function<void(float)>& onDealDamage);

    void DrawPlayer(bool drawStunned);
    void UpdateMoveBasePlayer1();
    void UpdateMoveNSRPlayer1();
    void UpdateMovePPlayer1();

    void SetIsPlayer2(bool val);
    bool GetIsPlayer2() const;
    void UpdateMoveBasePlayer2();
    void UpdateMoveNSRPlayer2();
    void UpdateMovePPlayer2();
};

#endif