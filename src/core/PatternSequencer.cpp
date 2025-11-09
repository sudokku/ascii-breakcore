#include "core/PatternSequencer.hpp"
#include <algorithm>
#include <iostream>

namespace core {

PatternSequencer::PatternSequencer()
    : sampleCount_(5)  // Default to 5 samples
{
}

void PatternSequencer::setPattern(const std::string& pattern) {
    // Limit to max length and pad with spaces to always be 32 characters
    if (pattern.length() > MAX_PATTERN_LENGTH) {
        pattern_ = pattern.substr(0, MAX_PATTERN_LENGTH);
        std::cout << "Pattern truncated to " << MAX_PATTERN_LENGTH << " characters" << std::endl;
    } else {
        // Pad with spaces to make it exactly 32 characters
        pattern_ = pattern;
        while (pattern_.length() < MAX_PATTERN_LENGTH) {
            pattern_ += ' ';
        }
    }
    
    std::cout << "Pattern set: \"" << pattern << "\" (padded to " << MAX_PATTERN_LENGTH << " steps)" << std::endl;
}

std::vector<int> PatternSequencer::getSamplesForStep(int step) const {
    if (step < 0 || step >= static_cast<int>(pattern_.length())) {
        return {};
    }
    
    char c = pattern_[step];
    return mapCharToSamples(c);
}

std::vector<int> PatternSequencer::mapCharToSamples(char c) const {
    std::vector<int> samples;
    
    // Space = silence
    if (c == ' ') {
        return samples;
    }
    
    // Use ASCII value to deterministically pick sounds
    int asciiVal = static_cast<unsigned char>(c);
    
    // Map different character ranges to different sounds
    // This creates a deterministic but varied pattern
    
    // Lowercase letters: single drum hits
    if (c >= 'a' && c <= 'z') {
        // Map to different drums based on position in alphabet
        int index = (c - 'a') % sampleCount_;
        samples.push_back(index);
    }
    // Uppercase letters: slightly different mapping + possible layer
    else if (c >= 'A' && c <= 'Z') {
        int index = ((c - 'A') + 1) % sampleCount_;
        samples.push_back(index);
        // Sometimes add a second sound for emphasis
        if ((c - 'A') % 3 == 0 && sampleCount_ > 1) {
            samples.push_back((index + 2) % sampleCount_);
        }
    }
    // Digits: map to specific patterns
    else if (c >= '0' && c <= '9') {
        int index = (c - '0') % sampleCount_;
        samples.push_back(index);
    }
    // Punctuation and symbols: use ASCII value
    else {
        int index = (asciiVal / 7) % sampleCount_;
        samples.push_back(index);
        // Add layer for special characters
        if (asciiVal % 2 == 0 && sampleCount_ > 2) {
            samples.push_back((index + 3) % sampleCount_);
        }
    }
    
    return samples;
}

} // namespace core

