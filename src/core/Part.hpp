#pragma once

#include <string>
#include <map>
#include "TrackManager.hpp"

namespace core {

/**
 * Part - A complete arrangement section with all its settings
 * Can be intro, verse, buildup, drop, outro, etc.
 */
struct Part {
    // Identification
    int id;
    std::string name;  // "Intro", "Drop", "Verse", etc.
    
    // Pattern settings
    PatternMode patternMode;
    std::string seed;
    
    // Track states (which tracks are enabled)
    std::map<std::string, bool> trackStates;  // trackId -> enabled
    
    // Melody/loop settings
    int melodyId;  // Index in melody list (-1 = no melody)
    double bpm;
    
    // Duration (optional, for auto-advance)
    int bars;  // How many bars this part lasts (0 = manual switch)
    
    Part() 
        : id(0)
        , name("Untitled")
        , patternMode(PatternMode::RANDOM)
        , seed("")
        , melodyId(-1)
        , bpm(174.0)
        , bars(0)
    {
        // Default: all tracks enabled
        trackStates["kicks"] = true;
        trackStates["hats"] = true;
        trackStates["drums"] = true;
        trackStates["percs"] = true;
    }
};

} // namespace core

