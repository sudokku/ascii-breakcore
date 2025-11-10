#include "audio/Sample.hpp"
#include <iostream>
#include <cstring>

namespace audio {

Sample::Sample()
    : frameCount_(0)
    , sampleRate_(44100)
    , channels_(2)
    , loaded_(false)
    , playing_(false)
    , looping_(false)
    , playbackPos_(0)
    , volume_(1.0f)
{
}

Sample::~Sample() {
}

bool Sample::load(const std::string& filepath) {
    SF_INFO sfInfo;
    std::memset(&sfInfo, 0, sizeof(sfInfo));
    
    SNDFILE* file = sf_open(filepath.c_str(), SFM_READ, &sfInfo);
    if (!file) {
        std::cerr << "Failed to load sample: " << filepath << std::endl;
        std::cerr << "Error: " << sf_strerror(nullptr) << std::endl;
        return false;
    }
    
    frameCount_ = sfInfo.frames;
    sampleRate_ = sfInfo.samplerate;
    channels_ = sfInfo.channels;
    
    // Read all audio data
    data_.resize(frameCount_ * channels_);
    sf_count_t framesRead = sf_readf_float(file, data_.data(), frameCount_);
    
    sf_close(file);
    
    if (framesRead != static_cast<sf_count_t>(frameCount_)) {
        std::cerr << "Warning: Only read " << framesRead << " frames out of " 
                  << frameCount_ << std::endl;
        frameCount_ = framesRead;
        data_.resize(frameCount_ * channels_);
    }
    
    loaded_ = true;
    std::cout << "Loaded sample: " << filepath 
              << " (" << frameCount_ << " frames, " 
              << channels_ << " channels, " 
              << sampleRate_ << " Hz)";
    
    // Warn about sample rate mismatch
    if (sampleRate_ != 44100) {
        std::cout << " [WARNING: Sample rate mismatch! Expected 44100 Hz]";
    }
    std::cout << std::endl;
    
    return true;
}

void Sample::trigger() {
    if (!loaded_) return;
    playbackPos_ = 0;
    playing_ = true;
}

void Sample::stop() {
    playing_ = false;
    playbackPos_ = 0;
}

float Sample::getNextSample(int channel) {
    if (!playing_ || !loaded_ || channel >= channels_ || frameCount_ == 0) {
        return 0.0f;
    }
    
    // Handle looping with modulo for seamless wraparound
    if (looping_ && playbackPos_ >= frameCount_) {
        playbackPos_ = 0;
    }
    
    // If not looping and we're at the end, stop
    if (!looping_ && playbackPos_ >= frameCount_) {
        playing_ = false;
        return 0.0f;
    }
    
    size_t index = playbackPos_ * channels_ + channel;
    float sample = data_[index] * volume_;
    
    // Only advance position on the last channel to keep sync
    if (channel == channels_ - 1) {
        playbackPos_++;
        
        // If looping, wrap around; if not, check for end
        if (looping_) {
            if (playbackPos_ >= frameCount_) {
                playbackPos_ = 0;  // Seamless wraparound
            }
        } else {
            if (playbackPos_ >= frameCount_) {
                playing_ = false;
            }
        }
    }
    
    return sample;
}

} // namespace audio

