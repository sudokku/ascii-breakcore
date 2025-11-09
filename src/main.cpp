#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <signal.h>
#include <fstream>
#include <map>
#include <nlohmann/json.hpp>

#include "audio/AudioEngine.hpp"
#include "core/AsciiMapper.hpp"
#include "core/Sequencer.hpp"
#include "ui/TerminalUI.hpp"

// Global flag for graceful shutdown
volatile sig_atomic_t g_running = 1;

void signalHandler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        g_running = 0;
    }
}

int main(int argc, char* argv[]) {
    // Setup signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    std::cout << "🎧 ASCII Breakcore Terminal - Initializing..." << std::endl;
    
    // Initialize components
    audio::AudioEngine audioEngine;
    core::AsciiMapper mapper;
    core::Sequencer sequencer;
    ui::TerminalUI terminal;
    
    // Initialize audio engine
    if (!audioEngine.initialize(44100, 256)) {
        std::cerr << "Failed to initialize audio engine" << std::endl;
        return 1;
    }
    
    // Load ASCII mappings from config
    std::string configPath = argc > 1 ? argv[1] : "config/config.json";
    if (!mapper.loadConfig(configPath)) {
        std::cerr << "Failed to load config: " << configPath << std::endl;
        std::cerr << "Please ensure config.json exists with sample mappings" << std::endl;
        return 1;
    }
    
    // Load all samples referenced in the config
    // We need to parse the config again to get sample paths
    std::ifstream configFile(configPath);
    nlohmann::json config;
    configFile >> config;
    
    std::map<int, int> sampleIdToAudioId;  // mapper ID -> audio engine ID
    int mapperId = 0;
    
    int loadedCount = 0;
    for (const auto& mapping : config["mappings"]) {
        std::string samplePath = mapping["sample"];
        int audioId = audioEngine.loadSample(samplePath);
        
        if (audioId >= 0) {
            sampleIdToAudioId[mapperId] = audioId;
            loadedCount++;
        } else {
            std::cerr << "Warning: Failed to load sample: " << samplePath 
                      << " (key will be unmapped)" << std::endl;
        }
        mapperId++;
    }
    
    std::cout << "Loaded " << loadedCount << " out of " << mapperId << " samples" << std::endl;
    
    if (loadedCount == 0) {
        std::cerr << "\nError: No samples were loaded successfully!" << std::endl;
        std::cerr << "Please add WAV files to assets/samples/ directory" << std::endl;
        std::cerr << "and update config/config.json with the correct paths." << std::endl;
        return 1;
    }
    
    // Load background melody if specified
    int backgroundLoopId = -1;
    if (config.contains("background_loop") && !config["background_loop"].get<std::string>().empty()) {
        std::string loopPath = config["background_loop"];
        backgroundLoopId = audioEngine.loadSample(loopPath);
        if (backgroundLoopId >= 0) {
            audioEngine.setBackgroundLoop(backgroundLoopId, true);
            std::cout << "Background loop loaded: " << loopPath << std::endl;
        } else {
            std::cout << "Note: Background loop not found, continuing without it" << std::endl;
        }
    } else {
        std::cout << "No background loop configured" << std::endl;
    }
    
    // Start audio engine
    if (!audioEngine.start()) {
        std::cerr << "Failed to start audio engine" << std::endl;
        return 1;
    }
    
    // Initialize terminal UI
    if (!terminal.initialize()) {
        std::cerr << "Failed to initialize terminal UI" << std::endl;
        audioEngine.stop();
        return 1;
    }
    
    // Start sequencer
    sequencer.setBPM(config.value("default_bpm", 140.0));
    sequencer.start();
    
    // Main application loop
    std::string inputFeed;
    std::string statusMessage = "Ready! Start typing to make sounds...";
    auto lastUpdateTime = std::chrono::steady_clock::now();
    
    while (g_running) {
        // Handle input
        int key = terminal.getKey();
        
        if (key != -1) {
            if (key == 'q' || key == 'Q') {
                // Quit
                g_running = 0;
                break;
            } else if (key == '+' || key == '=') {
                // Increase BPM
                sequencer.setBPM(sequencer.getBPM() + 5.0);
                statusMessage = "BPM increased";
            } else if (key == '-' || key == '_') {
                // Decrease BPM
                sequencer.setBPM(sequencer.getBPM() - 5.0);
                statusMessage = "BPM decreased";
            } else if (key == 'r' || key == 'R') {
                // Reset sequencer
                sequencer.reset();
                sequencer.start();
                inputFeed.clear();
                statusMessage = "Reset!";
            } else if (key >= 32 && key <= 126) {
                // Printable ASCII character
                char c = static_cast<char>(key);
                int sampleId = mapper.getSampleId(c);
                
                if (sampleId >= 0 && sampleIdToAudioId.count(sampleId)) {
                    int audioId = sampleIdToAudioId[sampleId];
                    audioEngine.playSample(audioId);
                    inputFeed += c;
                    
                    // Keep input feed to reasonable length
                    if (inputFeed.length() > 100) {
                        inputFeed = inputFeed.substr(inputFeed.length() - 100);
                    }
                    
                    std::string desc = mapper.getDescription(c);
                    statusMessage = "Triggered: '" + std::string(1, c) + "'";
                    if (!desc.empty()) {
                        statusMessage += " (" + desc + ")";
                    }
                } else {
                    statusMessage = "Unmapped key: '" + std::string(1, c) + "'";
                }
            }
        }
        
        // Update display (throttle to ~30 FPS)
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - lastUpdateTime
        );
        
        if (elapsed.count() >= 33) {  // ~30 FPS
            terminal.clear();
            
            // Draw UI
            terminal.drawHeader("🎧 ASCII BREAKCORE TERMINAL 🎧");
            terminal.drawBPM(sequencer.getBPM());
            terminal.drawCurrentBeat(sequencer.getCurrentBeat());
            terminal.drawInputFeed(inputFeed);
            
            // Draw audio level bars
            float leftLevel = audioEngine.getPeakLevel(0);
            float rightLevel = audioEngine.getPeakLevel(1);
            terminal.drawAudioBar("L", leftLevel, 7);
            terminal.drawAudioBar("R", rightLevel, 8);
            
            // Draw master volume bar
            terminal.drawAudioBar("Master", audioEngine.getMasterVolume(), 10);
            
            // Draw help and status
            terminal.drawHelp();
            terminal.drawStatus(statusMessage);
            
            terminal.refresh();
            lastUpdateTime = now;
        }
        
        // Small sleep to prevent CPU spinning
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    
    // Cleanup
    std::cout << "\nShutting down..." << std::endl;
    terminal.cleanup();
    audioEngine.stop();
    sequencer.stop();
    
    std::cout << "Goodbye! 👋" << std::endl;
    return 0;
}

