#pragma once

#include <array>
#include <string>
#include "raylib.h"

enum class MusicTrackId
{
    SHADOWLORD = 0,
    GOD_ONLY_KNOWS = 1,
    ALTAR_APOSTASY = 2,
    COUNT = 3
};

enum class GameplayMusicMode
{
    SEGMENTED = 0,   // round1 -> inter -> round2 (post-FIGHT) -> inter -> round3 (post-FIGHT) -> inter final
    CONTINUOUS = 1   // run_r1_inter -> (post-FIGHT R2) run_r2_to_end con fade-out al salir de victoria
};

struct TrackAudioSet
{
    std::string displayName;
    std::string baseFolder;

    Music preview{};
    bool hasPreview = false;

    // Carpetas/archivos segmentados
    Music round1{};
    Music round2{};
    Music round3{};
    Music inter{};
    bool hasRound1 = false;
    bool hasRound2 = false;
    bool hasRound3 = false;
    bool hasInter = false;

    // Tercera carpeta / pistas corridas
    Music runR1Inter{};
    Music runR2ToEnd{};
    bool hasRunR1Inter = false;
    bool hasRunR2ToEnd = false;
};

class AudioManager
{
public:
    bool Init();
    void Shutdown();

    void Update(float rawDt);

    void SetSelectedTrack(int index);
    int GetSelectedTrack() const { return selectedTrack; }
    const char* GetTrackName(int index) const;

    void SetGameplayMode(GameplayMusicMode mode) { gameplayMode = mode; }
    GameplayMusicMode GetGameplayMode() const { return gameplayMode; }

    // Menú / Vista previa
    void EnterPreviewMode();
    void StopAll(bool fadeOut = false);

    // Eventos de combate
    void OnMatchCountdownStart(int round);      // Llamar al iniciar conteo de Round 1
    void OnFightStarted(int round);             // Llamar justo al terminar conteo (aparece FIGHT!)
    void OnRoundTransitionOrMatchEnd();         // Llamar al entrar a intermedio o pantalla de victoria
    void OnExitVictoryScreen();                 // Llamar al salir de matchEnded (R o B)

    Texture2D GetStagePreviewTexture() const { return previewStageTex; }

private:
    enum class ActiveChannel
    {
        NONE,
        PREVIEW,
        SEG_ROUND1,
        SEG_ROUND2,
        SEG_ROUND3,
        SEG_INTER,
        RUN_R1_INTER,
        RUN_R2_TO_END
    };

    std::array<TrackAudioSet, static_cast<size_t>(MusicTrackId::COUNT)> tracks{};
    int selectedTrack = 0;
    GameplayMusicMode gameplayMode = GameplayMusicMode::SEGMENTED;

    ActiveChannel activeChannel = ActiveChannel::NONE;
    Music* activeStream = nullptr;

    float baseVolume = 0.70f;
    float currentVolume = 0.70f;
    bool fadingOut = false;
    float fadeDuration = 1.6f;
    float fadeTimer = 0.0f;

    bool audioReady = false;
    Texture2D previewStageTex{};

    Music LoadOptionalMusic(const std::string& path, bool loop, bool& outOk);
    Music* ResolveStream(int trackIdx, ActiveChannel channel);
    void SwitchTo(ActiveChannel channel, bool restart, bool loop);
    void StopActiveImmediate();
};