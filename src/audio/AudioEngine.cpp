#include "audio/AudioEngine.hpp"
#include <iostream>
#include <algorithm>
#include <cmath>

namespace audio {

AudioEngine::AudioEngine()
    : sampleRate_(44100)
    , bufferFrames_(256)
    , running_(false)
    , backgroundLoopId_(-1)
    , loopBackground_(false)
    , backgroundLoopPosition_(0)
    , masterVolume_(0.7f)
{
    peakLevels_[0] = 0.0f;
    peakLevels_[1] = 0.0f;
}

AudioEngine::~AudioEngine() {
    stop();
}

bool AudioEngine::initialize(unsigned int sampleRate, unsigned int bufferFrames) {
    sampleRate_ = sampleRate;
    bufferFrames_ = bufferFrames;
    
    if (audio_.getDeviceCount() < 1) {
        std::cerr << "No audio devices found!" << std::endl;
        return false;
    }
    
    // Get default output device
    RtAudio::DeviceInfo info = audio_.getDeviceInfo(audio_.getDefaultOutputDevice());
    std::cout << "Using audio device: " << info.name << std::endl;
    
    return true;
}

bool AudioEngine::start() {
    if (running_) {
        return true;
    }
    
    RtAudio::StreamParameters parameters;
    parameters.deviceId = audio_.getDefaultOutputDevice();
    parameters.nChannels = 2;  // Stereo
    parameters.firstChannel = 0;
    
    RtAudioErrorType result = audio_.openStream(&parameters, nullptr, RTAUDIO_FLOAT32,
                                                sampleRate_, &bufferFrames_,
                                                &AudioEngine::audioCallback, this);
    
    if (result != RTAUDIO_NO_ERROR) {
        std::cerr << "RtAudio error opening stream" << std::endl;
        return false;
    }
    
    result = audio_.startStream();
    if (result != RTAUDIO_NO_ERROR) {
        std::cerr << "RtAudio error starting stream" << std::endl;
        return false;
    }
    
    running_ = true;
    std::cout << "Audio engine started (sample rate: " << sampleRate_ 
              << " Hz, buffer: " << bufferFrames_ << " frames)" << std::endl;
    return true;
}

void AudioEngine::stop() {
    if (!running_) {
        return;
    }
    
    if (audio_.isStreamRunning()) {
        audio_.stopStream();
    }
    if (audio_.isStreamOpen()) {
        audio_.closeStream();
    }
    running_ = false;
    std::cout << "Audio engine stopped" << std::endl;
}

bool AudioEngine::isRunning() const {
    return running_;
}

int AudioEngine::loadSample(const std::string& filepath) {
    auto sample = std::make_shared<Sample>();
    if (!sample->load(filepath)) {
        return -1;
    }
    
    samples_.push_back(sample);
    return static_cast<int>(samples_.size() - 1);
}

void AudioEngine::playSample(int sampleId) {
    if (sampleId >= 0 && sampleId < static_cast<int>(samples_.size())) {
        samples_[sampleId]->trigger();
    }
}

void AudioEngine::stopSample(int sampleId) {
    if (sampleId >= 0 && sampleId < static_cast<int>(samples_.size())) {
        samples_[sampleId]->stop();
    }
}

void AudioEngine::setBackgroundLoop(int sampleId, bool loop) {
    backgroundLoopId_ = sampleId;
    loopBackground_ = loop;
    backgroundLoopPosition_ = 0;
    
    if (sampleId >= 0 && sampleId < static_cast<int>(samples_.size())) {
        samples_[sampleId]->trigger();
    }
}

void AudioEngine::stopBackgroundLoop() {
    if (backgroundLoopId_ >= 0 && backgroundLoopId_ < static_cast<int>(samples_.size())) {
        samples_[backgroundLoopId_]->stop();
    }
    backgroundLoopId_ = -1;
}

void AudioEngine::setMasterVolume(float volume) {
    masterVolume_ = std::clamp(volume, 0.0f, 1.0f);
}

float AudioEngine::getPeakLevel(int channel) const {
    if (channel < 0 || channel > 1) return 0.0f;
    float level = peakLevels_[channel];
    peakLevels_[channel] = 0.0f;  // Reset after reading
    return level;
}

// Static callback - delegates to instance method
int AudioEngine::audioCallback(void* outputBuffer, void* /*inputBuffer*/,
                               unsigned int nBufferFrames, double /*streamTime*/,
                               RtAudioStreamStatus status, void* userData) {
    if (status) {
        std::cerr << "Audio stream underflow or overflow detected!" << std::endl;
    }
    
    auto* engine = static_cast<AudioEngine*>(userData);
    auto* buffer = static_cast<float*>(outputBuffer);
    
    engine->mixAudio(buffer, nBufferFrames);
    
    return 0;
}

void AudioEngine::mixAudio(float* outputBuffer, unsigned int nFrames) {
    // Clear output buffer
    std::fill_n(outputBuffer, nFrames * 2, 0.0f);
    
    float peakL = 0.0f;
    float peakR = 0.0f;
    
    // Mix all playing samples
    for (auto& sample : samples_) {
        if (!sample->isPlaying()) continue;
        
        // Check sample rate compatibility
        if (sample->getSampleRate() != static_cast<int>(sampleRate_)) {
            // Skip samples with mismatched sample rates for now
            // TODO: Implement resampling
            continue;
        }
        
        for (unsigned int frame = 0; frame < nFrames; ++frame) {
            float left = sample->getNextSample(0);
            float right = sample->getNextSample(sample->getChannels() > 1 ? 1 : 0);
            
            outputBuffer[frame * 2 + 0] += left;
            outputBuffer[frame * 2 + 1] += right;
        }
    }
    
    // Handle background loop
    if (loopBackground_ && backgroundLoopId_ >= 0 && 
        backgroundLoopId_ < static_cast<int>(samples_.size())) {
        auto& loopSample = samples_[backgroundLoopId_];
        
        // Check sample rate compatibility
        if (loopSample->getSampleRate() == static_cast<int>(sampleRate_)) {
            for (unsigned int frame = 0; frame < nFrames; ++frame) {
                if (!loopSample->isPlaying()) {
                    loopSample->trigger();  // Restart loop
                }
                
                float left = loopSample->getNextSample(0);
                float right = loopSample->getNextSample(loopSample->getChannels() > 1 ? 1 : 0);
                
                outputBuffer[frame * 2 + 0] += left * 0.3f;  // Lower volume for background
                outputBuffer[frame * 2 + 1] += right * 0.3f;
            }
        }
    }
    
    // Apply master volume and detect peaks
    float masterVol = masterVolume_.load();
    for (unsigned int frame = 0; frame < nFrames; ++frame) {
        outputBuffer[frame * 2 + 0] *= masterVol;
        outputBuffer[frame * 2 + 1] *= masterVol;
        
        // Clamp to prevent clipping
        outputBuffer[frame * 2 + 0] = std::clamp(outputBuffer[frame * 2 + 0], -1.0f, 1.0f);
        outputBuffer[frame * 2 + 1] = std::clamp(outputBuffer[frame * 2 + 1], -1.0f, 1.0f);
        
        // Track peaks
        peakL = std::max(peakL, std::abs(outputBuffer[frame * 2 + 0]));
        peakR = std::max(peakR, std::abs(outputBuffer[frame * 2 + 1]));
    }
    
    // Update peak levels for visualization
    peakLevels_[0] = std::max(peakLevels_[0].load(), peakL);
    peakLevels_[1] = std::max(peakLevels_[1].load(), peakR);
}

} // namespace audio

