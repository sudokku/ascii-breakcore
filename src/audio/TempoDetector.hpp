#pragma once

#include <string>

class TempoDetector {
public:
    // Detect BPM from an audio file
    // Returns 0.0 if detection fails
    static float detectTempo(const std::string& filepath);
};

