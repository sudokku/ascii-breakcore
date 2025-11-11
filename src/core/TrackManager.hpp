#pragma once

#include <string>
#include <vector>
#include <map>

namespace core {

// Pattern modes (breakcore styles)
enum class PatternMode {
    RANDOM = -1,  // Random selection (original behavior)
    AMEN = 0,     // Classic Amen break
    JUNGLE = 1,   // Drum & Bass / Jungle
    DRILL = 2,    // Buildup with rolls
    MINIMAL = 3   // Sparse / Halftime
};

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
    
    // Pattern mode control
    void setPatternMode(PatternMode mode);
    PatternMode getPatternMode() const { return patternMode_; }
    std::string getPatternModeName() const;
    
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
    PatternMode patternMode_;
    
    // Generate pattern for specific track
    void generateTrackPattern(Track& track, const std::string& trackId, const std::string& seed);
};

} // namespace core

