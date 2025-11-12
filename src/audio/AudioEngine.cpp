#define MINIAUDIO_IMPLEMENTATION
#include "audio/AudioEngine.hpp"
#include <iostream>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace audio {

    AudioEngine::AudioEngine()
        : sampleRate_(44100), bufferFrames_(1024), running_(false), backgroundLoopId_(-1), loopBackground_(false), backgroundLoopPosition_(0), masterVolume_(0.7f), bpm_(174.0), totalSampleCount_(0), currentStep_(0), lastStep_(-1), stepCount_(32)
    {
        peakLevels_[0] = 0.0f;
        peakLevels_[1] = 0.0f;

        // Initialize device to zero
        memset(&device_, 0, sizeof(device_));
    }

AudioEngine::~AudioEngine() {
    stop();
}

bool AudioEngine::initialize(unsigned int sampleRate, unsigned int bufferFrames) {
    sampleRate_ = sampleRate;
    bufferFrames_ = bufferFrames;

    std::cout << "Initializing audio: " << sampleRate << " Hz, buffer size: " << bufferFrames << " frames" << std::endl;

    // Configure miniaudio device
    deviceConfig_ = ma_device_config_init(ma_device_type_playback);
    deviceConfig_.playback.format = ma_format_f32;
    deviceConfig_.playback.channels = 2;
    deviceConfig_.sampleRate = sampleRate_;
    deviceConfig_.dataCallback = audioCallback;
    deviceConfig_.pUserData = this;
    deviceConfig_.periodSizeInFrames = bufferFrames_;

    std::cout << "✓ Audio configured: " << sampleRate_ << " Hz, " << bufferFrames_ << " frames" << std::endl;
    return true;
}

bool AudioEngine::start() {
    if (running_) {
        return true;
    }

    // Initialize the device
    if (ma_device_init(NULL, &deviceConfig_, &device_) != MA_SUCCESS)
    {
        std::cerr << "Failed to initialize miniaudio device" << std::endl;
        return false;
    }

    // Start playback
    if (ma_device_start(&device_) != MA_SUCCESS)
    {
        std::cerr << "Failed to start miniaudio device" << std::endl;
        ma_device_uninit(&device_);
        return false;
    }

    running_ = true;
    std::cout << "Audio engine started (miniaudio: " << sampleRate_
              << " Hz, buffer: " << bufferFrames_ << " frames)" << std::endl;
    return true;
}

void AudioEngine::stop() {
    if (!running_) {
        return;
    }

    ma_device_uninit(&device_);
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
    if (sampleId >= 0 && sampleId < static_cast<int>(samples_.size()))
    {
        backgroundLoopId_ = sampleId;
        loopBackground_ = loop;
        backgroundLoopPosition_ = 0; // Start from beginning, that's it
    }
}

void AudioEngine::stopBackgroundLoop() {
    loopBackground_ = false;
    backgroundLoopId_ = -1;
    backgroundLoopPosition_ = 0;
}

void AudioEngine::setMasterVolume(float volume) {
    masterVolume_ = std::clamp(volume, 0.0f, 1.0f);
}

float AudioEngine::getPeakLevel(int channel) const {
    if (channel < 0 || channel > 1) return 0.0f;

    float peak = peakLevels_[channel].load();
    peakLevels_[channel] = peak * 0.95f; // Decay
    return peak;
}

// Static callback - delegates to instance method
void AudioEngine::audioCallback(ma_device *pDevice, void *pOutput, const void *pInput, ma_uint32 frameCount)
{
    auto *engine = static_cast<AudioEngine *>(pDevice->pUserData);
    auto *output = static_cast<float *>(pOutput);

    engine->mixAudio(output, frameCount);

    (void)pInput; // Unused
}

void AudioEngine::mixAudio(float* outputBuffer, unsigned int nFrames) {
    // Clear output buffer
    std::memset(outputBuffer, 0, nFrames * 2 * sizeof(float));

    // SAMPLE-ACCURATE SEQUENCING - Process step changes frame-by-frame
    if (stepCallback_) {
        double samplesPerBeat = (sampleRate_ * 60.0) / bpm_.load();
        double samplesPerStep = samplesPerBeat / 4.0;  // 16th notes (4 steps per beat)
        
        for (unsigned int frame = 0; frame < nFrames; ++frame) {
            uint64_t samplePos = totalSampleCount_ + frame;
            
            // Calculate current step from sample position
            int step = static_cast<int>((samplePos / samplesPerStep)) % stepCount_;
            
            // Detect step boundary crossing
            if (step != lastStep_) {
                // SYNC FIX: Reset melody position when pattern loops (step 0)
                if (step == 0 && lastStep_ != -1) {
                    backgroundLoopPosition_ = 0;

                    // Part completion detected (wrapped from 31 -> 0)
                    if (partCompleteCallback_)
                    {
                        partCompleteCallback_();
                    }
                }
                
                // Get samples to trigger for this step
                auto samplesToTrigger = stepCallback_(step);
                
                // Trigger all samples for this step
                for (int sampleId : samplesToTrigger) {
                    if (sampleId >= 0 && sampleId < static_cast<int>(samples_.size())) {
                        samples_[sampleId]->trigger();
                    }
                }
                
                lastStep_ = step;
                currentStep_ = step;
            }
        }
        
        // Update total sample count
        totalSampleCount_ += nFrames;
    }

    // Mix all currently playing samples (drums, one-shots)
    for (auto& sample : samples_) {
        if (!sample->isPlaying()) continue;
        
        // Check sample rate compatibility
        if (sample->getSampleRate() != static_cast<int>(sampleRate_))
        {
            continue;
        }

        for (unsigned int frame = 0; frame < nFrames; ++frame) {
            float left = sample->getNextSample(0);
            float right = sample->getNextSample(sample->getChannels() > 1 ? 1 : 0);
            
            outputBuffer[frame * 2 + 0] += left;
            outputBuffer[frame * 2 + 1] += right;
        }
    }

    // Handle background loop (melodies) - DEAD SIMPLE
    if (loopBackground_ && backgroundLoopId_ >= 0 && 
        backgroundLoopId_ < static_cast<int>(samples_.size())) {
        auto& loopSample = samples_[backgroundLoopId_];

        if (loopSample->getSampleRate() != static_cast<int>(sampleRate_))
        {
            // Skip if sample rate doesn't match
            return;
        }

        const auto &data = loopSample->getData();
        size_t totalFrames = loopSample->getFrameCount();
        int channels = loopSample->getChannels();

        if (totalFrames == 0 || channels == 0)
            return;

        // Just copy frames directly from the buffer, wrapping around
        for (unsigned int frame = 0; frame < nFrames; ++frame)
        {
            // Wrap position
            if (backgroundLoopPosition_ >= totalFrames)
            {
                backgroundLoopPosition_ = 0;
            }

            // Read directly from data buffer
            size_t index = backgroundLoopPosition_ * channels;
            float left = data[index];
            float right = (channels > 1) ? data[index + 1] : data[index];

            // Add to output (NO volume change, NO effects)
            outputBuffer[frame * 2 + 0] += left * 0.4f;
            outputBuffer[frame * 2 + 1] += right * 0.4f;

            backgroundLoopPosition_++;
        }
    }
    
    // Apply master volume and detect peaks
    float masterVol = masterVolume_.load();
    float peakL = 0.0f;
    float peakR = 0.0f;

    for (unsigned int frame = 0; frame < nFrames; ++frame) {
        outputBuffer[frame * 2 + 0] *= masterVol;
        outputBuffer[frame * 2 + 1] *= masterVol;

        // Simple clamp to prevent DAC clipping (minimal processing)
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

void AudioEngine::setBPM(double bpm) {
    if (bpm > 0.0 && bpm <= 999.0) {
        bpm_ = bpm;
        std::cout << "[AudioEngine] BPM set to: " << bpm << std::endl;
    }
}

void AudioEngine::setStepCallback(std::function<std::vector<int>(int)> callback) {
    stepCallback_ = callback;
    std::cout << "[AudioEngine] Step callback registered" << std::endl;
}

void AudioEngine::setPartCompleteCallback(std::function<void()> callback)
{
    partCompleteCallback_ = callback;
    std::cout << "[AudioEngine] Part complete callback registered" << std::endl;
}

void AudioEngine::resetSequencer() {
    totalSampleCount_ = 0;
    currentStep_ = 0;
    lastStep_ = -1;
    backgroundLoopPosition_ = 0;
    std::cout << "[AudioEngine] Sequencer reset (sample-accurate)" << std::endl;
}

double AudioEngine::getMelodyLengthSeconds() const {
    if (backgroundLoopId_ < 0 || backgroundLoopId_ >= static_cast<int>(samples_.size())) {
        return 0.0;
    }
    
    auto& sample = samples_[backgroundLoopId_];
    size_t totalFrames = sample->getFrameCount();
    return static_cast<double>(totalFrames) / sampleRate_;
}

double AudioEngine::getMelodyLengthBeats() const {
    double seconds = getMelodyLengthSeconds();
    double beatsPerSecond = bpm_.load() / 60.0;
    return seconds * beatsPerSecond;
}

double AudioEngine::getMelodyProgressSeconds() const {
    if (backgroundLoopId_ < 0 || backgroundLoopId_ >= static_cast<int>(samples_.size())) {
        return 0.0;
    }
    
    return static_cast<double>(backgroundLoopPosition_) / sampleRate_;
}

double AudioEngine::getMelodyProgressBeats() const {
    double seconds = getMelodyProgressSeconds();
    double beatsPerSecond = bpm_.load() / 60.0;
    return seconds * beatsPerSecond;
}

float AudioEngine::getMelodyProgressPercent() const {
    if (backgroundLoopId_ < 0 || backgroundLoopId_ >= static_cast<int>(samples_.size())) {
        return 0.0f;
    }
    
    auto& sample = samples_[backgroundLoopId_];
    size_t totalFrames = sample->getFrameCount();
    
    if (totalFrames == 0) return 0.0f;
    
    return (static_cast<float>(backgroundLoopPosition_) / totalFrames) * 100.0f;
}

} // namespace audio
