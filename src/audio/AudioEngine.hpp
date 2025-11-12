#pragma once

#include "miniaudio.h"
#include <memory>
#include <vector>
#include <atomic>
#include <functional>
#include "audio/Sample.hpp"

namespace audio {

/**
 * AudioEngine - manages real-time audio playback using miniaudio
 * Handles mixing of multiple samples and background loops
 * Now includes sample-accurate sequencing for tight timing
 */
class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    // Initialize audio system
    bool initialize(unsigned int sampleRate = 44100, unsigned int bufferFrames = 256);
    
    // Start/stop audio stream
    bool start();
    void stop();
    bool isRunning() const;
    
    // Sample management
    int loadSample(const std::string& filepath);  // Returns sample ID
    void playSample(int sampleId);
    void stopSample(int sampleId);
    
    // Background loop (plays continuously)
    void setBackgroundLoop(int sampleId, bool loop = true);
    void stopBackgroundLoop();
    
    // Volume control
    void setMasterVolume(float volume);
    float getMasterVolume() const { return masterVolume_; }
    
    // Get current peak level for visualization (0.0 - 1.0)
    float getPeakLevel(int channel) const;
    
    // Sample-accurate sequencing
    void setBPM(double bpm);
    double getBPM() const { return bpm_; }
    void setStepCallback(std::function<std::vector<int>(int)> callback);
    void setPartCompleteCallback(std::function<void()> callback);
    void resetSequencer();
    int getCurrentStep() const { return currentStep_; }
    
    // Melody progress tracking
    double getMelodyLengthSeconds() const;
    double getMelodyLengthBeats() const;
    double getMelodyProgressSeconds() const;
    double getMelodyProgressBeats() const;
    float getMelodyProgressPercent() const;

private:
    // miniaudio callback
    static void audioCallback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount);
    
    // Internal mixing logic
    void mixAudio(float* outputBuffer, unsigned int nFrames);
    
    ma_device device_;
    ma_device_config deviceConfig_;
    unsigned int sampleRate_;
    unsigned int bufferFrames_;
    std::atomic<bool> running_;
    
    // Sample storage
    std::vector<std::shared_ptr<Sample>> samples_;
    
    // Background loop
    int backgroundLoopId_;
    bool loopBackground_;
    size_t backgroundLoopPosition_;
    
    // Volume
    std::atomic<float> masterVolume_;
    
    // Peak detection for visualization
    mutable std::atomic<float> peakLevels_[2];
    
    // Sample-accurate sequencing
    std::atomic<double> bpm_;
    std::atomic<uint64_t> totalSampleCount_;  // Total samples processed since start
    std::atomic<int> currentStep_;
    int lastStep_;
    int stepCount_;  // Total steps in pattern (usually 32)
    std::function<std::vector<int>(int)> stepCallback_;  // Gets samples for a step
    std::function<void()> partCompleteCallback_;         // Called when pattern completes (step 31->0)
    std::vector<int> pendingSamples_;  // Samples to trigger in current buffer
};

} // namespace audio

