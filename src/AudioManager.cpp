#include "AudioManager.hpp"
#include <algorithm>

namespace
{
    std::string FirstExistingPath(const std::string& folder, const std::string& stem)
    {
        static const char* exts[] = { ".mp3", ".ogg", ".wav", ".flac" };
        for (const char* ext : exts)
        {
            std::string candidate = folder + "/" + stem + ext;
            if (FileExists(candidate.c_str()))
            {
                return candidate;
            }
        }
        return {};
    }
} // namespace

Music AudioManager::LoadOptionalMusic(const std::string& path, bool loop, bool& outOk)
{
    outOk = false;
    if (path.empty() || !FileExists(path.c_str()))
    {
        TraceLog(LOG_WARNING, "AudioManager: no se encontro '%s'", path.c_str());
        return Music{};
    }
    Music m = LoadMusicStream(path.c_str());
    if (m.stream.buffer == nullptr)
    {
        TraceLog(LOG_WARNING, "AudioManager: fallo al decodificar '%s'", path.c_str());
        return Music{};
    }
    m.looping = loop;
    SetMusicVolume(m, baseVolume);
    outOk = true;
    return m;
}

bool AudioManager::Init()
{
    InitAudioDevice();
    audioReady = IsAudioDeviceReady();
    if (!audioReady) return false;

    tracks[0] = TrackAudioSet{ "Shadowlord",     "assets/music/Shadowlord" };
    tracks[1] = TrackAudioSet{ "God Only Knows", "assets/music/GodOnlyKnows" };
    tracks[2] = TrackAudioSet{ "Altar Apostasy", "assets/music/AltarsOfApostasy" };

    // 0: Shadowlord (modo corrido automático en menú/main)
    {
        TrackAudioSet& t = tracks[0];
        t.preview    = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "ShadowLord.mp3"), true, t.hasPreview);
        t.runR1Inter = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "SHRound1AndInter.mp3"), false, t.hasRunR1Inter);
        t.runR2ToEnd = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "SHRound2,3AndInter.mp3"), false, t.hasRunR2ToEnd);
    }

    // 1: God Only Knows (modo segmentado)
    {
        TrackAudioSet& t = tracks[1];
        t.preview = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "GodOnlyKnows"), true, t.hasPreview);
        t.round1  = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "GONRound1"), false, t.hasRound1);
        t.round2  = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "GONRound2"), false, t.hasRound2);
        t.round3  = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "GON2Round3"), false, t.hasRound3);
        t.inter   = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "GONInter"), false, t.hasInter);
    }

    // 2: Altar Apostasy (modo segmentado)
    {
        TrackAudioSet& t = tracks[2];
        t.preview = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "AltarsOfApostasy"), true, t.hasPreview);
        t.round1  = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "AOARound1"), false, t.hasRound1);
        t.round2  = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "AOARound2"), false, t.hasRound2);
        t.round3  = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "AOARound3"), false, t.hasRound3);
        t.inter   = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "AOAInter"), false, t.hasInter);
    }

    if (FileExists("assets/sprites/Maps/Escenario1.png"))
    {
        Image img = LoadImage("assets/sprites/Maps/Escenario1.png");
        if (img.data != nullptr)
        {
            Rectangle frame0{ 0.0f, 0.0f, static_cast<float>(img.width) / 12.0f, static_cast<float>(img.height) };
            ImageCrop(&img, frame0);
            previewStageTex = LoadTextureFromImage(img);
            SetTextureFilter(previewStageTex, TEXTURE_FILTER_BILINEAR);
            UnloadImage(img);
        }
    }

    return true;
}

void AudioManager::Shutdown()
{
    StopActiveImmediate();

    for (auto& t : tracks)
    {
        if (t.hasPreview)     UnloadMusicStream(t.preview);
        if (t.hasRound1)     UnloadMusicStream(t.round1);
        if (t.hasRound2)     UnloadMusicStream(t.round2);
        if (t.hasRound3)     UnloadMusicStream(t.round3);
        if (t.hasInter)      UnloadMusicStream(t.inter);
        if (t.hasRunR1Inter) UnloadMusicStream(t.runR1Inter);
        if (t.hasRunR2ToEnd) UnloadMusicStream(t.runR2ToEnd);
    }

    if (previewStageTex.id != 0)
    {
        UnloadTexture(previewStageTex);
        previewStageTex = Texture2D{};
    }

    if (audioReady)
    {
        CloseAudioDevice();
        audioReady = false;
    }
}

const char* AudioManager::GetTrackName(int index) const
{
    if (index < 0 || index >= static_cast<int>(tracks.size())) return "Shadowlord";
    return tracks[static_cast<size_t>(index)].displayName.c_str();
}

void AudioManager::SetSelectedTrack(int index)
{
    int count = static_cast<int>(tracks.size());
    selectedTrack = ((index % count) + count) % count;

    if (activeChannel == ActiveChannel::PREVIEW)
    {
        SwitchTo(ActiveChannel::PREVIEW, true, true);
    }
}

Music* AudioManager::ResolveStream(int trackIdx, ActiveChannel channel)
{
    TrackAudioSet& t = tracks[static_cast<size_t>(trackIdx)];
    switch (channel)
    {
        case ActiveChannel::PREVIEW:      return t.hasPreview ? &t.preview : nullptr;
        case ActiveChannel::SEG_ROUND1:   return t.hasRound1 ? &t.round1 : nullptr;
        case ActiveChannel::SEG_ROUND2:   return t.hasRound2 ? &t.round2 : nullptr;
        case ActiveChannel::SEG_ROUND3:   return t.hasRound3 ? &t.round3 : nullptr;
        case ActiveChannel::SEG_INTER:    return t.hasInter ? &t.inter : nullptr;
        case ActiveChannel::RUN_R1_INTER: return t.hasRunR1Inter ? &t.runR1Inter : nullptr;
        case ActiveChannel::RUN_R2_TO_END:return t.hasRunR2ToEnd ? &t.runR2ToEnd : nullptr;
        default:                          return nullptr;
    }
}

void AudioManager::StopActiveImmediate()
{
    if (activeStream != nullptr && audioReady)
    {
        StopMusicStream(*activeStream);
    }
    activeStream = nullptr;
    activeChannel = ActiveChannel::NONE;
    fadingOut = false;
    currentVolume = baseVolume;
}

void AudioManager::SwitchTo(ActiveChannel channel, bool restart, bool loop)
{
    if (!audioReady) return;

    Music* next = ResolveStream(selectedTrack, channel);
    if (next == nullptr) return;

    if (activeStream != next)
    {
        if (activeStream != nullptr)
        {
            StopMusicStream(*activeStream);
        }
        activeStream = next;
        activeChannel = channel;
        fadingOut = false;
        currentVolume = baseVolume;
        activeStream->looping = loop;
        SetMusicVolume(*activeStream, currentVolume);
        SeekMusicStream(*activeStream, 0.0f);
        PlayMusicStream(*activeStream);
        return;
    }

    activeChannel = channel;
    fadingOut = false;
    currentVolume = baseVolume;
    activeStream->looping = loop;
    SetMusicVolume(*activeStream, currentVolume);
    if (restart)
    {
        SeekMusicStream(*activeStream, 0.0f);
        PlayMusicStream(*activeStream);
    }
    else if (!IsMusicStreamPlaying(*activeStream))
    {
        PlayMusicStream(*activeStream);
    }
}

void AudioManager::EnterPreviewMode()
{
    SwitchTo(ActiveChannel::PREVIEW, true, true);
}

void AudioManager::StopAll(bool fadeOut)
{
    if (!audioReady || activeStream == nullptr) return;
    if (fadeOut && IsMusicStreamPlaying(*activeStream))
    {
        fadingOut = true;
        fadeTimer = 0.0f;
    }
    else
    {
        StopActiveImmediate();
    }
}

void AudioManager::OnMatchCountdownStart(int round)
{
    if (round != 1) return;

    if (gameplayMode == GameplayMusicMode::CONTINUOUS)
    {
        SwitchTo(ActiveChannel::RUN_R1_INTER, true, false);
    }
    else
    {
        SwitchTo(ActiveChannel::SEG_ROUND1, true, false);
    }
}

void AudioManager::OnFightStarted(int round)
{
    if (gameplayMode == GameplayMusicMode::CONTINUOUS)
    {
        if (round == 2)
        {
            SwitchTo(ActiveChannel::RUN_R2_TO_END, true, false);
        }
        return;
    }

    if (round == 2)
    {
        SwitchTo(ActiveChannel::SEG_ROUND2, true, false);
    }
    else if (round == 3)
    {
        SwitchTo(ActiveChannel::SEG_ROUND3, true, false);
    }
}

void AudioManager::OnRoundTransitionOrMatchEnd()
{
    if (gameplayMode == GameplayMusicMode::CONTINUOUS)
    {
        return;
    }

    SwitchTo(ActiveChannel::SEG_INTER, true, false);
}

void AudioManager::OnExitVictoryScreen()
{
    if (gameplayMode == GameplayMusicMode::CONTINUOUS)
    {
        StopAll(true);
    }
    else
    {
        StopAll(false);
    }
}

void AudioManager::Update(float rawDt)
{
    if (!audioReady || activeStream == nullptr) return;

    if (fadingOut)
    {
        fadeTimer += std::max(0.0f, rawDt);
        float t = std::min(1.0f, fadeTimer / std::max(0.01f, fadeDuration));
        currentVolume = baseVolume * (1.0f - t);
        SetMusicVolume(*activeStream, currentVolume);

        if (t >= 1.0f)
        {
            StopActiveImmediate();
            return;
        }
    }

    UpdateMusicStream(*activeStream);

    if (activeChannel == ActiveChannel::PREVIEW && activeStream->looping && !IsMusicStreamPlaying(*activeStream))
    {
        PlayMusicStream(*activeStream);
    }
}