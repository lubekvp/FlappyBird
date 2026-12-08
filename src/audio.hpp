#pragma once

#include "sdl2_loader.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <vector>

namespace audio {

enum class Sfx {
    Flap = 0,
    Point,
    Hit,
    Die,
    Swoosh,
    Count
};

class SoundEngine {
public:
    static constexpr int kSampleRate = 44100;

    SoundEngine() {
        generateSounds();
    }

    ~SoundEngine() {
        shutdown();
    }

    bool init(const sdl::Api& api) {
        api_ = &api;
        sdl::AudioSpec desired{};
        desired.freq = kSampleRate;
        desired.format = sdl::AUDIO_S16LSB;
        desired.channels = 1;
        desired.samples = 512;
        desired.callback = &SoundEngine::audioCallback;
        desired.userdata = this;

        sdl::AudioSpec obtained{};
        device_ = api_->OpenAudioDevice(nullptr, 0, &desired, &obtained, 0);
        if (device_ == 0) {
            return false;
        }
        api_->PauseAudioDevice(device_, 0);
        return true;
    }

    void shutdown() {
        if (api_ && device_ != 0) {
            api_->CloseAudioDevice(device_);
            device_ = 0;
        }
    }

    void play(Sfx sfx) {
        if (muted_ || device_ == 0) return;
        size_t idx = static_cast<size_t>(sfx);
        if (idx >= clips_.size()) return;

        std::lock_guard<std::mutex> lock(mutex_);
        // Find a free voice or replace oldest
        for (auto& v : voices_) {
            if (!v.active) {
                v.clipIndex = idx;
                v.pos = 0;
                v.active = true;
                return;
            }
        }
        voices_[0] = {idx, 0, true};
    }

    void toggleMute() { muted_ = !muted_; }
    bool isMuted() const { return muted_; }

private:
    struct Voice {
        size_t clipIndex = 0;
        size_t pos = 0;
        bool active = false;
    };

    const sdl::Api* api_ = nullptr;
    sdl::AudioDeviceID device_ = 0;
    bool muted_ = false;
    std::array<std::vector<int16_t>, static_cast<size_t>(Sfx::Count)> clips_;
    std::array<Voice, 8> voices_{};
    std::mutex mutex_;

    static void audioCallback(void* userdata, uint8_t* stream, int len) {
        auto* self = static_cast<SoundEngine*>(userdata);
        int numSamples = len / static_cast<int>(sizeof(int16_t));
        auto* out = reinterpret_cast<int16_t*>(stream);
        std::memset(stream, 0, static_cast<size_t>(len));

        std::lock_guard<std::mutex> lock(self->mutex_);
        for (int i = 0; i < numSamples; ++i) {
            int32_t mixed = 0;
            for (auto& v : self->voices_) {
                if (!v.active) continue;
                const auto& clip = self->clips_[v.clipIndex];
                if (v.pos < clip.size()) {
                    mixed += clip[v.pos++];
                }
                if (v.pos >= clip.size()) {
                    v.active = false;
                }
            }
            out[i] = static_cast<int16_t>(std::clamp(mixed, -32767, 32767));
        }
    }

    void generateSounds() {
        constexpr double kTwoPi = 6.28318530717958647692;
        uint32_t rng = 0x12345678u;
        auto nextNoise = [&]() -> double {
            rng = rng * 1664525u + 1013904223u;
            return (static_cast<double>(rng & 0xFFFFu) / 32768.0) - 1.0;
        };

        // 1. Flap: quick punchy upward pitch sweep + soft wing puff (110 ms)
        {
            int n = static_cast<int>(kSampleRate * 0.11);
            auto& buf = clips_[static_cast<size_t>(Sfx::Flap)];
            buf.resize(static_cast<size_t>(n));
            double phase = 0.0;
            for (int i = 0; i < n; ++i) {
                double t = static_cast<double>(i) / n;
                double freq = 210.0 + 340.0 * std::pow(t, 0.7);
                phase += kTwoPi * freq / kSampleRate;
                double env = std::sin(3.14159265 * t) * (1.0 - 0.3 * t);
                double tone = std::sin(phase) * 0.7 + std::sin(phase * 2.0) * 0.15;
                double puff = nextNoise() * 0.18 * (1.0 - t);
                double sample = (tone + puff) * env * 0.38;
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::clamp(sample, -1.0, 1.0) * 32000.0);
            }
        }

        // 2. Point: classic crisp arcade B5 (987.77 Hz) -> E6 (1318.51 Hz) chime (260 ms)
        {
            int n = static_cast<int>(kSampleRate * 0.26);
            auto& buf = clips_[static_cast<size_t>(Sfx::Point)];
            buf.resize(static_cast<size_t>(n));
            double phase = 0.0;
            for (int i = 0; i < n; ++i) {
                double sec = static_cast<double>(i) / kSampleRate;
                double freq = (sec < 0.075) ? 987.77 : 1318.51;
                phase += kTwoPi * freq / kSampleRate;
                double env = (sec < 0.075)
                    ? std::min(1.0, sec / 0.005)
                    : std::exp(-(sec - 0.075) * 14.0);
                // Soft square-ish retro synth wave
                double s = std::sin(phase) * 0.65 + (std::sin(phase * 3.0) * 0.18);
                double sample = s * env * 0.36;
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::clamp(sample, -1.0, 1.0) * 32000.0);
            }
        }

        // 3. Hit: sharp smack noise burst + low impact thud (150 ms)
        {
            int n = static_cast<int>(kSampleRate * 0.15);
            auto& buf = clips_[static_cast<size_t>(Sfx::Hit)];
            buf.resize(static_cast<size_t>(n));
            double phase = 0.0;
            for (int i = 0; i < n; ++i) {
                double t = static_cast<double>(i) / n;
                double freq = 140.0 * (1.0 - 0.65 * t);
                phase += kTwoPi * freq / kSampleRate;
                double noise = nextNoise() * std::exp(-t * 14.0) * 0.7;
                double thud = std::sin(phase) * std::exp(-t * 9.0) * 0.85;
                double sample = (noise + thud) * 0.50;
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::clamp(sample, -1.0, 1.0) * 32000.0);
            }
        }

        // 4. Die: downward retro slide whistle (280 ms)
        {
            int n = static_cast<int>(kSampleRate * 0.28);
            auto& buf = clips_[static_cast<size_t>(Sfx::Die)];
            buf.resize(static_cast<size_t>(n));
            double phase = 0.0;
            for (int i = 0; i < n; ++i) {
                double t = static_cast<double>(i) / n;
                double freq = 520.0 * std::pow(0.28, t);
                phase += kTwoPi * freq / kSampleRate;
                double env = (1.0 - t) * std::min(1.0, t * 25.0);
                double wave = std::sin(phase) * 0.6 + ((std::sin(phase) > 0) ? 0.2 : -0.2);
                double sample = wave * env * 0.34;
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::clamp(sample, -1.0, 1.0) * 32000.0);
            }
        }

        // 5. Swoosh: gentle UI transition breath (120 ms)
        {
            int n = static_cast<int>(kSampleRate * 0.12);
            auto& buf = clips_[static_cast<size_t>(Sfx::Swoosh)];
            buf.resize(static_cast<size_t>(n));
            double lp = 0.0;
            for (int i = 0; i < n; ++i) {
                double t = static_cast<double>(i) / n;
                double env = std::sin(3.14159265 * t);
                double cutoff = 0.04 + 0.14 * env;
                lp += cutoff * (nextNoise() - lp);
                double sample = lp * env * 0.45;
                buf[static_cast<size_t>(i)] = static_cast<int16_t>(std::clamp(sample, -1.0, 1.0) * 32000.0);
            }
        }
    }
};

} // namespace audio
