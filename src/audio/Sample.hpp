#pragma once

#include <string>
#include <vector>
#include <sndfile.h>

namespace audio {

/**
 * Sample class - loads and manages a single audio sample
 */
class Sample {
public:
    Sample();
    ~Sample();

    // Load WAV file from disk
    bool load(const std::string& filepath);
    
    // Get sample data for mixing
    const std::vector<float>& getData() const { return data_; }
    
    // Get sample metadata
    size_t getFrameCount() const { return frameCount_; }
    int getSampleRate() const { return sampleRate_; }
    int getChannels() const { return channels_; }
    bool isLoaded() const { return loaded_; }
    
    // Playback state
    void trigger();  // Start playing from beginning
    void stop();     // Stop playback
    bool isPlaying() const { return playing_; }
    size_t getPlaybackPosition() const { return playbackPos_; }
    void setPlaybackPosition(size_t pos) { playbackPos_ = pos; }
    
    // Looping control
    void setLooping(bool loop) { looping_ = loop; }
    bool isLooping() const { return looping_; }
    
    // Get next frame for mixing (returns amplitude, advances position)
    float getNextSample(int channel);
    
    // Volume control
    void setVolume(float volume) { volume_ = volume; }
    float getVolume() const { return volume_; }

private:
    std::vector<float> data_;  // Interleaved audio data
    size_t frameCount_;
    int sampleRate_;
    int channels_;
    bool loaded_;
    
    // Playback state
    bool playing_;
    bool looping_;
    size_t playbackPos_;  // Current position in frames
    float volume_;
};

} // namespace audio

