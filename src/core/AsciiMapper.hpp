#pragma once

#include <string>
#include <map>
#include <nlohmann/json.hpp>

namespace core {

/**
 * AsciiMapper - maps ASCII characters to sample IDs
 */
class AsciiMapper {
public:
    AsciiMapper();
    
    // Load mappings from JSON config file
    bool loadConfig(const std::string& configPath);
    
    // Get sample ID for a character (returns -1 if not mapped)
    int getSampleId(char c) const;
    
    // Get character description (for UI display)
    std::string getDescription(char c) const;
    
    // Set/update a mapping
    void setMapping(char c, int sampleId, const std::string& description = "");
    
    // Get all mapped characters
    std::vector<char> getMappedChars() const;

private:
    struct Mapping {
        int sampleId;
        std::string description;
        std::string samplePath;
    };
    
    std::map<char, Mapping> mappings_;
    std::string configPath_;
};

} // namespace core

