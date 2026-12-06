#pragma once

#include "core.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>
#include <mmsystem.h>

enum class Sfx {
    Apple,
    BrickHit,
    LineClear,
    GameOver,
    Crash,
    LevelComplete,
    Count
};

class Audio {
public:
    Audio() {
        sounds_[static_cast<int>(Sfx::Apple)] = makeSound(Sfx::Apple);
        sounds_[static_cast<int>(Sfx::BrickHit)] = makeSound(Sfx::BrickHit);
        sounds_[static_cast<int>(Sfx::LineClear)] = makeSound(Sfx::LineClear);
        sounds_[static_cast<int>(Sfx::GameOver)] = makeSound(Sfx::GameOver);
        sounds_[static_cast<int>(Sfx::Crash)] = makeSound(Sfx::Crash);
        sounds_[static_cast<int>(Sfx::LevelComplete)] = makeSound(Sfx::LevelComplete);
    }

    ~Audio() { PlaySoundW(nullptr, nullptr, 0); }

    void play(Sfx effect) {
        if (muted_) return;
        const auto &wave = sounds_[static_cast<int>(effect)];
        if (wave.empty()) return;
        PlaySoundA(reinterpret_cast<LPCSTR>(wave.data()), nullptr,
                   SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }

    void toggle() {
        muted_ = !muted_;
        if (muted_) PlaySoundW(nullptr, nullptr, 0);
    }

    bool muted() const { return muted_; }

private:
    using Samples = std::vector<std::int16_t>;

    static void addTone(Samples &samples, double frequency, int durationMs, double volume) {
        constexpr int rate = 22050;
        const int count = rate * durationMs / 1000;
        const int attack = std::max(1, rate * 3 / 1000);
        const int release = std::max(1, rate * 22 / 1000);
        double phase = 0.0;
        for (int i = 0; i < count; ++i) {
            const double square = phase < 0.25 ? 1.0 : -1.0;
            phase += frequency / rate;
            if (phase >= 1.0) phase -= 1.0;
            const double fadeIn = std::min(1.0, static_cast<double>(i) / attack);
            const double fadeOut = std::min(1.0, static_cast<double>(count - i - 1) / release);
            samples.push_back(static_cast<std::int16_t>(square * volume * std::min(fadeIn, fadeOut) * 32767.0));
        }
        samples.insert(samples.end(), rate / 200, 0);
    }

    static void addCrash(Samples &samples) {
        constexpr int rate = 22050;
        const int screechCount = rate / 10;
        double phase = 0.0;
        for (int i = 0; i < screechCount; ++i) {
            const double t = static_cast<double>(i) / screechCount;
            const double frequency = 1300.0 - 650.0 * t;
            const double square = phase < 0.3 ? 1.0 : -1.0;
            phase += frequency / rate;
            if (phase >= 1.0) phase -= 1.0;
            samples.push_back(static_cast<std::int16_t>(square * (1.0 - t) * 0.14 * 32767.0));
        }
        const int bangCount = rate / 8;
        std::uint32_t state = 0x12345678;
        int low = 0;
        for (int i = 0; i < bangCount; ++i) {
            state = (state >> 1) ^ ((0u - (state & 1u)) & 0xB400u);
            const int noise = static_cast<int>(state & 0xffff) - 32768;
            low = (low * 3 + noise) / 4;
            const double t = static_cast<double>(i) / bangCount;
            const double envelope = (1.0 - t) * (1.0 - t);
            const double thump = (i * 75) % rate < rate / 2 ? 0.16 : -0.16;
            const double value = (low / 32768.0 * 0.42 + thump) * envelope;
            samples.push_back(static_cast<std::int16_t>(std::clamp(value * 32767.0, -32767.0, 32767.0)));
        }
    }

    static Samples makeSamples(Sfx effect) {
        Samples samples;
        switch (effect) {
            case Sfx::Apple:
                addTone(samples, 880, 55, 0.15);
                addTone(samples, 1320, 75, 0.14);
                break;
            case Sfx::BrickHit:
                addTone(samples, 900, 35, 0.12);
                addTone(samples, 1320, 35, 0.10);
                break;
            case Sfx::LineClear:
                addTone(samples, 660, 55, 0.13);
                addTone(samples, 880, 55, 0.13);
                addTone(samples, 1100, 65, 0.13);
                addTone(samples, 1320, 105, 0.14);
                break;
            case Sfx::GameOver:
                addTone(samples, 440, 100, 0.14);
                addTone(samples, 349, 110, 0.13);
                addTone(samples, 262, 180, 0.13);
                break;
            case Sfx::Crash:
                addCrash(samples);
                break;
            case Sfx::LevelComplete:
                addTone(samples, 523, 65, 0.13);
                addTone(samples, 659, 65, 0.13);
                addTone(samples, 784, 65, 0.13);
                addTone(samples, 1047, 130, 0.14);
                break;
            default:
                break;
        }
        return samples;
    }

    static void put16(std::vector<BYTE> &data, std::uint16_t value) {
        data.push_back(static_cast<BYTE>(value));
        data.push_back(static_cast<BYTE>(value >> 8));
    }

    static void put32(std::vector<BYTE> &data, std::uint32_t value) {
        data.push_back(static_cast<BYTE>(value));
        data.push_back(static_cast<BYTE>(value >> 8));
        data.push_back(static_cast<BYTE>(value >> 16));
        data.push_back(static_cast<BYTE>(value >> 24));
    }

    static std::vector<BYTE> makeSound(Sfx effect) {
        const Samples samples = makeSamples(effect);
        const std::uint32_t dataBytes = static_cast<std::uint32_t>(samples.size() * sizeof(std::int16_t));
        std::vector<BYTE> wave;
        wave.reserve(44 + dataBytes);
        wave.insert(wave.end(), {'R', 'I', 'F', 'F'});
        put32(wave, 36 + dataBytes);
        wave.insert(wave.end(), {'W', 'A', 'V', 'E'});
        wave.insert(wave.end(), {'f', 'm', 't', ' '});
        put32(wave, 16);
        put16(wave, 1);
        put16(wave, 1);
        put32(wave, 22050);
        put32(wave, 22050 * 2);
        put16(wave, 2);
        put16(wave, 16);
        wave.insert(wave.end(), {'d', 'a', 't', 'a'});
        put32(wave, dataBytes);
        const auto *raw = reinterpret_cast<const BYTE *>(samples.data());
        wave.insert(wave.end(), raw, raw + dataBytes);
        return wave;
    }

    std::array<std::vector<BYTE>, static_cast<std::size_t>(Sfx::Count)> sounds_{};
    bool muted_ = false;
};
