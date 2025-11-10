#include "TrackManager.hpp"
#include <random>
#include <functional>
#include <iostream>

namespace core {

TrackManager::TrackManager()
    : stepCount_(32)
{
}

void TrackManager::addTrack(const std::string& trackId, const std::string& name, const std::string& desc) {
    Track track;
    track.name = name;
    track.description = desc;
    track.enabled = true;
    tracks_[trackId] = track;
}

void TrackManager::addSampleToTrack(const std::string& trackId, int sampleId) {
    if (tracks_.find(trackId) != tracks_.end()) {
        tracks_[trackId].sampleIds.push_back(sampleId);
    }
}

// Hash function for deterministic seeding
static uint32_t hashString(const std::string& str) {
    uint32_t hash = 5381;
    for (char c : str) {
        hash = ((hash << 5) + hash) + static_cast<uint32_t>(c);
    }
    return hash;
}

void TrackManager::generateTrackPattern(Track& track, const std::string& trackId, const std::string& seed) {
    // Initialize empty pattern
    track.pattern.clear();
    track.pattern.resize(stepCount_);
    
    if (track.sampleIds.empty()) {
        std::cout << "[Track:" << trackId << "] No samples available" << std::endl;
        return;
    }
    
    // Create a unique seed for this track by combining input seed with track ID
    std::string trackSeed = seed + "_" + trackId;
    uint32_t hashValue = hashString(trackSeed);
    std::mt19937 rng(hashValue);
    std::uniform_int_distribution<size_t> sampleDist(0, track.sampleIds.size() - 1);
    std::uniform_real_distribution<float> probDist(0.0f, 1.0f);
    
    // Track-specific pattern generation
    if (trackId == "hats") {
        // HATS: Dense groove pattern (every 2-4 steps)
        for (int i = 0; i < stepCount_; i++) {
            // Higher probability on even steps (16th note groove)
            float prob = (i % 2 == 0) ? 0.8f : 0.4f;
            
            if (probDist(rng) < prob) {
                int sampleIdx = track.sampleIds[sampleDist(rng)];
                track.pattern[i].push_back(sampleIdx);
            }
        }
    }
    else if (trackId == "kicks") {
        // KICKS: Foundation on strong beats
        // Four-on-floor or syncopated patterns
        std::vector<std::vector<int>> kickPatterns = {
            {0, 8, 16, 24},                  // Four on floor
            {0, 6, 16, 22},                  // Syncopated
            {0, 4, 8, 12, 16, 20, 24, 28},  // Double time
            {0, 16}                          // Minimal (halftime)
        };
        
        int patternIdx = rng() % kickPatterns.size();
        const auto& positions = kickPatterns[patternIdx];
        
        for (int pos : positions) {
            if (pos < stepCount_) {
                int sampleIdx = track.sampleIds[sampleDist(rng)];
                track.pattern[pos].push_back(sampleIdx);
            }
        }
        
        std::cout << "[Track:kicks] Using pattern " << patternIdx << std::endl;
    }
    else if (trackId == "drums") {
        // DRUMS: Snares on backbeat + fills
        std::vector<std::vector<int>> drumPatterns = {
            {4, 12, 20, 28},                 // Simple backbeat
            {4, 10, 14, 20, 26, 30},        // Amen-style
            {4, 8, 12, 20, 24, 28},         // Syncopated
            {8, 24}                          // Minimal
        };
        
        int patternIdx = rng() % drumPatterns.size();
        const auto& positions = drumPatterns[patternIdx];
        
        for (int pos : positions) {
            if (pos < stepCount_) {
                int sampleIdx = track.sampleIds[sampleDist(rng)];
                track.pattern[pos].push_back(sampleIdx);
            }
        }
        
        // Add occasional fills in last 8 steps
        if (probDist(rng) < 0.5f) {
            for (int i = 24; i < stepCount_; i++) {
                if (probDist(rng) < 0.4f) {
                    int sampleIdx = track.sampleIds[sampleDist(rng)];
                    track.pattern[i].push_back(sampleIdx);
                }
            }
        }
        
        std::cout << "[Track:drums] Using pattern " << patternIdx << std::endl;
    }
    else if (trackId == "percs") {
        // PERCS: Sparse accents and fills
        for (int i = 0; i < stepCount_; i++) {
            // Lower density, emphasize certain positions
            float prob = 0.15f;
            
            // Higher on accents (every 4 steps)
            if (i % 4 == 0) prob = 0.35f;
            
            // Even higher on bar boundaries
            if (i % 16 == 0) prob = 0.5f;
            
            if (probDist(rng) < prob) {
                int sampleIdx = track.sampleIds[sampleDist(rng)];
                track.pattern[i].push_back(sampleIdx);
            }
        }
    }
}

void TrackManager::generatePatterns(const std::string& seed, int stepCount) {
    currentSeed_ = seed;
    stepCount_ = stepCount;
    
    std::cout << "\n[TrackManager] Generating patterns from seed: \"" << seed << "\"" << std::endl;
    
    // Generate patterns for each track
    for (auto& pair : tracks_) {
        generateTrackPattern(pair.second, pair.first, seed);
    }
}

void TrackManager::toggleTrack(const std::string& trackId) {
    if (tracks_.find(trackId) != tracks_.end()) {
        tracks_[trackId].enabled = !tracks_[trackId].enabled;
        std::cout << "[Track:" << trackId << "] " 
                  << (tracks_[trackId].enabled ? "ENABLED" : "DISABLED") << std::endl;
    }
}

void TrackManager::enableTrack(const std::string& trackId, bool enabled) {
    if (tracks_.find(trackId) != tracks_.end()) {
        tracks_[trackId].enabled = enabled;
    }
}

void TrackManager::enableAllTracks() {
    for (auto& pair : tracks_) {
        pair.second.enabled = true;
    }
    std::cout << "[TrackManager] All tracks enabled" << std::endl;
}

void TrackManager::resetAllTracks() {
    // Reset is handled by the main sequencer/playback position
    std::cout << "[TrackManager] Reset requested" << std::endl;
}

std::vector<int> TrackManager::getSamplesForStep(int step) const {
    std::vector<int> samples;
    
    if (step < 0 || step >= stepCount_) {
        return samples;
    }
    
    // Collect samples from all enabled tracks
    for (const auto& pair : tracks_) {
        const Track& track = pair.second;
        
        if (track.enabled && step < static_cast<int>(track.pattern.size())) {
            const auto& stepSamples = track.pattern[step];
            samples.insert(samples.end(), stepSamples.begin(), stepSamples.end());
        }
    }
    
    return samples;
}

bool TrackManager::isTrackEnabled(const std::string& trackId) const {
    auto it = tracks_.find(trackId);
    return (it != tracks_.end()) ? it->second.enabled : false;
}

std::vector<std::string> TrackManager::getTrackIds() const {
    std::vector<std::string> ids;
    for (const auto& pair : tracks_) {
        ids.push_back(pair.first);
    }
    return ids;
}

std::string TrackManager::getTrackName(const std::string& trackId) const {
    auto it = tracks_.find(trackId);
    return (it != tracks_.end()) ? it->second.name : "";
}

const Track* TrackManager::getTrack(const std::string& trackId) const {
    auto it = tracks_.find(trackId);
    return (it != tracks_.end()) ? &it->second : nullptr;
}

} // namespace core

