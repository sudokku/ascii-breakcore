#include "PartManager.hpp"
#include <algorithm>
#include <iostream>

namespace core {

PartManager::PartManager()
    : currentPartId_(-1)
    , nextId_(0)
{
}

int PartManager::createPart(const std::string& name) {
    Part newPart;
    newPart.id = nextId_++;
    newPart.name = name;
    
    parts_.push_back(newPart);
    
    // If this is the first part, make it current
    if (parts_.size() == 1) {
        currentPartId_ = newPart.id;
    }
    
    std::cout << "[PartManager] Created part " << newPart.id << ": \"" << name << "\"" << std::endl;
    return newPart.id;
}

int PartManager::createPartAfterCurrent(const std::string &name)
{
    Part newPart;
    newPart.id = nextId_++;
    newPart.name = name;

    // Copy settings from current part if one exists
    Part *current = getCurrentPart();
    if (current)
    {
        newPart.patternMode = current->patternMode;
        newPart.seed = current->seed;
        newPart.trackStates = current->trackStates;
        newPart.melodyId = current->melodyId;
        newPart.bpm = current->bpm;
        newPart.bars = current->bars;

        // Insert after current part
        int currentIndex = findPartIndex(currentPartId_);
        if (currentIndex != -1)
        {
            parts_.insert(parts_.begin() + currentIndex + 1, newPart);
        }
        else
        {
            parts_.push_back(newPart);
        }
    }
    else
    {
        // No current part, just add at end
        parts_.push_back(newPart);
        currentPartId_ = newPart.id;
    }

    std::cout << "[PartManager] Created part " << newPart.id << " after current: \"" << name << "\"" << std::endl;
    return newPart.id;
}

bool PartManager::deletePart(int partId) {
    int index = findPartIndex(partId);
    if (index == -1) {
        return false;
    }
    
    parts_.erase(parts_.begin() + index);
    
    // If we deleted the current part, select another one
    if (currentPartId_ == partId) {
        if (!parts_.empty()) {
            currentPartId_ = parts_[0].id;
        } else {
            currentPartId_ = -1;
        }
    }
    
    std::cout << "[PartManager] Deleted part " << partId << std::endl;
    return true;
}

Part* PartManager::getPart(int partId) {
    int index = findPartIndex(partId);
    if (index == -1) {
        return nullptr;
    }
    return &parts_[index];
}

const Part* PartManager::getPart(int partId) const {
    int index = findPartIndex(partId);
    if (index == -1) {
        return nullptr;
    }
    return &parts_[index];
}

void PartManager::setCurrentPart(int partId) {
    if (findPartIndex(partId) != -1) {
        currentPartId_ = partId;
        std::cout << "[PartManager] Switched to part " << partId << std::endl;
    }
}

Part* PartManager::getCurrentPart() {
    if (currentPartId_ == -1) {
        return nullptr;
    }
    return getPart(currentPartId_);
}

const Part* PartManager::getCurrentPart() const {
    if (currentPartId_ == -1) {
        return nullptr;
    }
    return getPart(currentPartId_);
}

void PartManager::setPartName(const std::string& name) {
    Part* part = getCurrentPart();
    if (part) {
        part->name = name;
        std::cout << "[PartManager] Part " << part->id << " renamed to: \"" << name << "\"" << std::endl;
    }
}

void PartManager::setPartPatternMode(PatternMode mode) {
    Part* part = getCurrentPart();
    if (part) {
        part->patternMode = mode;
    }
}

void PartManager::setPartSeed(const std::string& seed) {
    Part* part = getCurrentPart();
    if (part) {
        part->seed = seed;
    }
}

void PartManager::setPartTrackState(const std::string& trackId, bool enabled) {
    Part* part = getCurrentPart();
    if (part) {
        part->trackStates[trackId] = enabled;
    }
}

void PartManager::setPartMelody(int melodyId) {
    Part* part = getCurrentPart();
    if (part) {
        part->melodyId = melodyId;
    }
}

void PartManager::setPartBPM(double bpm) {
    Part* part = getCurrentPart();
    if (part) {
        part->bpm = bpm;
    }
}

void PartManager::setPartBars(int bars) {
    Part* part = getCurrentPart();
    if (part) {
        part->bars = bars;
    }
}

int PartManager::duplicatePart(int partId) {
    const Part* source = getPart(partId);
    if (!source) {
        return -1;
    }
    
    Part newPart = *source;  // Copy all settings
    newPart.id = nextId_++;
    newPart.name = source->name + " (copy)";
    
    parts_.push_back(newPart);
    
    std::cout << "[PartManager] Duplicated part " << partId << " -> " << newPart.id << std::endl;
    return newPart.id;
}

int PartManager::duplicateCurrentPart() {
    if (currentPartId_ == -1) {
        return -1;
    }

    const Part *source = getCurrentPart();
    if (!source)
    {
        return -1;
    }

    Part newPart = *source; // Copy all settings
    newPart.id = nextId_++;
    newPart.name = source->name + " (copy)";

    // Insert after current part
    int currentIndex = findPartIndex(currentPartId_);
    if (currentIndex != -1)
    {
        parts_.insert(parts_.begin() + currentIndex + 1, newPart);
    }
    else
    {
        parts_.push_back(newPart);
    }

    std::cout << "[PartManager] Duplicated current part -> " << newPart.id << std::endl;
    return newPart.id;
}

bool PartManager::hasNextPart() const {
    int index = findPartIndex(currentPartId_);
    return index != -1 && index < static_cast<int>(parts_.size()) - 1;
}

bool PartManager::hasPreviousPart() const {
    int index = findPartIndex(currentPartId_);
    return index > 0;
}

void PartManager::nextPart() {
    int index = findPartIndex(currentPartId_);
    if (index != -1 && index < static_cast<int>(parts_.size()) - 1) {
        currentPartId_ = parts_[index + 1].id;
        std::cout << "[PartManager] Advanced to next part: " << currentPartId_ << std::endl;
    }
}

void PartManager::previousPart() {
    int index = findPartIndex(currentPartId_);
    if (index > 0) {
        currentPartId_ = parts_[index - 1].id;
        std::cout << "[PartManager] Moved to previous part: " << currentPartId_ << std::endl;
    }
}

int PartManager::findPartIndex(int partId) const {
    for (size_t i = 0; i < parts_.size(); ++i) {
        if (parts_[i].id == partId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

} // namespace core

