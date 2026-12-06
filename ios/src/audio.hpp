#pragma once

#include "core.hpp"

#import <AVFoundation/AVFoundation.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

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
        for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
            data_[i] = nil;
            players_[i] = nil;
        }
        for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
            const std::vector<std::uint8_t> wave = makeSound(static_cast<Sfx>(i));
            if (wave.empty()) continue;
            NSData *data = [NSData dataWithBytes:wave.data() length:wave.size()];
            NSError *error = nil;
            AVAudioPlayer *player = [[AVAudioPlayer alloc] initWithData:data error:&error];
            if (!player) continue;
            [player prepareToPlay];
            data_[i] = data;
            players_[i] = player;
        }
    }

    ~Audio() {
        for (AVAudioPlayer *player : players_) {
            [player stop];
        }
    }

    Audio(const Audio &) = delete;
    Audio &operator=(const Audio &) = delete;

    void play(Sfx effect) {
        if (muted_) return;
        AVAudioPlayer *player = players_[static_cast<int>(effect)];
        if (!player) return;
        player.currentTime = 0;
        [player play];
    }

    void toggle() {
        muted_ = !muted_;
        if (muted_) {
            for (AVAudioPlayer *player : players_) [player stop];
        }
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
            samples.push_back(static_cast<std::int16_t>(
                square * volume * std::min(fadeIn, fadeOut) * 32767.0));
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
            samples.push_back(
                static_cast<std::int16_t>(square * (1.0 - t) * 0.14 * 32767.0));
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
            samples.push_back(static_cast<std::int16_t>(
                std::clamp(value * 32767.0, -32767.0, 32767.0)));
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

    static void put16(std::vector<std::uint8_t> &data, std::uint16_t value) {
        data.push_back(static_cast<std::uint8_t>(value));
        data.push_back(static_cast<std::uint8_t>(value >> 8));
    }

    static void put32(std::vector<std::uint8_t> &data, std::uint32_t value) {
        data.push_back(static_cast<std::uint8_t>(value));
        data.push_back(static_cast<std::uint8_t>(value >> 8));
        data.push_back(static_cast<std::uint8_t>(value >> 16));
        data.push_back(static_cast<std::uint8_t>(value >> 24));
    }

    static std::vector<std::uint8_t> makeSound(Sfx effect) {
        const Samples samples = makeSamples(effect);
        const std::uint32_t dataBytes =
            static_cast<std::uint32_t>(samples.size() * sizeof(std::int16_t));
        std::vector<std::uint8_t> wave;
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
        const auto *raw = reinterpret_cast<const std::uint8_t *>(samples.data());
        wave.insert(wave.end(), raw, raw + dataBytes);
        return wave;
    }

    NSData *data_[static_cast<std::size_t>(Sfx::Count)]{};
    AVAudioPlayer *players_[static_cast<std::size_t>(Sfx::Count)]{};
    bool muted_ = false;};
