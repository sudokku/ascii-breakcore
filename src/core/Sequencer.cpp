#include "core/Sequencer.hpp"
#include <iostream>

namespace core {

Sequencer::Sequencer()
    : bpm_(140.0)
    , running_(false)
    , pausedDuration_(0.0)
{
}

void Sequencer::setBPM(double bpm) {
    if (bpm > 0.0 && bpm <= 999.0) {
        bpm_ = bpm;
        std::cout << "BPM set to: " << bpm_ << std::endl;
    }
}

void Sequencer::start() {
    if (!running_) {
        if (pausedDuration_ > 0.0) {
            // Resuming from pause - adjust start time
            auto now = std::chrono::steady_clock::now();
            auto pauseDuration = std::chrono::duration_cast<std::chrono::microseconds>(
                now - pauseTime_
            );
            pausedDuration_ += pauseDuration.count() / 1000000.0;
        } else {
            // Fresh start
            startTime_ = std::chrono::steady_clock::now();
            pausedDuration_ = 0.0;
        }
        running_ = true;
    }
}

void Sequencer::stop() {
    if (running_) {
        pauseTime_ = std::chrono::steady_clock::now();
        running_ = false;
    }
}

void Sequencer::reset() {
    startTime_ = std::chrono::steady_clock::now();
    pausedDuration_ = 0.0;
    running_ = false;
}

double Sequencer::getCurrentBeat() const {
    if (!running_) return 0.0;
    return secondsToBeats(getSecondsSinceStart());
}

int Sequencer::getCurrentStep() const {
    // Returns 16th note step (0-15 for one bar)
    double beat = getCurrentBeat();
    int step = static_cast<int>(beat * 4) % 16;
    return step;
}

double Sequencer::getSecondsSinceStart() const {
    if (!running_) return pausedDuration_;
    
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
        now - startTime_
    );
    return duration.count() / 1000000.0;
}

double Sequencer::beatsToSeconds(double beats) const {
    // 60 seconds per minute / BPM = seconds per beat
    return (beats * 60.0) / bpm_;
}

double Sequencer::secondsToBeats(double seconds) const {
    // BPM / 60 = beats per second
    return (seconds * bpm_) / 60.0;
}

} // namespace core

