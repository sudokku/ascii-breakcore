#include "core/AsciiMapper.hpp"
#include <fstream>
#include <iostream>

using json = nlohmann::json;

namespace core {

AsciiMapper::AsciiMapper() {
}

bool AsciiMapper::loadConfig(const std::string& configPath) {
    configPath_ = configPath;
    
    std::ifstream file(configPath);
    if (!file.is_open()) {
        std::cerr << "Failed to open config file: " << configPath << std::endl;
        return false;
    }
    
    try {
        json config;
        file >> config;
        
        if (!config.contains("mappings")) {
            std::cerr << "Config file missing 'mappings' key" << std::endl;
            return false;
        }
        
        int sampleId = 0;
        for (const auto& mapping : config["mappings"]) {
            if (!mapping.contains("key") || !mapping.contains("sample")) {
                std::cerr << "Invalid mapping entry (missing 'key' or 'sample')" << std::endl;
                continue;
            }
            
            std::string keyStr = mapping["key"];
            if (keyStr.empty()) continue;
            
            char key = keyStr[0];
            Mapping m;
            m.sampleId = sampleId++;
            m.samplePath = mapping["sample"];
            m.description = mapping.value("description", "");
            
            mappings_[key] = m;
            
            std::cout << "Mapped '" << key << "' -> " << m.samplePath 
                      << " (ID: " << m.sampleId << ")" << std::endl;
        }
        
        std::cout << "Loaded " << mappings_.size() << " ASCII mappings" << std::endl;
        return true;
        
    } catch (json::exception& e) {
        std::cerr << "JSON parse error: " << e.what() << std::endl;
        return false;
    }
}

int AsciiMapper::getSampleId(char c) const {
    auto it = mappings_.find(c);
    if (it != mappings_.end()) {
        return it->second.sampleId;
    }
    return -1;
}

std::string AsciiMapper::getDescription(char c) const {
    auto it = mappings_.find(c);
    if (it != mappings_.end()) {
        return it->second.description;
    }
    return "";
}

void AsciiMapper::setMapping(char c, int sampleId, const std::string& description) {
    Mapping m;
    m.sampleId = sampleId;
    m.description = description;
    mappings_[c] = m;
}

std::vector<char> AsciiMapper::getMappedChars() const {
    std::vector<char> chars;
    for (const auto& pair : mappings_) {
        chars.push_back(pair.first);
    }
    return chars;
}

} // namespace core

