#include "AudioManager.h"
#include "AssetManager.h"

#include <algorithm>
#include <cstring>
#include <fstream>

namespace bv {

    AudioManager::AudioManager() = default;

    AudioManager::~AudioManager() {
        shutdown();
    }

    bool AudioManager::load_wav_file(const std::wstring& path, WavData& outWav) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file.is_open()) return false;

        std::streamsize size = file.tellg();
        if (size < 44) return false;
        file.seekg(0, std::ios::beg);

        std::vector<uint8_t> raw(static_cast<size_t>(size));
        if (!file.read(reinterpret_cast<char*>(raw.data()), size)) return false;

        if (std::memcmp(raw.data(), "RIFF", 4) != 0 || std::memcmp(raw.data() + 8, "WAVE", 4) != 0) {
            return false;
        }

        size_t pos = 12;
        bool gotFmt = false;
        bool gotData = false;
        while (pos + 8 <= raw.size()) {
            char chunkId[4];
            std::memcpy(chunkId, raw.data() + pos, 4);
            uint32_t chunkSize = 0;
            std::memcpy(&chunkSize, raw.data() + pos + 4, 4);
            pos += 8;

            if (pos + chunkSize > raw.size()) break;

            if (std::memcmp(chunkId, "fmt ", 4) == 0 && chunkSize >= 16) {
                std::memset(&outWav.format, 0, sizeof(WAVEFORMATEX));
                std::memcpy(&outWav.format, raw.data() + pos, std::min<size_t>(chunkSize, sizeof(WAVEFORMATEX)));
                gotFmt = true;
            }
            else if (std::memcmp(chunkId, "data", 4) == 0) {
                outWav.pcm.assign(raw.begin() + pos, raw.begin() + pos + chunkSize);
                gotData = true;
            }
            pos += chunkSize + (chunkSize & 1u);
        }

        outWav.valid = gotFmt && gotData && !outWav.pcm.empty();
        return outWav.valid;
    }

    bool AudioManager::initialize(const AssetManager& assets) {
        if (initialized_) return true;

        HRESULT hr = XAudio2Create(&xaudio_, 0, XAUDIO2_DEFAULT_PROCESSOR);
        if (FAILED(hr) || !xaudio_) return false;

        hr = xaudio_->CreateMasteringVoice(&masteringVoice_);
        if (FAILED(hr) || !masteringVoice_) {
            xaudio_->Release();
            xaudio_ = nullptr;
            return false;
        }

        load_wav_file(assets.resolve_asset_path(L"Sounds\\Music\\boardverse_theme.wav"), musicWav_);

        const std::pair<SfxId, const wchar_t*> sfxFiles[] = {
            { SfxId::Click,       L"Sounds\\Effects\\click.wav" },
            { SfxId::Navigate,    L"Sounds\\Effects\\navigate.wav" },
            { SfxId::SelectGame,  L"Sounds\\Effects\\select_game.wav" },
            { SfxId::StartMatch,  L"Sounds\\Effects\\start_match.wav" },
            { SfxId::ValidMove,   L"Sounds\\Effects\\valid_move.wav" },
            { SfxId::InvalidMove, L"Sounds\\Effects\\invalid_move.wav" },
            { SfxId::Victory,     L"Sounds\\Effects\\victory.wav" },
            { SfxId::Draw,        L"Sounds\\Effects\\draw.wav" },
            { SfxId::Restart,     L"Sounds\\Effects\\restart.wav" }
        };

        for (const auto& entry : sfxFiles) {
            WavData wav;
            if (load_wav_file(assets.resolve_asset_path(entry.second), wav)) {
                sfxWavs_[static_cast<int>(entry.first)] = std::move(wav);
            }
        }

        initialized_ = true;
        return true;
    }

    void AudioManager::shutdown() {
        stop_music();
        for (auto* v : activeSfxVoices_) {
            if (v) {
                v->Stop(0);
                v->DestroyVoice();
            }
        }
        activeSfxVoices_.clear();

        if (masteringVoice_) {
            masteringVoice_->DestroyVoice();
            masteringVoice_ = nullptr;
        }
        if (xaudio_) {
            xaudio_->Release();
            xaudio_ = nullptr;
        }
        initialized_ = false;
    }

    void AudioManager::start_music() {
        if (!initialized_ || !musicEnabled_ || !musicWav_.valid) return;
        if (musicVoice_) return;

        if (FAILED(xaudio_->CreateSourceVoice(&musicVoice_, &musicWav_.format))) {
            musicVoice_ = nullptr;
            return;
        }

        XAUDIO2_BUFFER buf{};
        buf.AudioBytes = static_cast<UINT32>(musicWav_.pcm.size());
        buf.pAudioData = musicWav_.pcm.data();
        buf.Flags = XAUDIO2_END_OF_STREAM;
        buf.LoopCount = XAUDIO2_LOOP_INFINITE;

        musicVoice_->SetVolume(musicVolume_ * 0.45f);
        musicVoice_->SubmitSourceBuffer(&buf);
        musicVoice_->Start(0);
    }

    void AudioManager::stop_music() {
        if (musicVoice_) {
            musicVoice_->Stop(0);
            musicVoice_->DestroyVoice();
            musicVoice_ = nullptr;
        }
    }

    void AudioManager::reap_finished_sfx_voices() {
        auto it = activeSfxVoices_.begin();
        while (it != activeSfxVoices_.end()) {
            IXAudio2SourceVoice* v = *it;
            XAUDIO2_VOICE_STATE st{};
            v->GetState(&st);
            if (st.BuffersQueued == 0) {
                v->DestroyVoice();
                it = activeSfxVoices_.erase(it);
            }
            else {
                ++it;
            }
        }
    }

    void AudioManager::play_sfx(SfxId id) {
        if (!initialized_ || !sfxEnabled_) return;
        auto it = sfxWavs_.find(static_cast<int>(id));
        if (it == sfxWavs_.end() || !it->second.valid) return;

        reap_finished_sfx_voices();
        if (activeSfxVoices_.size() > 16) return;

        IXAudio2SourceVoice* voice = nullptr;
        if (FAILED(xaudio_->CreateSourceVoice(&voice, &it->second.format)) || !voice) return;

        XAUDIO2_BUFFER buf{};
        buf.AudioBytes = static_cast<UINT32>(it->second.pcm.size());
        buf.pAudioData = it->second.pcm.data();
        buf.Flags = XAUDIO2_END_OF_STREAM;

        voice->SetVolume(sfxVolume_);
        if (SUCCEEDED(voice->SubmitSourceBuffer(&buf)) && SUCCEEDED(voice->Start(0))) {
            activeSfxVoices_.push_back(voice);
        }
        else {
            voice->DestroyVoice();
        }
    }

    void AudioManager::set_music_enabled(bool enabled) {
        musicEnabled_ = enabled;
        if (enabled) start_music();
        else stop_music();
    }

    void AudioManager::set_music_volume(float vol) {
        musicVolume_ = std::clamp(vol, 0.0f, 1.0f);
        if (musicVoice_) {
            musicVoice_->SetVolume(musicVolume_ * 0.45f);
        }
    }

    void AudioManager::set_sfx_enabled(bool enabled) {
        sfxEnabled_ = enabled;
    }

    void AudioManager::set_sfx_volume(float vol) {
        sfxVolume_ = std::clamp(vol, 0.0f, 1.0f);
    }

} // namespace bv
