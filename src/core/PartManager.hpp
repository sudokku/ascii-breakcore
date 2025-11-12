#pragma once

#include <vector>
#include <memory>
#include "Part.hpp"

namespace core {

/**
 * PartManager - Manages multiple parts for live performance
 * Handles creation, editing, switching, and playback of parts
 */
class PartManager {
public:
    PartManager();
    
    // Part management
    int createPart(const std::string& name = "Untitled");
    int createPartAfterCurrent(const std::string& name = "Untitled");  // Insert after current
    bool deletePart(int partId);
    Part* getPart(int partId);
    const Part* getPart(int partId) const;
    std::vector<Part>& getAllParts() { return parts_; }
    const std::vector<Part>& getAllParts() const { return parts_; }
    
    // Current part
    void setCurrentPart(int partId);
    int getCurrentPartId() const { return currentPartId_; }
    Part* getCurrentPart();
    const Part* getCurrentPart() const;
    
    // Part editing (modifies current part)
    void setPartName(const std::string& name);
    void setPartPatternMode(PatternMode mode);
    void setPartSeed(const std::string& seed);
    void setPartTrackState(const std::string& trackId, bool enabled);
    void setPartMelody(int melodyId);
    void setPartBPM(double bpm);
    void setPartBars(int bars);
    
    // Part duplication
    int duplicatePart(int partId);
    int duplicateCurrentPart();
    
    // Navigation
    bool hasNextPart() const;
    bool hasPreviousPart() const;
    void nextPart();
    void previousPart();
    
    // Query
    int getPartCount() const { return static_cast<int>(parts_.size()); }
    bool hasParts() const { return !parts_.empty(); }
    int findPartIndex(int partId) const;
    
private:
    std::vector<Part> parts_;
    int currentPartId_;
    int nextId_;
};

} // namespace core

