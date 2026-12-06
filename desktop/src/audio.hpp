#pragma once

#include "core.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <mutex>
#include <thread>
#include <unistd.h>
#include <vector>

enum class Sfx {
    Apple,
    BrickHit,
    LineClear,
    GameOver,
    Crash,
    LevelComplete
};

class Audio {
public:
    Audio() : available_(access("/usr/bin/aplay", X_OK) == 0),
              worker_(&Audio::workerMain, this) {}

    ~Audio() {
        stop_ = true;
        if (worker_.joinable()) worker_.join();
    }

    Audio(const Audio &) = delete;
    Audio &operator=(const Audio &) = delete;

    void play(Sfx effect) {
        if (muted_ || !available_) return;
        std::vector<std::int16_t> samples;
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
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.size() >= 8) return;
        queue_.push_back(std::move(samples));
    }

    void toggle() {
        muted_ = !muted_;
        if (muted_) {
            std::lock_guard<std::mutex> lock(mutex_);
            queue_.clear();
        }
    }

    bool muted() const { return muted_; }

private:
    static void addTone(std::vector<std::int16_t> &samples, double frequency,
                        int durationMs, double volume) {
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

    static void addCrash(std::vector<std::int16_t> &samples) {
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

    void workerMain() {
        while (!stop_) {
            std::vector<std::int16_t> samples;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                if (!queue_.empty()) {
                    samples = std::move(queue_.front());
                    queue_.pop_front();
                }
            }
            if (samples.empty()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                continue;
            }
            if (muted_) continue;
            FILE *pipe = popen("/usr/bin/aplay -q -t raw -f S16_LE -r 22050 -c 1 2>/dev/null", "w");
            if (!pipe) {
                available_ = false;
                continue;
            }
            std::fwrite(samples.data(), sizeof(std::int16_t), samples.size(), pipe);
            pclose(pipe);
        }
    }

    std::atomic<bool> available_{false};
    std::atomic<bool> muted_{false};
    std::atomic<bool> stop_{false};
    std::deque<std::vector<std::int16_t>> queue_;
    std::mutex mutex_;
    std::thread worker_;
};
