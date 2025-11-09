#pragma once

#include <RtAudio.h>
#include <memory>
#include <vector>
#include <atomic>
#include "audio/Sample.hpp"

namespace audio {

/**
 * AudioEngine - manages real-time audio playback using RtAudio
 * Handles mixing of multiple samples and background loops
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

private:
    // RtAudio callback
    static int audioCallback(void* outputBuffer, void* inputBuffer,
                            unsigned int nBufferFrames, double streamTime,
                            RtAudioStreamStatus status, void* userData);
    
    // Internal mixing logic
    void mixAudio(float* outputBuffer, unsigned int nFrames);
    
    RtAudio audio_;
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
};

} // namespace audio

