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

enum class SfxId
{
    SWORD_CUT_1 = 0,
    SWORD_CUT_2,
    SWORD_CRIMSON_ORBIT,
    SWORD_NEON_BURST_3X,

    SPEAR_THRUST_1,
    SPEAR_SPIN_2,
    SPEAR_SHADOW_MANTLE,
    SPEAR_THROW_FADE,

    SWAP_CLOAK,
    ULTIMATE_KOF,
    PUNCH_HIT,

    COUNT
};

struct TrackAudioSet
{
    std::string displayName;
    std::string baseFolder;

    Music preview{};
    bool hasPreview = false;

    Music round1{};
    Music round2{};
    Music round3{};
    Music inter{};
    bool hasRound1 = false;
    bool hasRound2 = false;
    bool hasRound3 = false;
    bool hasInter = false;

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

    void SetPaused(bool paused);
    bool IsPaused() const { return paused; }

    void EnterPreviewMode();
    void StopAll(bool fadeOut = false);

    void OnMatchCountdownStart(int round);
    void OnFightStarted(int round);
    void OnRoundTransitionOrMatchEnd();
    void OnExitVictoryScreen();

    // SFX sintetizados en memoria
    void PlaySfx(SfxId id, float pitchJitter = 0.04f);
    void PlaySwordCutRandom();
    void SetSfxVolume(float vol);
    float GetSfxVolume() const { return sfxVolume; }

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

    bool paused = false;

    float baseVolume = 0.70f;
    float currentVolume = 0.70f;
    bool fadingOut = false;
    float fadeDuration = 1.6f;
    float fadeTimer = 0.0f;

    float sfxVolume = 0.85f;
    std::array<Sound, static_cast<size_t>(SfxId::COUNT)> sfxBank{};
    std::array<bool, static_cast<size_t>(SfxId::COUNT)> sfxLoaded{};
    int nextSwordCutIndex = 0;

    bool audioReady = false;
    Texture2D previewStageTex{};

    void InitProceduralSfx();
    void UnloadProceduralSfx();

    Music LoadOptionalMusic(const std::string& path, bool loop, bool& outOk);
    Music* ResolveStream(int trackIdx, ActiveChannel channel);
    void SwitchTo(ActiveChannel channel, bool restart, bool loop);
    void StopActiveImmediate();
};