#pragma once

#include <string>
#include <vector>
#include <random>
#include <map>

namespace core {

// Pattern template for different breakcore styles
struct PatternTemplate {
    std::string name;
    std::vector<int> kickPositions;      // Beat positions for kicks
    std::vector<int> snarePositions;     // Beat positions for snares
    std::vector<float> hihatDensity;     // Probability per 16th note (0.0-1.0)
    std::vector<int> accentPositions;    // Steps to emphasize
    float percDensity;                    // Overall percussion density
    float fillProbability;                // Chance of adding fills
    bool useBreaks;                       // Use amen-style breaks
};

// Maps sample categories to their indices
struct SampleCategoryMap {
    std::vector<int> kicks;
    std::vector<int> snares;
    std::vector<int> hihats;
    std::vector<int> openhats;
    std::vector<int> claps;
    std::vector<int> percs;
    std::vector<int> toms;
    std::vector<int> crashes;
    std::vector<int> rides;
    std::vector<int> shakers;
    std::vector<int> cowbells;
};

class PatternGenerator {
public:
    // Generate a pattern from a seed string
    // Returns a vector of vectors: pattern[step][sampleIndices]
    static std::vector<std::vector<int>> generate(
        const std::string& seed,
        const SampleCategoryMap& categoryMap,
        int stepCount = 32
    );

    // Build category map from config
    static SampleCategoryMap buildCategoryMap(
        const std::vector<std::string>& categories
    );

private:
    // Hash a string to a deterministic seed value
    static uint32_t hashString(const std::string& str);
    
    // Get all available pattern templates
    static std::vector<PatternTemplate> getTemplates();
    
    // Select a template based on seeded RNG
    static int selectTemplate(std::mt19937& rng, int templateCount);
    
    // Generate kick pattern
    static void generateKicks(
        std::vector<std::vector<int>>& pattern,
        const PatternTemplate& tmpl,
        const SampleCategoryMap& categoryMap,
        std::mt19937& rng
    );
    
    // Generate snare pattern
    static void generateSnares(
        std::vector<std::vector<int>>& pattern,
        const PatternTemplate& tmpl,
        const SampleCategoryMap& categoryMap,
        std::mt19937& rng
    );
    
    // Generate hihat pattern
    static void generateHihats(
        std::vector<std::vector<int>>& pattern,
        const PatternTemplate& tmpl,
        const SampleCategoryMap& categoryMap,
        std::mt19937& rng
    );
    
    // Add percussion fills
    static void addPercussion(
        std::vector<std::vector<int>>& pattern,
        const PatternTemplate& tmpl,
        const SampleCategoryMap& categoryMap,
        std::mt19937& rng
    );
    
    // Add breakcore-style drum breaks
    static void addBreaks(
        std::vector<std::vector<int>>& pattern,
        const SampleCategoryMap& categoryMap,
        std::mt19937& rng
    );
    
    // Pick a random sample from a category
    static int pickSample(const std::vector<int>& category, std::mt19937& rng);
};

} // namespace core

