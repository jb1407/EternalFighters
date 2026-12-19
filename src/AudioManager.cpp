#include "AudioManager.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace
{
    constexpr unsigned int kSampleRate = 44100;
    constexpr float kTwoPi = 6.28318530717958647692f;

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

    float ClampSample(float v)
    {
        return std::max(-1.0f, std::min(1.0f, v));
    }

    float Noise01(unsigned int& state)
    {
        state = state * 1664525u + 1013904223u;
        return (static_cast<float>(state & 0x00FFFFFFu) / 8388608.0f) - 1.0f;
    }

    Sound BuildSoundFromSamples(const std::vector<float>& samples, float gain)
    {
        Wave wave{};
        wave.frameCount = static_cast<unsigned int>(samples.size());
        wave.sampleRate = kSampleRate;
        wave.sampleSize = 16;
        wave.channels = 1;

        short* pcm = static_cast<short*>(RL_MALLOC(samples.size() * sizeof(short)));
        for (size_t i = 0; i < samples.size(); ++i)
        {
            float s = ClampSample(samples[i] * gain);
            pcm[i] = static_cast<short>(s * 32767.0f);
        }
        wave.data = pcm;

        Sound snd = LoadSoundFromWave(wave);
        UnloadWave(wave);
        return snd;
    }

    // 1. Espada - Corte 1 (limpio, metálico, agudo)
    std::vector<float> GenSwordCut1()
    {
        const float dur = 0.22f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 101u;
        float lp = 0.0f, phase = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float p = t / dur;
            float env = std::exp(-p * 9.5f) * std::min(1.0f, p * 45.0f);

            float noise = Noise01(seed);
            float cutoff = 0.12f + 0.48f * (1.0f - p);
            lp += cutoff * (noise - lp);
            float hp = noise - lp;

            float freq = 1950.0f * std::exp(-p * 2.4f) + 280.0f;
            phase += kTwoPi * freq / kSampleRate;
            float ring = std::sin(phase) * 0.32f + std::sin(phase * 2.73f) * 0.14f;

            out[i] = (hp * 0.78f + ring * 0.45f) * env;
        }
        return out;
    }

    // 2. Espada - Corte 2 (más grave y raspado)
    std::vector<float> GenSwordCut2()
    {
        const float dur = 0.26f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 202u;
        float lp = 0.0f, phase = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float p = t / dur;
            float env = std::exp(-p * 7.8f) * std::min(1.0f, p * 35.0f);

            float noise = Noise01(seed);
            float cutoff = 0.08f + 0.35f * std::sin(p * 3.14159f);
            lp += cutoff * (noise - lp);

            float freq = 920.0f * std::exp(-p * 2.9f) + 140.0f;
            phase += kTwoPi * freq / kSampleRate;
            float saw = (2.0f * (phase / kTwoPi - std::floor(phase / kTwoPi + 0.5f))) * 0.26f;

            out[i] = (lp * 0.85f + saw) * env;
        }
        return out;
    }

    // 3. Espada - Crimson Orbit (onda/energía generándose ~1.0s)
    std::vector<float> GenCrimsonOrbit()
    {
        const float dur = 1.00f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 303u;
        float p1 = 0.0f, p2 = 0.0f, lp = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float p = t / dur;

            // Sube de energía hasta ~0.65s y luego descarga en onda
            float build = std::min(1.0f, p / 0.65f);
            float release = (p > 0.65f) ? std::exp(-(p - 0.65f) * 9.0f) : 1.0f;
            float env = (0.25f + 0.75f * build * build) * release;

            float baseFreq = 110.0f + 420.0f * (p * p) + 35.0f * std::sin(t * 28.0f);
            p1 += kTwoPi * baseFreq / kSampleRate;
            p2 += kTwoPi * (baseFreq * 1.498f + 12.0f * std::sin(t * 14.0f)) / kSampleRate;

            float wave = (std::sin(p1) * 0.55f + std::sin(p2) * 0.35f);
            float n = Noise01(seed);
            lp += (0.04f + 0.22f * p) * (n - lp);

            out[i] = (wave * 0.75f + lp * 0.40f) * env;
        }
        return out;
    }

    // 4. Espada - Neon Burst (ráfaga de 3 cuchilladas fuertes)
    std::vector<float> GenNeonBurst3x()
    {
        const float dur = 0.52f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 404u;

        const float hits[3] = { 0.00f, 0.14f, 0.29f };
        float phase = 0.0f, lp = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float sample = 0.0f;

            for (int h = 0; h < 3; ++h)
            {
                float dt = t - hits[h];
                if (dt >= 0.0f && dt < 0.20f)
                {
                    float localP = dt / 0.20f;
                    float env = std::exp(-localP * 11.0f) * std::min(1.0f, localP * 60.0f);
                    float freq = (1600.0f + h * 340.0f) * std::exp(-localP * 2.5f);
                    phase += kTwoPi * freq / kSampleRate;
                    float n = Noise01(seed);
                    lp += 0.25f * (n - lp);
                    float slash = (n - lp) * 0.75f + std::sin(phase) * 0.55f;
                    float gain = (h == 2) ? 1.25f : 1.0f;
                    sample += slash * env * gain;
                }
            }
            out[i] = sample;
        }
        return out;
    }

    // 5. Lanza - Estocada 1 (rápida, penetrante)
    std::vector<float> GenSpearThrust1()
    {
        const float dur = 0.19f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 505u;
        float phase = 0.0f, bp = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float p = t / dur;
            float env = std::exp(-p * 12.0f) * std::min(1.0f, p * 70.0f);

            float freq = 1450.0f * std::exp(-p * 3.8f) + 190.0f;
            phase += kTwoPi * freq / kSampleRate;
            float n = Noise01(seed);
            bp += 0.35f * (n - bp);

            out[i] = (std::sin(phase) * 0.55f + (n - bp) * 0.65f) * env;
        }
        return out;
    }

    // 6. Lanza - Normal2 giratorio (zumbido/remolino metálico)
    std::vector<float> GenSpearSpin2()
    {
        const float dur = 0.34f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 606u;
        float phase = 0.0f, lfo = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float p = t / dur;
            float env = std::sin(p * 3.14159f);
            env = env * env;

            lfo += kTwoPi * 34.0f / kSampleRate;
            float mod = 0.55f + 0.45f * std::sin(lfo);

            float freq = 340.0f + 520.0f * std::sin(p * 3.14159f);
            phase += kTwoPi * freq / kSampleRate;

            float tone = std::sin(phase) * 0.65f + std::sin(phase * 2.0f) * 0.25f;
            float whoosh = Noise01(seed) * 0.45f;
            out[i] = (tone * mod + whoosh * mod) * env;
        }
        return out;
    }

    // 7. Lanza - Special 1 (estocada + manto sombrío grave)
    std::vector<float> GenSpearShadowMantle()
    {
        const float dur = 0.56f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 707u;
        float subPhase = 0.0f, thrustPhase = 0.0f, lp = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float p = t / dur;

            // Estocada inicial
            float thrustEnv = (p < 0.35f) ? std::exp(-(p / 0.35f) * 9.0f) : 0.0f;
            thrustPhase += kTwoPi * (1300.0f * std::exp(-p * 5.0f) + 180.0f) / kSampleRate;

            // Manto sombrío envolvente
            float shadowEnv = std::min(1.0f, p * 6.0f) * std::exp(-std::max(0.0f, p - 0.15f) * 3.8f);
            subPhase += kTwoPi * (78.0f - 28.0f * p) / kSampleRate;
            float n = Noise01(seed);
            lp += 0.045f * (n - lp);

            out[i] = (std::sin(thrustPhase) * 0.45f * thrustEnv) +
                     (std::sin(subPhase) * 0.65f + lp * 1.4f) * shadowEnv;
        }
        return out;
    }

    // 8. Lanza - Special 2 (lanza arrojándose que se desvanece)
    std::vector<float> GenSpearThrowFade()
    {
        const float dur = 0.48f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 808u;
        float phase = 0.0f, lp = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float p = t / dur;

            // Efecto Doppler cayendo y desvaneciéndose
            float freq = 1800.0f * std::exp(-p * 4.2f) + 160.0f;
            phase += kTwoPi * freq / kSampleRate;

            float env = (1.0f - p) * (1.0f - p) * std::min(1.0f, p * 25.0f);
            float n = Noise01(seed);
            lp += (0.35f * (1.0f - p) + 0.02f) * (n - lp);

            out[i] = (std::sin(phase) * 0.45f + lp * 0.85f) * env;
        }
        return out;
    }

    // 9. Cambiazo (desaparecer y reaparecer como manto)
    std::vector<float> GenSwapCloak()
    {
        const float dur = 0.36f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 909u;
        float lp = 0.0f, ph = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float p = t / dur;

            // Dos pulsos: salida (0..0.45) y llegada (0.55..1.0)
            float pulseOut = std::exp(-std::pow((p - 0.20f) / 0.14f, 2.0f));
            float pulseIn  = std::exp(-std::pow((p - 0.78f) / 0.13f, 2.0f));
            float env = pulseOut + pulseIn;

            float n = Noise01(seed);
            lp += 0.07f * (n - lp);
            ph += kTwoPi * (260.0f + 440.0f * pulseIn - 120.0f * pulseOut) / kSampleRate;

            out[i] = (lp * 1.15f + std::sin(ph) * 0.35f) * env;
        }
        return out;
    }

    // 10. Ultimate estilo KOF (impacto/chispa eléctrica + sub-drop + resplandor)
    std::vector<float> GenUltimateKof()
    {
        const float dur = 0.75f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 1010u;
        float subPhase = 0.0f, chord1 = 0.0f, chord2 = 0.0f, lp = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float p = t / dur;

            float boomEnv = std::exp(-p * 5.2f);
            float subFreq = 135.0f * std::exp(-p * 3.2f) + 38.0f;
            subPhase += kTwoPi * subFreq / kSampleRate;

            // Acorde metálico/energético clásico de especial KOF
            chord1 += kTwoPi * (587.33f + 40.0f * std::sin(t * 20.0f)) / kSampleRate;
            chord2 += kTwoPi * (880.0f * (1.0f - 0.18f * p)) / kSampleRate;

            float n = Noise01(seed);
            lp += 0.18f * (n - lp);
            float crack = (n - lp) * std::exp(-p * 14.0f);

            float chordEnv = std::sin(std::min(1.0f, p * 4.0f) * 1.57f) * std::exp(-p * 3.2f);
            out[i] = std::sin(subPhase) * 0.90f * boomEnv +
                     (std::sin(chord1) * 0.35f + std::sin(chord2) * 0.30f) * chordEnv +
                     crack * 0.85f;
        }
        return out;
    }

    // 11. Golpecito normal (Punch base)
    std::vector<float> GenPunchHit()
    {
        const float dur = 0.11f;
        const size_t n = static_cast<size_t>(dur * kSampleRate);
        std::vector<float> out(n, 0.0f);
        unsigned int seed = 1111u;
        float phase = 0.0f;

        for (size_t i = 0; i < n; ++i)
        {
            float t = static_cast<float>(i) / kSampleRate;
            float p = t / dur;
            float env = std::exp(-p * 18.0f);
            float freq = 280.0f * std::exp(-p * 5.0f) + 75.0f;
            phase += kTwoPi * freq / kSampleRate;
            out[i] = (std::sin(phase) * 0.70f + Noise01(seed) * 0.45f) * env;
        }
        return out;
    }
} // namespace

void AudioManager::InitProceduralSfx()
{
    if (!audioReady) return;

    struct Spec { SfxId id; std::vector<float>(*gen)(); float gain; };
    const Spec specs[] = {
        { SfxId::SWORD_CUT_1,         GenSwordCut1,        0.55f },
        { SfxId::SWORD_CUT_2,         GenSwordCut2,        0.58f },
        { SfxId::SWORD_CRIMSON_ORBIT, GenCrimsonOrbit,     0.62f },
        { SfxId::SWORD_NEON_BURST_3X, GenNeonBurst3x,      0.68f },
        { SfxId::SPEAR_THRUST_1,      GenSpearThrust1,     0.58f },
        { SfxId::SPEAR_SPIN_2,        GenSpearSpin2,       0.55f },
        { SfxId::SPEAR_SHADOW_MANTLE, GenSpearShadowMantle,0.68f },
        { SfxId::SPEAR_THROW_FADE,    GenSpearThrowFade,   0.62f },
        { SfxId::SWAP_CLOAK,          GenSwapCloak,        0.65f },
        { SfxId::ULTIMATE_KOF,        GenUltimateKof,      0.78f },
        { SfxId::PUNCH_HIT,           GenPunchHit,         0.52f },
    };

    for (const auto& sp : specs)
    {
        size_t idx = static_cast<size_t>(sp.id);
        std::vector<float> samples = sp.gen();
        sfxBank[idx] = BuildSoundFromSamples(samples, sp.gain * sfxVolume);
        sfxLoaded[idx] = (sfxBank[idx].frameCount > 0);
    }
}

void AudioManager::UnloadProceduralSfx()
{
    if (!audioReady) return;
    for (size_t i = 0; i < sfxBank.size(); ++i)
    {
        if (sfxLoaded[i])
        {
            UnloadSound(sfxBank[i]);
            sfxBank[i] = Sound{};
            sfxLoaded[i] = false;
        }
    }
}

void AudioManager::SetSfxVolume(float vol)
{
    sfxVolume = std::max(0.0f, std::min(1.0f, vol));
    if (!audioReady) return;
    for (size_t i = 0; i < sfxBank.size(); ++i)
    {
        if (sfxLoaded[i])
        {
            SetSoundVolume(sfxBank[i], sfxVolume);
        }
    }
}

void AudioManager::PlaySfx(SfxId id, float pitchJitter)
{
    if (!audioReady) return;
    size_t idx = static_cast<size_t>(id);
    if (idx >= sfxBank.size() || !sfxLoaded[idx]) return;

    float pitch = 1.0f;
    if (pitchJitter > 0.0f)
    {
        int r = GetRandomValue(-1000, 1000);
        pitch = 1.0f + (static_cast<float>(r) / 1000.0f) * pitchJitter;
    }

    SetSoundPitch(sfxBank[idx], pitch);
    SetSoundVolume(sfxBank[idx], sfxVolume);
    PlaySound(sfxBank[idx]);
}

void AudioManager::PlaySwordCutRandom()
{
    SfxId chosen = (nextSwordCutIndex == 0) ? SfxId::SWORD_CUT_1 : SfxId::SWORD_CUT_2;
    if ((std::rand() % 100) < 50)
    {
        chosen = (chosen == SfxId::SWORD_CUT_1) ? SfxId::SWORD_CUT_2 : SfxId::SWORD_CUT_1;
    }
    nextSwordCutIndex = (nextSwordCutIndex == 0) ? 1 : 0;
    PlaySfx(chosen, 0.06f);
}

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

    InitProceduralSfx();

    tracks[0] = TrackAudioSet{ "Shadowlord",     "assets/music/Shadowlord" };
    tracks[1] = TrackAudioSet{ "God Only Knows", "assets/music/GodOnlyKnows" };
    tracks[2] = TrackAudioSet{ "Altar Apostasy", "assets/music/AltarsOfApostasy" };

    {
        TrackAudioSet& t = tracks[0];
        t.preview    = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "ShadowLord"), true, t.hasPreview);
        t.runR1Inter = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "SHRound1AndInter"), false, t.hasRunR1Inter);
        t.runR2ToEnd = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "SHRound2,3AndInter"), false, t.hasRunR2ToEnd);
    }

    {
        TrackAudioSet& t = tracks[1];
        t.preview = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "GodOnlyKnows"), true, t.hasPreview);
        t.round1  = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "GONRound1"), false, t.hasRound1);
        t.round2  = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "GONRound2"), false, t.hasRound2);
        t.round3  = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "GONRound3"), false, t.hasRound3);
        t.inter   = LoadOptionalMusic(FirstExistingPath(t.baseFolder, "GONInter"), false, t.hasInter);
    }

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
    UnloadProceduralSfx();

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

void AudioManager::SetPaused(bool shouldPause)
{
    paused = shouldPause;
    if (!audioReady || activeStream == nullptr) return;

    if (paused)
    {
        if (IsMusicStreamPlaying(*activeStream))
        {
            PauseMusicStream(*activeStream);
        }
    }
    else
    {
        ResumeMusicStream(*activeStream);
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
    paused = false;
    fadingOut = false;
    currentVolume = baseVolume;
}

void AudioManager::SwitchTo(ActiveChannel channel, bool restart, bool loop)
{
    if (!audioReady) return;

    paused = false;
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
    paused = false;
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
    if (paused) return;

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