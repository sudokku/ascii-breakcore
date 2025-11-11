#include "TrackManager.hpp"
#include <random>
#include <functional>
#include <iostream>

namespace core {

TrackManager::TrackManager()
    : stepCount_(32), patternMode_(PatternMode::RANDOM)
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
    
    // Track-specific pattern generation - PROPER BREAKCORE PATTERNS
    if (trackId == "drums") {
        // ══════════════════════════════════════════════════════════
        // DRUMS (SNARES) - GENERATE FIRST (other tracks avoid these)
        // ══════════════════════════════════════════════════════════
        
        // Proper breakcore snare patterns (Amen, Jungle, Drill)
        std::vector<std::vector<int>> drumPatterns = {
            // Pattern 0: AMEN BREAK (Classic)
            {4, 5, 10, 14, 20, 21, 26, 30},
            
            // Pattern 1: JUNGLE (Fast DnB)
            {4, 12, 20, 28},
            
            // Pattern 2: DRILL (Buildup with rolls)
            {6, 7, 10, 11, 12, 13, 14, 15, 22, 23, 26, 27, 28, 29, 30, 31},
            
            // Pattern 3: MINIMAL BACKBEAT
            {4, 20}
        };
        
        // Select pattern based on mode
        int patternIdx;
        if (patternMode_ == PatternMode::RANDOM) {
            patternIdx = rng() % drumPatterns.size();
        } else {
            patternIdx = static_cast<int>(patternMode_);
        }
        const auto& positions = drumPatterns[patternIdx];
        
        // Always include backbeat positions (4, 12, 20, 28) for foundation
        std::vector<int> backbeat = {4, 12, 20, 28};
        for (int pos : backbeat) {
            if (pos < stepCount_ && patternIdx != 2) { // Skip for drill pattern
                int sampleIdx = track.sampleIds[0]; // Use first sample
                track.pattern[pos].push_back(sampleIdx);
            }
        }
        
        // Add pattern-specific hits
        for (int pos : positions) {
            if (pos < stepCount_) {
                // Skip if already added by backbeat
                bool alreadyHas = false;
                for (int sample : track.pattern[pos]) {
                    if (sample == track.sampleIds[0]) {
                        alreadyHas = true;
                        break;
                    }
                }
                if (!alreadyHas) {
                    int sampleIdx = track.sampleIds[0];
                    track.pattern[pos].push_back(sampleIdx);
                }
            }
        }
        
        std::cout << "[Track:drums] Snare pattern " << patternIdx 
                  << (patternIdx == 0 ? " (AMEN)" : 
                      patternIdx == 1 ? " (JUNGLE)" : 
                      patternIdx == 2 ? " (DRILL)" : " (MINIMAL)") << std::endl;
    }
    else if (trackId == "kicks") {
        // ══════════════════════════════════════════════════════════
        // KICKS - COMPLEMENT SNARES (avoid steps 4, 12, 20, 28)
        // ══════════════════════════════════════════════════════════
        
        // Proper breakcore kick patterns that AVOID snare positions
        std::vector<std::vector<int>> kickPatterns = {
            // Pattern 0: AMEN KICKS (match Amen break)
            {0, 6, 16, 22},
            
            // Pattern 1: JUNGLE KICKS (syncopated)
            {0, 3, 8, 11, 16, 19, 24, 27},
            
            // Pattern 2: FOUR-ON-FLOOR (avoid snares)
            {0, 8, 16, 24},
            
            // Pattern 3: MINIMAL (halftime)
            {0, 16}
        };
        
        // Select pattern based on mode
        int patternIdx;
        if (patternMode_ == PatternMode::RANDOM) {
            patternIdx = rng() % kickPatterns.size();
        } else {
            patternIdx = static_cast<int>(patternMode_);
        }
        const auto& positions = kickPatterns[patternIdx];
        
        for (int pos : positions) {
            if (pos < stepCount_) {
                int sampleIdx = track.sampleIds[0];
                track.pattern[pos].push_back(sampleIdx);
            }
        }
        
        std::cout << "[Track:kicks] Kick pattern " << patternIdx 
                  << (patternIdx == 0 ? " (AMEN)" : 
                      patternIdx == 1 ? " (JUNGLE)" : 
                      patternIdx == 2 ? " (4-ON-FLOOR)" : " (MINIMAL)") << std::endl;
    }
    else if (trackId == "hats") {
        // ══════════════════════════════════════════════════════════
        // HATS - CONSTANT 16TH GROOVE (foundation)
        // ══════════════════════════════════════════════════════════
        
        int sampleIdx = track.sampleIds[0];
        
        // Select density based on pattern mode
        enum class HatDensity { SPARSE, MEDIUM, DENSE };
        HatDensity density;
        
        if (patternMode_ == PatternMode::RANDOM) {
            float rand = probDist(rng);
            if (rand < 0.33f) density = HatDensity::SPARSE;
            else if (rand < 0.66f) density = HatDensity::MEDIUM;
            else density = HatDensity::DENSE;
        } else {
            // Map pattern modes to hat density
            switch (patternMode_) {
                case PatternMode::AMEN:
                case PatternMode::JUNGLE:
                    density = HatDensity::DENSE;  // Fast grooves need constant hats
                    break;
                case PatternMode::DRILL:
                    density = HatDensity::MEDIUM;  // Buildup has some gaps
                    break;
                case PatternMode::MINIMAL:
                    density = HatDensity::SPARSE;  // Minimal is sparse
                    break;
                default:
                    density = HatDensity::MEDIUM;
                    break;
            }
        }
        
        if (density == HatDensity::SPARSE) {
            // SPARSE: Only even 16ths (0, 2, 4, 6...)
            for (int i = 0; i < stepCount_; i += 2) {
                track.pattern[i].push_back(sampleIdx);
            }
            std::cout << "[Track:hats] Sparse groove (8th notes)" << std::endl;
        }
        else if (density == HatDensity::MEDIUM) {
            // MEDIUM: All even + some odd
            for (int i = 0; i < stepCount_; i++) {
                if (i % 2 == 0 || probDist(rng) < 0.5f) {
                    track.pattern[i].push_back(sampleIdx);
                }
            }
            std::cout << "[Track:hats] Medium groove (16th notes with gaps)" << std::endl;
        }
        else {
            // DENSE: Constant 16ths
            for (int i = 0; i < stepCount_; i++) {
                track.pattern[i].push_back(sampleIdx);
            }
            std::cout << "[Track:hats] Dense groove (constant 16ths)" << std::endl;
        }
    }
    else if (trackId == "percs") {
        // ══════════════════════════════════════════════════════════
        // PERCS - SPARSE ACCENTS (avoid kick/snare clashes)
        // ══════════════════════════════════════════════════════════
        
        // Only on accents, never on kick/snare positions
        std::vector<int> accentPositions = {1, 9, 17, 25}; // Between strong beats
        int sampleIdx = track.sampleIds[0];
        
        for (int pos : accentPositions) {
            if (probDist(rng) < 0.6f) { // 60% chance
                track.pattern[pos].push_back(sampleIdx);
            }
        }
        
        std::cout << "[Track:percs] Sparse accents" << std::endl;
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

void TrackManager::setPatternMode(PatternMode mode) {
    patternMode_ = mode;
    std::cout << "[TrackManager] Pattern mode set to: " << getPatternModeName() << std::endl;
    
    // Regenerate patterns with new mode if we have a seed
    if (!currentSeed_.empty()) {
        std::cout << "[TrackManager] Regenerating patterns..." << std::endl;
        for (auto& pair : tracks_) {
            generateTrackPattern(pair.second, pair.first, currentSeed_);
        }
    }
}

std::string TrackManager::getPatternModeName() const {
    switch (patternMode_) {
        case PatternMode::AMEN:    return "Amen Break";
        case PatternMode::JUNGLE:  return "Jungle/DnB";
        case PatternMode::DRILL:   return "Drill";
        case PatternMode::MINIMAL: return "Minimal";
        case PatternMode::RANDOM:  return "Random";
        default:                   return "Unknown";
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

