#pragma once

#include <string>
#include <vector>
#include <map>

namespace core {

// Represents a single audio track (hats, kicks, drums, percs)
struct Track {
    std::string name;
    std::string description;
    std::vector<int> sampleIds;          // Audio engine IDs
    std::vector<std::vector<int>> pattern; // Generated pattern [step][samples]
    bool enabled;
    
    Track() : enabled(true) {}
};

class TrackManager {
public:
    TrackManager();
    
    // Track management
    void addTrack(const std::string& trackId, const std::string& name, const std::string& desc);
    void addSampleToTrack(const std::string& trackId, int sampleId);
    
    // Pattern generation
    void generatePatterns(const std::string& seed, int stepCount = 32);
    
    // Playback control
    void toggleTrack(const std::string& trackId);
    void enableTrack(const std::string& trackId, bool enabled);
    void enableAllTracks();
    void resetAllTracks();
    
    // Get samples to play at current step
    std::vector<int> getSamplesForStep(int step) const;
    
    // Query track state
    bool isTrackEnabled(const std::string& trackId) const;
    std::vector<std::string> getTrackIds() const;
    std::string getTrackName(const std::string& trackId) const;
    const Track* getTrack(const std::string& trackId) const;
    
    // Pattern info
    int getStepCount() const { return stepCount_; }
    std::string getCurrentSeed() const { return currentSeed_; }
    
private:
    std::map<std::string, Track> tracks_;
    int stepCount_;
    std::string currentSeed_;
    
    // Generate pattern for specific track
    void generateTrackPattern(Track& track, const std::string& trackId, const std::string& seed);
};

} // namespace core

