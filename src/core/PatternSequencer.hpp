#pragma once

#include <string>
#include <vector>
#include <chrono>
#include "PatternGenerator.hpp"

namespace core {

    /**
     * PatternSequencer - converts ASCII string into rhythmic pattern using generative templates
     * The string acts as a seed for deterministic pattern generation
     */
    class PatternSequencer
    {
    public:
        PatternSequencer();

        // Set the pattern from an ASCII string seed (max 32 chars)
        // This generates a new pattern using the string as a seed
        void setPattern(const std::string &seed);
        std::string getPattern() const { return patternSeed_; }

        // Get which samples should trigger at current step
        // Returns vector of sample indices
        std::vector<int> getSamplesForStep(int step) const;

        // Get total number of steps in pattern
        int getStepCount() const { return static_cast<int>(generatedPattern_.size()); }

        // Check if pattern is active
        bool hasPattern() const { return !generatedPattern_.empty(); }

        // Set sample category map (from config)
        void setCategoryMap(const SampleCategoryMap &categoryMap)
        {
            categoryMap_ = categoryMap;
        }

    private:
        std::string patternSeed_;                        // Original seed string
        std::vector<std::vector<int>> generatedPattern_; // Generated pattern [step][samples]
        SampleCategoryMap categoryMap_;                  // Sample categories

        static constexpr int MAX_PATTERN_LENGTH = 32;
    };

} // namespace core

