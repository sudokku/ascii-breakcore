#pragma once

#include <chrono>
#include <functional>

namespace core {

/**
 * Sequencer - handles BPM-based timing and event scheduling
 */
class Sequencer {
public:
    Sequencer();
    
    // Set tempo
    void setBPM(double bpm);
    double getBPM() const { return bpm_; }
    
    // Start/stop the sequencer clock
    void start();
    void stop();
    void reset();
    bool isRunning() const { return running_; }
    
    // Get current beat position
    double getCurrentBeat() const;
    int getCurrentStep() const;  // Quantized to 16th notes
    
    // Time utilities
    double getSecondsSinceStart() const;
    double beatsToSeconds(double beats) const;
    double secondsToBeats(double seconds) const;

private:
    double bpm_;
    bool running_;
    std::chrono::steady_clock::time_point startTime_;
    std::chrono::steady_clock::time_point pauseTime_;
    double pausedDuration_;  // Accumulated pause time in seconds
};

} // namespace core

