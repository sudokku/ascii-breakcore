#include "PatternGenerator.hpp"
#include <functional>
#include <iostream>

namespace core {

// Hash function for deterministic seeding
uint32_t PatternGenerator::hashString(const std::string& str) {
    uint32_t hash = 5381;
    for (char c : str) {
        hash = ((hash << 5) + hash) + static_cast<uint32_t>(c);
    }
    return hash;
}

// Define pattern templates (breakcore styles)
std::vector<PatternTemplate> PatternGenerator::getTemplates() {
    std::vector<PatternTemplate> templates;
    
    // Template 0: Classic Four-on-Floor (Techno-ish)
    templates.push_back({
        "Four-on-Floor",
        {0, 8, 16, 24},                          // Kicks on quarter notes
        {4, 12, 20, 28},                         // Snares on 2 and 4
        {0.8f, 0.6f, 0.8f, 0.6f, 0.8f, 0.6f, 0.8f, 0.6f}, // Hihat groove
        {0, 8, 16, 24},                          // Accents on beats
        0.3f,                                     // Low perc density
        0.1f,                                     // Low fill probability
        false                                     // No breaks
    });
    
    // Template 1: Breakbeat (Amen-inspired)
    templates.push_back({
        "Breakbeat",
        {0, 6, 16, 22},                          // Syncopated kicks
        {4, 10, 14, 20, 26, 30},                 // Complex snare pattern
        {0.9f, 0.7f, 0.9f, 0.5f, 0.9f, 0.7f, 0.9f, 0.6f},
        {0, 4, 10, 16, 20, 26},                  // Accent on complexity
        0.5f,                                     // Medium perc
        0.3f,                                     // Medium fills
        true                                      // Use breaks!
    });
    
    // Template 2: Halftime (Slow groove)
    templates.push_back({
        "Halftime",
        {0, 16},                                 // Kicks on 1 and 3
        {8, 24},                                 // Snares on 2 and 4 (slower)
        {0.6f, 0.4f, 0.6f, 0.3f, 0.6f, 0.4f, 0.6f, 0.3f},
        {0, 8, 16, 24},
        0.4f,
        0.2f,
        false
    });
    
    // Template 3: Glitch (Erratic breakcore)
    templates.push_back({
        "Glitch",
        {0, 3, 7, 12, 16, 19, 23, 28},           // Chaotic kicks
        {2, 5, 9, 13, 18, 21, 25, 29},           // Erratic snares
        {1.0f, 0.8f, 1.0f, 0.9f, 1.0f, 0.8f, 1.0f, 0.9f}, // Dense hihats
        {3, 7, 12, 19, 23, 28},                  // Random accents
        0.8f,                                     // High perc density
        0.5f,                                     // High fill probability
        true                                      // Definitely breaks!
    });
    
    // Template 4: Minimal (Sparse, spaced out)
    templates.push_back({
        "Minimal",
        {0, 16},                                 // Just two kicks
        {8},                                     // Single snare
        {0.5f, 0.3f, 0.5f, 0.2f, 0.5f, 0.3f, 0.5f, 0.2f},
        {0, 16},
        0.2f,                                     // Very sparse
        0.05f,                                    // Rare fills
        false
    });
    
    // Template 5: Drum Roll (Build-up style)
    templates.push_back({
        "Drum Roll",
        {0, 8, 16, 24},                          // Steady kicks
        {4, 12, 18, 19, 20, 21, 22, 23},         // Snare roll at end
        {0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f}, // Constant hihats
        {18, 19, 20, 21, 22, 23},                // Accent the roll
        0.6f,
        0.4f,
        false
    });
    
    // Template 6: Jungle (Fast DnB style)
    templates.push_back({
        "Jungle",
        {0, 2, 8, 10, 16, 18, 24, 26},           // Double-time kicks
        {4, 6, 12, 14, 20, 22, 28, 30},          // Double-time snares
        {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f}, // Full hihat
        {0, 8, 16, 24},
        0.7f,                                     // Dense percussion
        0.4f,
        true                                      // Breaks for jungle!
    });
    
    return templates;
}

int PatternGenerator::selectTemplate(std::mt19937& rng, int templateCount) {
    std::uniform_int_distribution<int> dist(0, templateCount - 1);
    return dist(rng);
}

int PatternGenerator::pickSample(const std::vector<int>& category, std::mt19937& rng) {
    if (category.empty()) return -1;
    std::uniform_int_distribution<size_t> dist(0, category.size() - 1);
    return category[dist(rng)];
}

void PatternGenerator::generateKicks(
    std::vector<std::vector<int>>& pattern,
    const PatternTemplate& tmpl,
    const SampleCategoryMap& categoryMap,
    std::mt19937& rng
) {
    if (categoryMap.kicks.empty()) return;
    
    for (int pos : tmpl.kickPositions) {
        if (pos < static_cast<int>(pattern.size())) {
            int sampleId = pickSample(categoryMap.kicks, rng);
            if (sampleId >= 0) {
                pattern[pos].push_back(sampleId);
            }
        }
    }
}

void PatternGenerator::generateSnares(
    std::vector<std::vector<int>>& pattern,
    const PatternTemplate& tmpl,
    const SampleCategoryMap& categoryMap,
    std::mt19937& rng
) {
    if (categoryMap.snares.empty()) return;
    
    for (int pos : tmpl.snarePositions) {
        if (pos < static_cast<int>(pattern.size())) {
            int sampleId = pickSample(categoryMap.snares, rng);
            if (sampleId >= 0) {
                pattern[pos].push_back(sampleId);
            }
        }
    }
    
    // Sometimes layer with claps for extra punch
    std::uniform_real_distribution<float> probDist(0.0f, 1.0f);
    if (!categoryMap.claps.empty() && tmpl.percDensity > 0.4f) {
        for (int pos : tmpl.snarePositions) {
            if (pos < static_cast<int>(pattern.size()) && probDist(rng) < 0.3f) {
                int sampleId = pickSample(categoryMap.claps, rng);
                if (sampleId >= 0) {
                    pattern[pos].push_back(sampleId);
                }
            }
        }
    }
}

void PatternGenerator::generateHihats(
    std::vector<std::vector<int>>& pattern,
    const PatternTemplate& tmpl,
    const SampleCategoryMap& categoryMap,
    std::mt19937& rng
) {
    if (categoryMap.hihats.empty()) return;
    
    std::uniform_real_distribution<float> probDist(0.0f, 1.0f);
    
    // Apply hihat pattern (repeats every 8 steps)
    for (size_t i = 0; i < pattern.size(); i++) {
        float density = tmpl.hihatDensity[i % tmpl.hihatDensity.size()];
        
        if (probDist(rng) < density) {
            int sampleId = pickSample(categoryMap.hihats, rng);
            if (sampleId >= 0) {
                pattern[i].push_back(sampleId);
            }
        }
    }
    
    // Add occasional open hihats
    if (!categoryMap.openhats.empty()) {
        for (size_t i = 0; i < pattern.size(); i += 8) {
            if (probDist(rng) < 0.4f && i < pattern.size()) {
                int sampleId = pickSample(categoryMap.openhats, rng);
                if (sampleId >= 0) {
                    pattern[i].push_back(sampleId);
                }
            }
        }
    }
}

void PatternGenerator::addPercussion(
    std::vector<std::vector<int>>& pattern,
    const PatternTemplate& tmpl,
    const SampleCategoryMap& categoryMap,
    std::mt19937& rng
) {
    std::uniform_real_distribution<float> probDist(0.0f, 1.0f);
    
    // Add various percussion elements
    std::vector<const std::vector<int>*> percCategories = {
        &categoryMap.percs,
        &categoryMap.toms,
        &categoryMap.shakers,
        &categoryMap.cowbells
    };
    
    for (size_t i = 0; i < pattern.size(); i++) {
        // Higher chance on accent positions
        bool isAccent = std::find(tmpl.accentPositions.begin(), 
                                   tmpl.accentPositions.end(), 
                                   static_cast<int>(i)) != tmpl.accentPositions.end();
        
        float threshold = isAccent ? tmpl.percDensity * 1.5f : tmpl.percDensity;
        
        if (probDist(rng) < threshold) {
            // Pick a random percussion category
            for (const auto* cat : percCategories) {
                if (!cat->empty() && probDist(rng) < 0.3f) {
                    int sampleId = pickSample(*cat, rng);
                    if (sampleId >= 0) {
                        pattern[i].push_back(sampleId);
                    }
                }
            }
        }
    }
    
    // Add crashes at key moments
    if (!categoryMap.crashes.empty() && probDist(rng) < tmpl.fillProbability) {
        // Typically at bar boundaries (0, 16)
        std::vector<int> crashPositions = {0, 16};
        for (int pos : crashPositions) {
            if (probDist(rng) < 0.5f && pos < static_cast<int>(pattern.size())) {
                int sampleId = pickSample(categoryMap.crashes, rng);
                if (sampleId >= 0) {
                    pattern[pos].push_back(sampleId);
                }
            }
        }
    }
}

void PatternGenerator::addBreaks(
    std::vector<std::vector<int>>& pattern,
    const SampleCategoryMap& categoryMap,
    std::mt19937& rng
) {
    // Amen-style break pattern (simplified)
    // Add rapid snare/tom fills at positions 24-31 (last 8 steps)
    if (categoryMap.snares.empty() && categoryMap.toms.empty()) return;
    
    std::uniform_real_distribution<float> probDist(0.0f, 1.0f);
    
    // Add a drum break fill in the last 8 steps
    std::vector<int> breakPositions = {24, 25, 26, 27, 28, 29, 30, 31};
    
    for (int pos : breakPositions) {
        if (probDist(rng) < 0.6f) { // 60% chance per step
            // Alternate between snares and toms
            if (probDist(rng) < 0.7f && !categoryMap.snares.empty()) {
                int sampleId = pickSample(categoryMap.snares, rng);
                if (sampleId >= 0) {
                    pattern[pos].push_back(sampleId);
                }
            } else if (!categoryMap.toms.empty()) {
                int sampleId = pickSample(categoryMap.toms, rng);
                if (sampleId >= 0) {
                    pattern[pos].push_back(sampleId);
                }
            }
        }
    }
}

std::vector<std::vector<int>> PatternGenerator::generate(
    const std::string& seed,
    const SampleCategoryMap& categoryMap,
    int stepCount
) {
    // Initialize pattern (empty vector for each step)
    std::vector<std::vector<int>> pattern(stepCount);
    
    // Hash the seed string
    uint32_t hashValue = hashString(seed);
    std::mt19937 rng(hashValue);
    
    // Get available templates
    auto templates = getTemplates();
    
    // Select a template based on seed
    int templateIdx = selectTemplate(rng, templates.size());
    const PatternTemplate& tmpl = templates[templateIdx];
    
    std::cout << "[PatternGen] Using template: " << tmpl.name 
              << " (seed: \"" << seed << "\")" << std::endl;
    
    // Generate pattern elements
    generateKicks(pattern, tmpl, categoryMap, rng);
    generateSnares(pattern, tmpl, categoryMap, rng);
    generateHihats(pattern, tmpl, categoryMap, rng);
    addPercussion(pattern, tmpl, categoryMap, rng);
    
    // Add breakcore-style fills if template supports it
    if (tmpl.useBreaks) {
        std::uniform_real_distribution<float> probDist(0.0f, 1.0f);
        if (probDist(rng) < tmpl.fillProbability) {
            addBreaks(pattern, categoryMap, rng);
        }
    }
    
    return pattern;
}

SampleCategoryMap PatternGenerator::buildCategoryMap(
    const std::vector<std::string>& categories
) {
    SampleCategoryMap map;
    
    for (size_t i = 0; i < categories.size(); i++) {
        const std::string& cat = categories[i];
        
        if (cat == "kick") {
            map.kicks.push_back(static_cast<int>(i));
        } else if (cat == "snare") {
            map.snares.push_back(static_cast<int>(i));
        } else if (cat == "hihat") {
            map.hihats.push_back(static_cast<int>(i));
        } else if (cat == "openhat") {
            map.openhats.push_back(static_cast<int>(i));
        } else if (cat == "clap") {
            map.claps.push_back(static_cast<int>(i));
        } else if (cat == "perc") {
            map.percs.push_back(static_cast<int>(i));
        } else if (cat == "tom") {
            map.toms.push_back(static_cast<int>(i));
        } else if (cat == "crash") {
            map.crashes.push_back(static_cast<int>(i));
        } else if (cat == "ride") {
            map.rides.push_back(static_cast<int>(i));
        } else if (cat == "shaker") {
            map.shakers.push_back(static_cast<int>(i));
        } else if (cat == "cowbell") {
            map.cowbells.push_back(static_cast<int>(i));
        }
    }
    
    return map;
}

} // namespace core

