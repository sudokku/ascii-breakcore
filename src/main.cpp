#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <signal.h>
#include <fstream>
#include <map>
#include <vector>
#include <algorithm>
#include <nlohmann/json.hpp>

#include "audio/AudioEngine.hpp"
#include "core/AsciiMapper.hpp"
#include "core/Sequencer.hpp"
#include "core/PatternSequencer.hpp"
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
    
    std::cout << "🎧 ASCII Breakcore Terminal - Pattern Mode" << std::endl;
    std::cout << "Type a string (max 32 chars) to create a beat!" << std::endl;
    
    // Initialize components
    audio::AudioEngine audioEngine;
    core::PatternSequencer patternSeq;
    core::Sequencer sequencer;
    ui::TerminalUI terminal;
    
    // Initialize audio engine
    if (!audioEngine.initialize(44100, 256)) {
        std::cerr << "Failed to initialize audio engine" << std::endl;
        return 1;
    }
    
    // Load config
    std::string configPath = argc > 1 ? argv[1] : "config/config.json";
    std::ifstream configFile(configPath);
    if (!configFile.is_open()) {
        std::cerr << "Failed to open config: " << configPath << std::endl;
        return 1;
    }
    
    nlohmann::json config;
    configFile >> config;
    
    // Load all samples
    std::vector<int> sampleIds;  // Audio engine IDs for our samples
    int loadedCount = 0;
    
    for (const auto& mapping : config["mappings"]) {
        std::string samplePath = mapping["sample"];
        int audioId = audioEngine.loadSample(samplePath);
        
        if (audioId >= 0) {
            sampleIds.push_back(audioId);
            loadedCount++;
        } else {
            std::cerr << "Warning: Failed to load sample: " << samplePath << std::endl;
        }
    }
    
    std::cout << "Loaded " << loadedCount << " samples" << std::endl;
    
    if (loadedCount == 0) {
        std::cerr << "\nError: No samples were loaded successfully!" << std::endl;
        return 1;
    }
    
    patternSeq.setSampleCount(loadedCount);
    
    // Load all background loops
    std::vector<int> loopIds;
    std::vector<std::string> loopNames;
    int currentLoopIndex = 0;
    
    if (config.contains("background_loops") && config["background_loops"].is_array()) {
        for (const auto& loopConfig : config["background_loops"]) {
            std::string loopPath = loopConfig["file"];
            std::string loopName = loopConfig.value("name", "Loop " + std::to_string(loopIds.size() + 1));
            
            int loopId = audioEngine.loadSample(loopPath);
            if (loopId >= 0) {
                loopIds.push_back(loopId);
                loopNames.push_back(loopName);
                std::cout << "Loaded loop " << loopIds.size() << ": " << loopName 
                          << " (" << loopPath << ")" << std::endl;
            } else {
                std::cout << "Warning: Failed to load loop: " << loopPath << std::endl;
            }
        }
        
        // Start with first loop if available
        if (!loopIds.empty()) {
            audioEngine.setBackgroundLoop(loopIds[0], true);
            std::cout << "Started with: " << loopNames[0] << std::endl;
        } else {
            std::cout << "No loops loaded successfully" << std::endl;
        }
    } else {
        std::cout << "No background loops configured" << std::endl;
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
    
    // Main application state
    std::string currentPattern;
    std::string inputBuffer;
    std::string statusMessage = "Type a string and press ENTER to create a beat!";
    int currentStep = -1;
    int lastTriggeredStep = -1;
    auto lastUpdateTime = std::chrono::steady_clock::now();
    bool inputMode = true;  // Start in input mode
    
    // Calculate timing for 16th note steps (4 steps per beat)
    const double stepsPerBeat = 4.0;  // 16th notes
    
    while (g_running) {
        // Handle input
        int key = terminal.getKey();
        
        if (key != -1) {
            if (key == 'Q') {
                // Quit (Shift+Q only)
                g_running = 0;
                break;
            } else if (key == 'R') {
                // Reset sequencer (Shift+R only)
                sequencer.reset();
                sequencer.start();
                inputBuffer.clear();
                currentPattern.clear();
                patternSeq.setPattern("");
                statusMessage = "Reset! Type a new pattern.";
                inputMode = true;
                currentStep = -1;
                lastTriggeredStep = -1;
            } else if (key == '+' || key == '=') {
                // Increase BPM
                sequencer.setBPM(sequencer.getBPM() + 5.0);
                statusMessage = "BPM increased";
            } else if (key == '-' || key == '_') {
                // Decrease BPM
                sequencer.setBPM(sequencer.getBPM() - 5.0);
                statusMessage = "BPM decreased";
            } else if (key >= '1' && key <= '9') {
                // Switch loop (number keys 1-9)
                int loopNum = key - '1';  // 0-based index
                if (loopNum < static_cast<int>(loopIds.size())) {
                    currentLoopIndex = loopNum;
                    audioEngine.stopBackgroundLoop();
                    audioEngine.setBackgroundLoop(loopIds[currentLoopIndex], true);
                    statusMessage = "Switched to: " + loopNames[currentLoopIndex];
                } else {
                    statusMessage = "Loop " + std::to_string(loopNum + 1) + " not available";
                }
            } else if (key == '\n' || key == '\r') {
                // Enter key - set pattern
                if (!inputBuffer.empty()) {
                    patternSeq.setPattern(inputBuffer);
                    currentPattern = patternSeq.getPattern();  // Get the PADDED version
                    inputBuffer.clear();
                    inputMode = false;
                    statusMessage = "Pattern set! Playing...";
                    sequencer.reset();
                    sequencer.start();
                }
            } else if (key == 127 || key == KEY_BACKSPACE || key == 8) {
                // Backspace
                if (!inputBuffer.empty()) {
                    inputBuffer.pop_back();
                }
            } else if (key >= 32 && key <= 126) {
                // Printable ASCII character
                if (inputBuffer.length() < 32) {
                    inputBuffer += static_cast<char>(key);
                } else {
                    statusMessage = "Max pattern length reached (32 chars)";
                }
            }
        }
        
        // Calculate current step in pattern
        if (patternSeq.hasPattern()) {
            double currentBeat = sequencer.getCurrentBeat();
            int stepCount = patternSeq.getStepCount();
            
            // Calculate step based on 16th notes
            currentStep = static_cast<int>(currentBeat * stepsPerBeat) % stepCount;
            
            // Trigger samples when we advance to a new step
            if (currentStep != lastTriggeredStep) {
                auto samples = patternSeq.getSamplesForStep(currentStep);
                for (int sampleIdx : samples) {
                    if (sampleIdx >= 0 && sampleIdx < static_cast<int>(sampleIds.size())) {
                        audioEngine.playSample(sampleIds[sampleIdx]);
                    }
                }
                lastTriggeredStep = currentStep;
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
            terminal.drawHeader("🎧 ASCII BREAKCORE - PATTERN MODE 🎧");
            terminal.drawBPM(sequencer.getBPM());
            terminal.drawCurrentBeat(sequencer.getCurrentBeat());
            
            // Draw current loop info
            if (!loopIds.empty()) {
                attron(COLOR_PAIR(2));
                mvprintw(2, 40, "Loop: ");
                attroff(COLOR_PAIR(2));
                attron(COLOR_PAIR(3) | A_BOLD);
                mvprintw(2, 46, "%s", loopNames[currentLoopIndex].c_str());
                attroff(COLOR_PAIR(3) | A_BOLD);
            }
            
            // Draw pattern display
            int patternRow = 4;
            if (inputMode || !inputBuffer.empty()) {
                attron(COLOR_PAIR(2) | A_BOLD);
                mvprintw(patternRow, 2, "Enter Pattern:");
                attroff(COLOR_PAIR(2));
                
                // Clear the line and draw input buffer
                move(patternRow, 18);
                clrtoeol();
                attron(COLOR_PAIR(1));
                mvprintw(patternRow, 18, "[");
                mvprintw(patternRow, 19, "%s", inputBuffer.c_str());
                mvprintw(patternRow, 19 + inputBuffer.length(), "_]");
                attroff(COLOR_PAIR(1));
            } else if (patternSeq.hasPattern()) {
                attron(COLOR_PAIR(2));
                mvprintw(patternRow, 2, "Current Pattern:");
                attroff(COLOR_PAIR(2));
                
                // Clear the entire line before drawing pattern
                move(patternRow, 20);
                clrtoeol();
                
                // Draw pattern with current step highlighted (show only first 32 chars)
                int xPos = 20;
                int displayLength = std::min(32, static_cast<int>(currentPattern.length()));
                for (int i = 0; i < displayLength; ++i) {
                    char displayChar = currentPattern[i];
                    // Show dot for spaces to make them visible
                    if (displayChar == ' ') {
                        displayChar = '.';
                    }
                    
                    if (i == currentStep) {
                        attron(COLOR_PAIR(3) | A_BOLD);
                        mvaddch(patternRow, xPos + i, displayChar);
                        attroff(COLOR_PAIR(3) | A_BOLD);
                    } else {
                        attron(COLOR_PAIR(1));
                        mvaddch(patternRow, xPos + i, displayChar);
                        attroff(COLOR_PAIR(1));
                    }
                }
                
                // Clear and show step number
                move(patternRow + 1, 2);
                clrtoeol();
                mvprintw(patternRow + 1, 2, "Step: %d/%d", currentStep + 1, patternSeq.getStepCount());
            }
            
            // Draw audio level bars
            float leftLevel = audioEngine.getPeakLevel(0);
            float rightLevel = audioEngine.getPeakLevel(1);
            terminal.drawAudioBar("L", leftLevel, 8);
            terminal.drawAudioBar("R", rightLevel, 9);
            
            // Draw master volume bar
            terminal.drawAudioBar("Master", audioEngine.getMasterVolume(), 11);
            
            // Draw help
            int helpRow = terminal.getHeight() - 6;
            attron(COLOR_PAIR(2));
            mvprintw(helpRow, 2, "How it works:");
            attroff(COLOR_PAIR(2));
            mvprintw(helpRow + 1, 2, "1. Type a string (like 'Hello Breakcore')");
            mvprintw(helpRow + 2, 2, "2. Press ENTER to play it as a beat");
            mvprintw(helpRow + 3, 2, "'+/-' = BPM  |  1-3 = Switch Loop  |  Shift+R = Reset  |  Shift+Q = Quit");
            
            // Draw status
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
