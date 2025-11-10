#include "core/PatternSequencer.hpp"
#include <algorithm>
#include <iostream>

namespace core {

PatternSequencer::PatternSequencer() {
}

void PatternSequencer::setPattern(const std::string& seed) {
    // Store the seed (truncate if needed)
    if (seed.length() > MAX_PATTERN_LENGTH) {
        patternSeed_ = seed.substr(0, MAX_PATTERN_LENGTH);
        std::cout << "Pattern seed truncated to " << MAX_PATTERN_LENGTH << " characters" << std::endl;
    } else {
        patternSeed_ = seed;
    }
    
    // Generate pattern using the seed
    generatedPattern_ = PatternGenerator::generate(
        patternSeed_,
        categoryMap_,
        MAX_PATTERN_LENGTH
    );
    
    // Create display string (padded to show all 32 steps)
    std::string displaySeed = patternSeed_;
    while (displaySeed.length() < MAX_PATTERN_LENGTH) {
        displaySeed += ' ';
    }
    patternSeed_ = displaySeed;
    
    std::cout << "Pattern generated from seed: \"" << seed << "\"" << std::endl;
}

std::vector<int> PatternSequencer::getSamplesForStep(int step) const {
    if (step < 0 || step >= static_cast<int>(generatedPattern_.size())) {
        return {};
    }
    
    return generatedPattern_[step];
}

} // namespace core
