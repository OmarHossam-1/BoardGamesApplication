#pragma once

#include <xaudio2.h>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace bv {

    class AssetManager;

    enum class SfxId {
        Click,
        Navigate,
        SelectGame,
        StartMatch,
        ValidMove,
        InvalidMove,
        Victory,
        Draw,
        Restart
    };

    class AudioManager {
    public:
        AudioManager();
        ~AudioManager();

        bool initialize(const AssetManager& assets);
        void shutdown();

        void start_music();
        void stop_music();
        void play_sfx(SfxId id);

        void set_music_enabled(bool enabled);
        void set_music_volume(float vol);
        void set_sfx_enabled(bool enabled);
        void set_sfx_volume(float vol);

        bool music_enabled() const { return musicEnabled_; }
        float music_volume() const { return musicVolume_; }
        bool sfx_enabled() const { return sfxEnabled_; }
        float sfx_volume() const { return sfxVolume_; }

    private:
        struct WavData {
            WAVEFORMATEX format{};
            std::vector<uint8_t> pcm;
            bool valid = false;
        };

        bool load_wav_file(const std::wstring& path, WavData& outWav);
        void reap_finished_sfx_voices();

        IXAudio2* xaudio_ = nullptr;
        IXAudio2MasteringVoice* masteringVoice_ = nullptr;
        IXAudio2SourceVoice* musicVoice_ = nullptr;
        std::vector<IXAudio2SourceVoice*> activeSfxVoices_;

        WavData musicWav_;
        std::unordered_map<int, WavData> sfxWavs_;

        bool initialized_ = false;
        bool musicEnabled_ = true;
        float musicVolume_ = 0.35f;
        bool sfxEnabled_ = true;
        float sfxVolume_ = 0.70f;
    };

} // namespace bv
