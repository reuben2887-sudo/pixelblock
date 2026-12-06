#pragma once

// Android audio backend: the same square-wave effects as the desktop builds,
// rendered into memory once and played through OpenSL ES buffer queues.

#include "core.hpp"

#include <android/log.h>
#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace {
constexpr const char *kLogTag = "pixelblock";
}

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
            samples_[i] = makeSamples(static_cast<Sfx>(i));
        }
        if (!startEngine()) return;
        const SLuint32 rate = 22050;
        SLDataFormat_PCM format{};
        format.formatType = SL_DATAFORMAT_PCM;
        format.numChannels = 1;
        format.samplesPerSec = rate * 1000;
        format.bitsPerSample = SL_PCMSAMPLEFORMAT_FIXED_16;
        format.containerSize = SL_PCMSAMPLEFORMAT_FIXED_16;
        format.channelMask = SL_SPEAKER_FRONT_CENTER;
        format.endianness = SL_BYTEORDER_LITTLEENDIAN;

        for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
            if (samples_[i].empty()) continue;
            SLDataLocator_AndroidSimpleBufferQueue queueLocator = {
                SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE, 2};
            SLDataSource source = {&queueLocator, &format};
            SLDataLocator_OutputMix mixLocator = {SL_DATALOCATOR_OUTPUTMIX, mixObject_};
            SLDataSink sink = {&mixLocator, nullptr};
            const SLInterfaceID ids[] = {SL_IID_ANDROIDSIMPLEBUFFERQUEUE};
            const SLboolean required[] = {SL_BOOLEAN_TRUE};
            if ((*engine_)->CreateAudioPlayer(engine_, &players_[i], &source, &sink,
                                              1, ids, required) != SL_RESULT_SUCCESS) {
                __android_log_print(ANDROID_LOG_WARN, kLogTag,
                                    "audio: player %d unavailable", i);
                continue;
            }
            if ((*players_[i])->Realize(players_[i], SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) {
                continue;
            }
            (*players_[i])->GetInterface(players_[i], SL_IID_PLAY, &play_[i]);
            (*players_[i])->GetInterface(players_[i], SL_IID_ANDROIDSIMPLEBUFFERQUEUE,
                                         &queues_[i]);
            if (play_[i]) {
                (*play_[i])->SetPlayState(play_[i], SL_PLAYSTATE_PLAYING);
            }
        }
    }

    ~Audio() {
        for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
            if (players_[i]) (*players_[i])->Destroy(players_[i]);
        }
        if (mixObject_) (*mixObject_)->Destroy(mixObject_);
        if (engineObject_) (*engineObject_)->Destroy(engineObject_);
    }

    Audio(const Audio &) = delete;
    Audio &operator=(const Audio &) = delete;

    void play(Sfx effect) {
        if (muted_) return;
        const int index = static_cast<int>(effect);
        if (index < 0 || index >= static_cast<int>(Sfx::Count)) return;
        if (!queues_[index] || samples_[index].empty()) return;
        (*queues_[index])->Clear(queues_[index]);
        (*queues_[index])->Enqueue(queues_[index], samples_[index].data(),
                                   samples_[index].size() * sizeof(std::int16_t));
    }

    void toggle() {
        muted_ = !muted_;
        if (!muted_) return;
        for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
            if (play_[i]) (*play_[i])->SetPlayState(play_[i], SL_PLAYSTATE_STOPPED);
            if (play_[i]) (*play_[i])->SetPlayState(play_[i], SL_PLAYSTATE_PLAYING);
        }
    }

    bool muted() const { return muted_; }

private:
    using Samples = std::vector<std::int16_t>;

    bool startEngine() {
        if (slCreateEngine(&engineObject_, 0, nullptr, 0, nullptr, nullptr) != SL_RESULT_SUCCESS) {
            __android_log_print(ANDROID_LOG_WARN, kLogTag, "audio: no OpenSL engine");
            return false;
        }
        if ((*engineObject_)->Realize(engineObject_, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) {
            return false;
        }
        if ((*engineObject_)->GetInterface(engineObject_, SL_IID_ENGINE, &engine_) !=
            SL_RESULT_SUCCESS) {
            return false;
        }
        if ((*engine_)->CreateOutputMix(engine_, &mixObject_, 0, nullptr, nullptr) !=
            SL_RESULT_SUCCESS) {
            return false;
        }
        const bool ok = (*mixObject_)->Realize(mixObject_, SL_BOOLEAN_FALSE) == SL_RESULT_SUCCESS;
        if (ok) __android_log_print(ANDROID_LOG_INFO, kLogTag, "audio: ready");
        return ok;
    }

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

    SLObjectItf engineObject_ = nullptr;
    SLEngineItf engine_ = nullptr;
    SLObjectItf mixObject_ = nullptr;
    SLObjectItf players_[static_cast<int>(Sfx::Count)]{};
    SLPlayItf play_[static_cast<int>(Sfx::Count)]{};
    SLAndroidSimpleBufferQueueItf queues_[static_cast<int>(Sfx::Count)]{};
    Samples samples_[static_cast<int>(Sfx::Count)];
    bool muted_ = false;
};
