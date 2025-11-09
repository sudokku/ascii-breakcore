#pragma once

#include <string>
#include <vector>
#include <chrono>

namespace core {

/**
 * PatternSequencer - converts ASCII string into rhythmic pattern
 * Each character in the string becomes a step in the sequence
 */
class PatternSequencer {
public:
    PatternSequencer();
    
    // Set the pattern from an ASCII string (max 32 chars)
    void setPattern(const std::string& pattern);
    std::string getPattern() const { return pattern_; }
    
    // Get which samples should trigger at current step
    // Returns vector of sample indices (0-4 for your 5 samples)
    std::vector<int> getSamplesForStep(int step) const;
    
    // Get total number of steps in pattern
    int getStepCount() const { return pattern_.length(); }
    
    // Check if pattern is active
    bool hasPattern() const { return !pattern_.empty(); }
    
    // Set/get number of available samples
    void setSampleCount(int count) { sampleCount_ = count; }
    int getSampleCount() const { return sampleCount_; }
    
    // Map ASCII character to sample index(es)
    // Uses character value to deterministically pick sounds
    std::vector<int> mapCharToSamples(char c) const;

private:
    std::string pattern_;
    int sampleCount_;  // Number of available samples
    
    static constexpr int MAX_PATTERN_LENGTH = 32;
};

} // namespace core

