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
#include "audio/TempoDetector.hpp"
#include "core/Sequencer.hpp"
#include "core/TrackManager.hpp"
#include "core/PartManager.hpp"
#include "ui/TerminalUI.hpp"

// Global flag for graceful shutdown
volatile sig_atomic_t g_running = 1;

void signalHandler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        g_running = 0;
    }
}

// Helper function to convert PatternMode to string
std::string getPatternModeName(core::PatternMode mode) {
    switch (mode) {
        case core::PatternMode::AMEN:    return "Amen Break";
        case core::PatternMode::JUNGLE:  return "Jungle/DnB";
        case core::PatternMode::DRILL:   return "Drill";
        case core::PatternMode::MINIMAL: return "Minimal";
        case core::PatternMode::RANDOM:  return "Random";
        default:                         return "Unknown";
    }
}

int main(int argc, char* argv[]) {
    // Setup signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    std::cout << "🎧 ASCII Breakcore Terminal - Multi-Track Mode" << std::endl;
    std::cout << "Type a string to generate patterns across 4 tracks!" << std::endl;

    // Initialize components
    audio::AudioEngine audioEngine;
    core::TrackManager trackManager;
    core::PartManager partManager;
    core::Sequencer sequencer;
    ui::TerminalUI terminal;

    // Initialize audio engine with large buffer for macOS/Bluetooth stability
    // 1024 frames = ~23ms latency, needed for AirPods and other Bluetooth devices
    if (!audioEngine.initialize(44100, 1024))
    {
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

    // Load tracks from config
    if (config.contains("tracks"))
    {
        const auto &tracks = config["tracks"];

        // Initialize each track
        for (const auto &trackId : {"hats", "kicks", "drums", "percs"})
        {
            if (tracks.contains(trackId))
            {
                const auto &trackConfig = tracks[trackId];
                std::string name = trackConfig.value("name", trackId);
                std::string desc = trackConfig.value("description", "");

                trackManager.addTrack(trackId, name, desc);

                // Load samples for this track
                if (trackConfig.contains("samples"))
                {
                    for (const auto &sampleConfig : trackConfig["samples"])
                    {
                        std::string samplePath = sampleConfig["sample"];
                        int audioId = audioEngine.loadSample(samplePath);

                        if (audioId >= 0)
                        {
                            trackManager.addSampleToTrack(trackId, audioId);
                        }
                        else
                        {
                            std::cerr << "Warning: Failed to load sample: " << samplePath << std::endl;
                        }
                    }
                }

                const auto *track = trackManager.getTrack(trackId);
                if (track)
                {
                    std::cout << "Track '" << name << "': " << track->sampleIds.size() << " samples loaded" << std::endl;
                }
            }
        }
    }

    // Load all background loops (RE-ENABLED with improved loop handling)
    std::vector<int> loopIds;
    std::vector<std::string> loopNames;
    std::vector<float> loopBPMs; // Detected BPMs for each loop
    int currentLoopIndex = 0;

    if (config.contains("background_loops") && config["background_loops"].is_array()) {
        for (const auto& loopConfig : config["background_loops"]) {
            std::string loopPath = loopConfig["file"];
            std::string loopName = loopConfig.value("name", "Loop " + std::to_string(loopIds.size() + 1));

            int loopId = audioEngine.loadSample(loopPath);
            if (loopId >= 0) {
                // Detect BPM
                std::cout << "Detecting tempo for: " << loopName << "..." << std::endl;
                float detectedBPM = TempoDetector::detectTempo(loopPath);

                loopIds.push_back(loopId);
                loopNames.push_back(loopName);
                loopBPMs.push_back(detectedBPM);

                std::cout << "Loaded loop " << loopIds.size() << ": " << loopName;
                if (detectedBPM > 0)
                {
                    std::cout << " [BPM: " << detectedBPM << "]";
                }
                else
                {
                    std::cout << " [BPM: unknown]";
                }
                std::cout << " (" << loopPath << ")" << std::endl;
            } else {
                std::cout << "Warning: Failed to load loop: " << loopPath << std::endl;
            }
        }

        // Start with first loop and sync BPM
        if (!loopIds.empty()) {
            audioEngine.setBackgroundLoop(loopIds[0], true);

            // Sync BPM to melody if detected
            if (loopBPMs[0] > 0)
            {
                sequencer.setBPM(loopBPMs[0]);
                std::cout << "✓ Synced to melody BPM: " << loopBPMs[0] << std::endl;
            }
            else
            {
                sequencer.setBPM(config.value("default_bpm", 140.0));
            }

            std::cout << "Started with: " << loopNames[0] << std::endl;
        } else {
            std::cout << "No loops loaded successfully" << std::endl;
            sequencer.setBPM(config.value("default_bpm", 140.0));
        }
    } else {
        std::cout << "No background loops configured" << std::endl;
        sequencer.setBPM(config.value("default_bpm", 140.0));
    }

    // Set up sample-accurate step callback (drums now triggered in audio thread!)
    audioEngine.setStepCallback([&trackManager](int step) -> std::vector<int> {
        return trackManager.getSamplesForStep(step);
    });
    
    // Sync BPM between sequencer and audio engine
    audioEngine.setBPM(sequencer.getBPM());
    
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
    sequencer.start();
    
    // Initialize with a default part
    partManager.createPart("Part 1");
    core::Part* currentPart = partManager.getCurrentPart();
    if (currentPart) {
        currentPart->patternMode = core::PatternMode::RANDOM;
        currentPart->seed = "";
        currentPart->melodyId = !loopIds.empty() ? 0 : -1;
        currentPart->bpm = sequencer.getBPM();
        // Initialize track states (all enabled by default)
        currentPart->trackStates["hats"] = true;
        currentPart->trackStates["kicks"] = true;
        currentPart->trackStates["drums"] = true;
        currentPart->trackStates["percs"] = true;
    }
    
    // Main application state
    std::string currentPattern;
    std::string inputBuffer;
    std::string statusMessage = "Press Shift+E to edit seed | Shift+N for new part | Arrow keys to switch parts";
    auto lastUpdateTime = std::chrono::steady_clock::now();
    bool editMode = false; // When true, only typing/backspace/enter/esc work
    bool partsMode = false; // When true, show parts list instead of pattern
    std::atomic<bool> partSwitchPending(false);
    int nextPartId = -1;
    
    // Set up part completion callback (for auto-advancing parts)
    audioEngine.setPartCompleteCallback([&partSwitchPending, &nextPartId, &partManager]() {
        core::Part* currentPart = partManager.getCurrentPart();
        if (currentPart) {
            int currentIdx = partManager.findPartIndex(currentPart->id);
            const auto& allParts = partManager.getAllParts();
            
            if (currentIdx >= 0 && !allParts.empty()) {
                // If there's a next part, go to it; otherwise loop back to first part
                if (currentIdx + 1 < static_cast<int>(allParts.size())) {
                    nextPartId = allParts[currentIdx + 1].id;
                } else {
                    // Loop back to first part
                    nextPartId = allParts[0].id;
                }
                partSwitchPending = true;
            }
        }
    });
    
    std::cout << "\n✓ Sample-accurate timing enabled!" << std::endl;
    std::cout << "  Drums are now locked to melody with ZERO drift" << std::endl;
    std::cout << "✓ Parts system initialized (Part 1 created)" << std::endl;
    std::cout << "✓ Auto-advance enabled - parts play sequentially!" << std::endl;

    while (g_running) {
        // Handle input
        int key = terminal.getKey();
        
        if (key != -1) {
            // Handle edit mode keys first
            if (editMode)
            {
                // ESC key - exit edit mode
                if (key == 27)
                { // ESC
                    editMode = false;
                    inputBuffer.clear();
                    statusMessage = "Edit cancelled. Ready for controls.";
                }
                // ENTER - submit pattern
                else if (key == '\n' || key == '\r')
                {
                    if (!inputBuffer.empty())
                    {
                        trackManager.generatePatterns(inputBuffer, 32);
                        currentPattern = inputBuffer;

                        // Pad display string
                        while (currentPattern.length() < 32)
                        {
                            currentPattern += ' ';
                        }

                        // Update current part with new seed
                        core::Part* currentPartPtr = partManager.getCurrentPart();
                        if (currentPartPtr) {
                            currentPartPtr->seed = inputBuffer;
                        }

                        // Reset sequencer and melody for sync
                        sequencer.reset();
                        audioEngine.resetSequencer();  // Reset audio engine timing too
                        if (!loopIds.empty())
                        {
                            audioEngine.stopBackgroundLoop();
                            audioEngine.setBackgroundLoop(loopIds[currentLoopIndex], true);
                        }
                        sequencer.start();

                        inputBuffer.clear();
                        editMode = false;
                        statusMessage = "Patterns generated! Playing...";
                    }
                    else
                    {
                        editMode = false;
                        statusMessage = "Edit cancelled (empty).";
                    }
                }
                // BACKSPACE - delete character
                else if (key == 127 || key == KEY_BACKSPACE || key == 8)
                {
                    if (!inputBuffer.empty())
                    {
                        inputBuffer.pop_back();
                    }
                }
                // Printable ASCII - add to buffer
                else if (key >= 32 && key <= 126)
                {
                    if (inputBuffer.length() < 32)
                    {
                        inputBuffer += static_cast<char>(key);
                    }
                    else
                    {
                        statusMessage = "Max pattern length reached (32 chars)";
                    }
                }
            }
            // Control mode keys
            else
            {
                if (key == 'E')
                {
                    // Shift+E - Enter edit mode
                    editMode = true;
                    inputBuffer.clear();
                    statusMessage = "EDIT MODE - Type seed, ESC to cancel, ENTER to generate";
                }
                else if (key == 'Q')
                {
                    // Quit (Shift+Q only)
                    g_running = 0;
                    break;
                }
                else if (key == 'R')
                {
                    // Reset sequencer and all tracks (Shift+R only)
                    sequencer.reset();
                    audioEngine.resetSequencer();  // Reset audio engine timing too
                    sequencer.start();

                    // Stop and restart melody
                    if (!loopIds.empty())
                    {
                        audioEngine.stopBackgroundLoop();
                        audioEngine.setBackgroundLoop(loopIds[currentLoopIndex], true);
                    }

                    inputBuffer.clear();
                    currentPattern.clear();
                    statusMessage = "Reset! All tracks and melody synced.";
                    editMode = false;
                }
                else if (key == 'h' || key == 'H')
                {
                    // Toggle HATS track
                    trackManager.toggleTrack("hats");
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->trackStates["hats"] = trackManager.isTrackEnabled("hats");
                    }
                    statusMessage = "Toggled Hats track";
                }
                else if (key == 'k' || key == 'K')
                {
                    // Toggle KICKS track
                    trackManager.toggleTrack("kicks");
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->trackStates["kicks"] = trackManager.isTrackEnabled("kicks");
                    }
                    statusMessage = "Toggled Kicks track";
                }
                else if (key == 'd' || key == 'D')
                {
                    // Toggle DRUMS track
                    trackManager.toggleTrack("drums");
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->trackStates["drums"] = trackManager.isTrackEnabled("drums");
                    }
                    statusMessage = "Toggled Drums track";
                }
                else if (key == 'p' || key == 'P')
                {
                    // Toggle PERCS track
                    trackManager.toggleTrack("percs");
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->trackStates["percs"] = trackManager.isTrackEnabled("percs");
                    }
                    statusMessage = "Toggled Percussion track";
                }
                else if (key == 'A')
                {
                    // Shift+A - Select AMEN pattern mode
                    trackManager.setPatternMode(core::PatternMode::AMEN);
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->patternMode = core::PatternMode::AMEN;
                    }
                    statusMessage = "Pattern mode: Amen Break";
                }
                else if (key == 'J')
                {
                    // Shift+J - Select JUNGLE pattern mode
                    trackManager.setPatternMode(core::PatternMode::JUNGLE);
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->patternMode = core::PatternMode::JUNGLE;
                    }
                    statusMessage = "Pattern mode: Jungle/DnB";
                }
                else if (key == 'B')
                {
                    // Shift+B - Select DRILL (Buildup) pattern mode
                    trackManager.setPatternMode(core::PatternMode::DRILL);
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->patternMode = core::PatternMode::DRILL;
                    }
                    statusMessage = "Pattern mode: Drill";
                }
                else if (key == 'M')
                {
                    // Shift+M - Select MINIMAL pattern mode
                    trackManager.setPatternMode(core::PatternMode::MINIMAL);
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->patternMode = core::PatternMode::MINIMAL;
                    }
                    statusMessage = "Pattern mode: Minimal";
                }
                else if (key == 'X')
                {
                    // Shift+X - Random pattern mode (original behavior)
                    trackManager.setPatternMode(core::PatternMode::RANDOM);
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->patternMode = core::PatternMode::RANDOM;
                    }
                    statusMessage = "Pattern mode: Random";
                }
                else if (key == 'N')
                {
                    // Shift+N - Create new part (clone current, insert after)
                    int newId = partManager.createPartAfterCurrent("Part " + std::to_string(partManager.getPartCount() + 1));
                    partManager.setCurrentPart(newId);
                    
                    // Reset sequencer to start new part fresh
                    sequencer.reset();
                    audioEngine.resetSequencer();
                    sequencer.start();
                    
                    statusMessage = "Created new part " + std::to_string(partManager.getPartCount());
                }
                else if (key == 'D' && partManager.getPartCount() > 0)
                {
                    // Shift+D - Duplicate current part
                    int newId = partManager.duplicateCurrentPart();
                    if (newId != -1) {
                        partManager.setCurrentPart(newId);
                        statusMessage = "Part duplicated";
                    }
                }
                else if (key == 'P')
                {
                    // Shift+P - Toggle parts view mode
                    partsMode = !partsMode;
                    statusMessage = partsMode ? "Parts mode ON" : "Parts mode OFF";
                }
                else if (key == KEY_LEFT || key == KEY_UP)
                {
                    // Left Arrow or Up Arrow - Previous part
                    if (partManager.hasPreviousPart()) {
                        partManager.previousPart();
                        // Load the part's settings
                        core::Part* part = partManager.getCurrentPart();
                        if (part) {
                            // Restore pattern mode
                            trackManager.setPatternMode(part->patternMode);
                            
                            // Restore seed
                            if (!part->seed.empty()) {
                                trackManager.generatePatterns(part->seed, 32);
                                currentPattern = part->seed;
                                while (currentPattern.length() < 32) {
                                    currentPattern += ' ';
                                }
                            }
                            
                            // Restore track states
                            trackManager.enableTrack("hats", part->trackStates["hats"]);
                            trackManager.enableTrack("kicks", part->trackStates["kicks"]);
                            trackManager.enableTrack("drums", part->trackStates["drums"]);
                            trackManager.enableTrack("percs", part->trackStates["percs"]);
                            
                            // Restore BPM
                            sequencer.setBPM(part->bpm);
                            audioEngine.setBPM(part->bpm);
                            
                            // Restore melody
                            if (part->melodyId >= 0 && part->melodyId < static_cast<int>(loopIds.size())) {
                                currentLoopIndex = part->melodyId;
                                audioEngine.stopBackgroundLoop();
                                sequencer.reset();
                                audioEngine.resetSequencer();
                                audioEngine.setBackgroundLoop(loopIds[currentLoopIndex], true);
                                sequencer.start();
                            }
                            
                            statusMessage = "Switched to: " + part->name;
                        }
                    } else {
                        statusMessage = "Already at first part";
                    }
                }
                else if (key == KEY_RIGHT || key == KEY_DOWN)
                {
                    // Right Arrow or Down Arrow - Next part
                    if (partManager.hasNextPart()) {
                        partManager.nextPart();
                        // Load the part's settings
                        core::Part* part = partManager.getCurrentPart();
                        if (part) {
                            // Restore pattern mode
                            trackManager.setPatternMode(part->patternMode);
                            
                            // Restore seed
                            if (!part->seed.empty()) {
                                trackManager.generatePatterns(part->seed, 32);
                                currentPattern = part->seed;
                                while (currentPattern.length() < 32) {
                                    currentPattern += ' ';
                                }
                            }
                            
                            // Restore track states
                            trackManager.enableTrack("hats", part->trackStates["hats"]);
                            trackManager.enableTrack("kicks", part->trackStates["kicks"]);
                            trackManager.enableTrack("drums", part->trackStates["drums"]);
                            trackManager.enableTrack("percs", part->trackStates["percs"]);
                            
                            // Restore BPM
                            sequencer.setBPM(part->bpm);
                            audioEngine.setBPM(part->bpm);
                            
                            // Restore melody
                            if (part->melodyId >= 0 && part->melodyId < static_cast<int>(loopIds.size())) {
                                currentLoopIndex = part->melodyId;
                                audioEngine.stopBackgroundLoop();
                                sequencer.reset();
                                audioEngine.resetSequencer();
                                audioEngine.setBackgroundLoop(loopIds[currentLoopIndex], true);
                                sequencer.start();
                            }
                            
                            statusMessage = "Switched to: " + part->name;
                        }
                    } else {
                        statusMessage = "Already at last part";
                    }
                }
                else if (key == '+' || key == '=')
                {
                    // Increase BPM
                    double newBPM = sequencer.getBPM() + 5.0;
                    sequencer.setBPM(newBPM);
                    audioEngine.setBPM(newBPM);  // Sync to audio engine
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->bpm = newBPM;
                    }
                    statusMessage = "BPM increased";
                }
                else if (key == '-' || key == '_')
                {
                    // Decrease BPM
                    double newBPM = sequencer.getBPM() - 5.0;
                    sequencer.setBPM(newBPM);
                    audioEngine.setBPM(newBPM);  // Sync to audio engine
                    // Update current part
                    core::Part* part = partManager.getCurrentPart();
                    if (part) {
                        part->bpm = newBPM;
                    }
                    statusMessage = "BPM decreased";
                }
                else if (key >= '1' && key <= '9')
                {
                    // Switch loop (number keys 1-9)
                    int loopNum = key - '1'; // 0-based index
                    if (loopNum < static_cast<int>(loopIds.size()))
                    {
                        currentLoopIndex = loopNum;

                        // Stop current loop, reset sequencer, start new loop
                        audioEngine.stopBackgroundLoop();
                        sequencer.reset();
                        audioEngine.resetSequencer();
                        audioEngine.setBackgroundLoop(loopIds[currentLoopIndex], true);
                        sequencer.start();

                        // Sync BPM to new melody
                        if (loopBPMs[currentLoopIndex] > 0)
                        {
                            sequencer.setBPM(loopBPMs[currentLoopIndex]);
                            audioEngine.setBPM(loopBPMs[currentLoopIndex]);  // Sync to audio engine
                        }
                        
                        // Update current part with new melody
                        core::Part* part = partManager.getCurrentPart();
                        if (part) {
                            part->melodyId = currentLoopIndex;
                        }

                        statusMessage = "Switched to: " + loopNames[currentLoopIndex] + " (synced)";
                    }
                    else
                    {
                        statusMessage = "Loop " + std::to_string(loopNum + 1) + " not available";
                    }
                }
            }
        }
        
        // Handle auto-advance part switching (triggered from audio callback)
        if (partSwitchPending.load()) {
            partSwitchPending = false;
            
            if (nextPartId != -1) {
                // Store previous melody ID before switching
                int previousMelodyId = currentLoopIndex;
                
                partManager.setCurrentPart(nextPartId);
                core::Part* part = partManager.getCurrentPart();
                
                if (part) {
                    // Restore pattern mode
                    trackManager.setPatternMode(part->patternMode);
                    
                    // Restore seed
                    if (!part->seed.empty()) {
                        trackManager.generatePatterns(part->seed, 32);
                        currentPattern = part->seed;
                        while (currentPattern.length() < 32) {
                            currentPattern += ' ';
                        }
                    }
                    
                    // Restore track states
                    trackManager.enableTrack("hats", part->trackStates["hats"]);
                    trackManager.enableTrack("kicks", part->trackStates["kicks"]);
                    trackManager.enableTrack("drums", part->trackStates["drums"]);
                    trackManager.enableTrack("percs", part->trackStates["percs"]);
                    
                    // Restore BPM (only if different to avoid unnecessary resets)
                    if (std::abs(sequencer.getBPM() - part->bpm) > 0.1) {
                        sequencer.setBPM(part->bpm);
                        audioEngine.setBPM(part->bpm);
                    }
                    
                    // Restore melody ONLY if it changed (avoid "unplugged aux" sound)
                    if (part->melodyId >= 0 && part->melodyId < static_cast<int>(loopIds.size())) {
                        if (part->melodyId != previousMelodyId) {
                            // Different melody - need to switch
                            currentLoopIndex = part->melodyId;
                            audioEngine.stopBackgroundLoop();
                            audioEngine.setBackgroundLoop(loopIds[currentLoopIndex], true);
                        }
                        // If same melody, just let it keep playing
                        currentLoopIndex = part->melodyId;
                    }
                    
                    // Note: We don't reset the sequencer here to keep playback continuous
                    statusMessage = "Auto-advanced to: " + part->name;
                }
                
                nextPartId = -1;
            }
        }
        
        // Get current step from audio engine (for display only - triggering happens in audio callback)
        int currentStep = audioEngine.getCurrentStep();

        // Update display (throttle to ~30 FPS)
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - lastUpdateTime
        );
        
        if (elapsed.count() >= 33) {  // ~30 FPS
            terminal.clear();
            
            // Draw UI
            terminal.drawHeader("🎧 ASCII BREAKCORE - MULTI-TRACK MODE 🎧");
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

                // Display detected BPM if available
                if (loopBPMs[currentLoopIndex] > 0)
                {
                    attron(COLOR_PAIR(2));
                    mvprintw(3, 40, "Melody BPM: ");
                    attroff(COLOR_PAIR(2));
                    attron(COLOR_PAIR(3) | A_BOLD);
                    mvprintw(3, 52, "%.1f", loopBPMs[currentLoopIndex]);
                    attroff(COLOR_PAIR(3) | A_BOLD);
                }
            }

            // Draw edit mode indicator and input
            int patternRow = 4;
            if (editMode)
            {
                // Show EDIT MODE indicator
                attron(COLOR_PAIR(3) | A_BOLD | A_REVERSE);
                mvprintw(patternRow, 0, " EDIT MODE ");
                attroff(COLOR_PAIR(3) | A_BOLD | A_REVERSE);
                mvprintw(patternRow, 11, " ESC to cancel | ENTER to generate");
                patternRow++;

                attron(COLOR_PAIR(2) | A_BOLD);
                mvprintw(patternRow, 0, "Seed: ");
                attroff(COLOR_PAIR(2) | A_BOLD);

                clrtoeol();
                mvprintw(patternRow, 6, "[");
                mvprintw(patternRow, 7, "%s", inputBuffer.c_str());
                mvprintw(patternRow, 7 + inputBuffer.length(), "_]");

                patternRow++;
            }
            else if (!inputBuffer.empty())
            {
                // Shouldn't happen, but handle it
                attron(COLOR_PAIR(2) | A_BOLD);
                mvprintw(patternRow, 0, "Seed: ");
                attroff(COLOR_PAIR(2) | A_BOLD);

                clrtoeol();
                mvprintw(patternRow, 6, "[");
                mvprintw(patternRow, 7, "%s", inputBuffer.c_str());
                mvprintw(patternRow, 7 + inputBuffer.length(), "_]");

                patternRow++;
            }

            if (!trackManager.getCurrentSeed().empty() && !currentPattern.empty())
            {
                attron(COLOR_PAIR(2) | A_BOLD);
                mvprintw(patternRow, 0, "Seed: ");
                attroff(COLOR_PAIR(2) | A_BOLD);
                clrtoeol();
                mvprintw(patternRow, 6, "\"%s\"", trackManager.getCurrentSeed().c_str());
                
                // Display pattern mode on the same line
                attron(COLOR_PAIR(3));
                mvprintw(patternRow, 50, "Mode: %s", trackManager.getPatternModeName().c_str());
                attroff(COLOR_PAIR(3));
                patternRow++;
                
                // Display melody progress
                double melodyLengthBeats = audioEngine.getMelodyLengthBeats();
                double melodyProgressBeats = audioEngine.getMelodyProgressBeats();
                float melodyProgressPercent = audioEngine.getMelodyProgressPercent();
                
                if (melodyLengthBeats > 0.0) {
                    attron(COLOR_PAIR(2) | A_BOLD);
                    mvprintw(patternRow, 0, "Loop: ");
                    attroff(COLOR_PAIR(2) | A_BOLD);
                    
                    // Show length in beats (rounded to 1 decimal)
                    mvprintw(patternRow, 6, "%.1f beats ", melodyLengthBeats);
                    
                    // Progress bar (32 characters to match step display)
                    mvprintw(patternRow, 20, "[");
                    int barWidth = 32;
                    int filledWidth = static_cast<int>((melodyProgressPercent / 100.0f) * barWidth);
                    
                    for (int i = 0; i < barWidth; i++) {
                        if (i < filledWidth) {
                            attron(COLOR_PAIR(3));
                            mvprintw(patternRow, 21 + i, "=");
                            attroff(COLOR_PAIR(3));
                        } else if (i == filledWidth) {
                            attron(COLOR_PAIR(3) | A_BOLD);
                            mvprintw(patternRow, 21 + i, ">");
                            attroff(COLOR_PAIR(3) | A_BOLD);
                        } else {
                            mvprintw(patternRow, 21 + i, "-");
                        }
                    }
                    mvprintw(patternRow, 53, "]");
                    
                    // Show beat position
                    mvprintw(patternRow, 55, "%.1f/%.1f", melodyProgressBeats, melodyLengthBeats);
                    
                    patternRow++;
                }

                patternRow++; // Empty line before pattern
                
                // TIMELINE VISUALIZATION - Show all parts horizontally
                std::vector<std::string> trackIds = {"kicks", "hats", "drums", "percs"};
                std::vector<std::string> trackLabels = {"KICKS:", "HATS: ", "DRUMS:", "PERCS:"};
                
                // Calculate which part and step we're currently in
                const auto& allParts = partManager.getAllParts();
                int currentPartIndex = partManager.findPartIndex(partManager.getCurrentPartId());
                int globalStep = currentPartIndex * 32 + currentStep; // Current position in timeline
                
                // Draw each track row across all parts
                for (size_t t = 0; t < trackIds.size(); t++)
                {
                    // Draw track label with color
                    attron(COLOR_PAIR(2) | A_BOLD);
                    mvprintw(patternRow, 0, "%s", trackLabels[t].c_str());
                    attroff(COLOR_PAIR(2) | A_BOLD);
                    
                    int stepOffset = 7; // Starting column for steps
                    
                    // Draw each part's pattern sequentially
                    for (size_t partIdx = 0; partIdx < allParts.size(); partIdx++)
                    {
                        const auto& part = allParts[partIdx];
                        
                        // Get the track pattern for this part
                        // We need to temporarily apply this part's settings to get its pattern
                        bool isCurrentPart = (static_cast<int>(partIdx) == currentPartIndex);
                        
                        // For non-current parts, we need to generate their patterns
                        core::TrackManager tempTrackManager;
                        if (!isCurrentPart) {
                            tempTrackManager.setPatternMode(part.patternMode);
                            if (!part.seed.empty()) {
                                tempTrackManager.generatePatterns(part.seed, 32);
                            }
                            // Even if seed is empty, tempTrackManager will have empty patterns (all dots)
                        }
                        
                        const core::TrackManager* tmgr = isCurrentPart ? &trackManager : &tempTrackManager;
                        const auto* track = tmgr->getTrack(trackIds[t]);
                        
                        // Draw 32 steps for this part
                        for (int step = 0; step < 32; step++)
                        {
                            int absoluteStep = partIdx * 32 + step;
                            
                            // Count samples for this track at this step
                            int count = 0;
                            if (track && part.trackStates.count(trackIds[t]) > 0 && 
                                part.trackStates.at(trackIds[t]) && 
                                step < static_cast<int>(track->pattern.size()))
                            {
                                count = track->pattern[step].size();
                            }
                            
                            // Choose character to display
                            char displayChar = '.';
                            if (count == 1) {
                                displayChar = '#';
                            } else if (count > 1 && count <= 9) {
                                displayChar = '0' + count;
                            } else if (count > 9) {
                                displayChar = '+';
                            }
                            
                            // Highlight current step in the timeline
                            if (absoluteStep == globalStep) {
                                attron(COLOR_PAIR(3) | A_BOLD | A_REVERSE);
                            }
                            
                            mvprintw(patternRow, stepOffset + absoluteStep, "%c", displayChar);
                            
                            if (absoluteStep == globalStep) {
                                attroff(COLOR_PAIR(3) | A_BOLD | A_REVERSE);
                            }
                        }
                    }
                    
                    patternRow++;
                }
                
                // Draw part boundaries and beat markers
                mvprintw(patternRow, 0, "      ");
                int stepOffset = 7;
                for (size_t partIdx = 0; partIdx < allParts.size(); partIdx++)
                {
                    // Part separator
                    if (partIdx > 0) {
                        attron(COLOR_PAIR(2) | A_BOLD);
                        mvprintw(patternRow, stepOffset + partIdx * 32 - 1, "|");
                        attroff(COLOR_PAIR(2) | A_BOLD);
                    }
                    
                    // Beat markers (every 8 steps to save space)
                    for (int beat = 0; beat < 32; beat += 8) {
                        int absoluteStep = partIdx * 32 + beat;
                        mvprintw(patternRow, stepOffset + absoluteStep, "%d", beat);
                    }
                }
                patternRow++;
                
                // Draw current step indicator
                mvprintw(patternRow, 0, "      ");
                attron(COLOR_PAIR(3) | A_BOLD);
                mvprintw(patternRow, 7 + globalStep, "^");
                attroff(COLOR_PAIR(3) | A_BOLD);
                
                // Draw part labels below timeline
                patternRow++;
                mvprintw(patternRow, 0, "      ");
                for (size_t partIdx = 0; partIdx < allParts.size(); partIdx++)
                {
                    bool isCurrent = (static_cast<int>(partIdx) == currentPartIndex);
                    
                    if (isCurrent) {
                        attron(COLOR_PAIR(3) | A_BOLD);
                    } else {
                        attron(COLOR_PAIR(1) | A_DIM);
                    }
                    
                    // Show part number at the start of each part's section
                    mvprintw(patternRow, 7 + partIdx * 32, "P%zu", partIdx + 1);
                    
                    if (isCurrent) {
                        attroff(COLOR_PAIR(3) | A_BOLD);
                    } else {
                        attroff(COLOR_PAIR(1) | A_DIM);
                    }
                }
                
                patternRow++;
            }

            patternRow++;

            // Draw current part info
            core::Part* currentPartPtr = partManager.getCurrentPart();
            if (currentPartPtr) {
                attron(COLOR_PAIR(2) | A_BOLD);
                mvprintw(patternRow, 0, "PART:");
                attroff(COLOR_PAIR(2) | A_BOLD);
                
                attron(COLOR_PAIR(3));
                mvprintw(patternRow, 6, "%s", currentPartPtr->name.c_str());
                attroff(COLOR_PAIR(3));
                
                mvprintw(patternRow, 30, "(%d/%d)", 
                         partManager.findPartIndex(currentPartPtr->id) + 1,
                         partManager.getPartCount());
                
                patternRow++;
            }
            
            // Draw parts list if in parts mode
            if (partsMode && partManager.getPartCount() > 0) {
                patternRow++;
                attron(COLOR_PAIR(2) | A_BOLD);
                mvprintw(patternRow++, 0, "PARTS LIST:");
                attroff(COLOR_PAIR(2) | A_BOLD);
                
                int idx = 0;
                for (const auto& part : partManager.getAllParts()) {
                    bool isCurrent = (part.id == partManager.getCurrentPartId());
                    
                    if (isCurrent) {
                        attron(COLOR_PAIR(3) | A_BOLD | A_REVERSE);
                    } else {
                        attron(COLOR_PAIR(1));
                    }
                    
                    mvprintw(patternRow, 2, "%d.", idx + 1);
                    mvprintw(patternRow, 5, "%s", part.name.c_str());
                    mvprintw(patternRow, 20, "%-12s", getPatternModeName(part.patternMode).c_str());
                    mvprintw(patternRow, 33, "%.0f BPM", part.bpm);
                    
                    if (isCurrent) {
                        attroff(COLOR_PAIR(3) | A_BOLD | A_REVERSE);
                    } else {
                        attroff(COLOR_PAIR(1));
                    }
                    
                    patternRow++;
                    idx++;
                }
                
                patternRow++;
            }

            // Draw track status
            attron(COLOR_PAIR(2) | A_BOLD);
            mvprintw(patternRow++, 0, "TRACKS:");
            attroff(COLOR_PAIR(2) | A_BOLD);

            std::vector<std::pair<std::string, std::string>> trackInfo = {
                {"hats", "[h]"},
                {"kicks", "[k]"},
                {"drums", "[d]"},
                {"percs", "[p]"}};

            for (const auto &info : trackInfo)
            {
                bool enabled = trackManager.isTrackEnabled(info.first);
                std::string name = trackManager.getTrackName(info.first);

                if (enabled)
                {
                    attron(COLOR_PAIR(3) | A_BOLD);
                    mvprintw(patternRow, 2, "✓ ");
                }
                else
                {
                    attron(COLOR_PAIR(1));
                    mvprintw(patternRow, 2, "✗ ");
                }

                mvprintw(patternRow, 4, "%s %s", name.c_str(), info.second.c_str());

                if (enabled)
                {
                    attroff(COLOR_PAIR(3) | A_BOLD);
                }
                else
                {
                    attroff(COLOR_PAIR(1));
                }

                patternRow++;
            }

            patternRow++;

            // Controls
            attron(COLOR_PAIR(2));
            mvprintw(patternRow++, 0, "CONTROLS:");
            attroff(COLOR_PAIR(2));

            if (editMode)
            {
                attron(COLOR_PAIR(1));
                mvprintw(patternRow++, 2, "Type seed | ESC - Cancel | ENTER - Generate");
                mvprintw(patternRow++, 2, "(Other controls disabled in edit mode)");
                attroff(COLOR_PAIR(1));
            }
            else
            {
                mvprintw(patternRow++, 2, "Shift+E - Edit seed | h/k/d/p - Toggle tracks | 1-7 - Switch melody");
                mvprintw(patternRow++, 2, "Shift+A/J/B/M/X - Amen/Jungle/Drill/Minimal/Random | +/- - BPM");
                mvprintw(patternRow++, 2, "Shift+N - New part | Shift+D - Duplicate | ←→ Arrows - Switch parts | Shift+P - Parts view");
                mvprintw(patternRow++, 2, "Shift+R - Reset | Shift+Q - Quit");
            }

            patternRow++;

            // Status
            attron(COLOR_PAIR(2) | A_BOLD);
            mvprintw(patternRow++, 0, "Status: ");
            attroff(COLOR_PAIR(2) | A_BOLD);
            attron(COLOR_PAIR(3));
            mvprintw(patternRow - 1, 8, "%s", statusMessage.c_str());
            attroff(COLOR_PAIR(3));

            terminal.refresh();
            lastUpdateTime = now;
        }

        // Small sleep to prevent busy waiting
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    
    // Cleanup
    std::cout << "\nShutting down..." << std::endl;
    audioEngine.stop();
    terminal.cleanup();

    return 0;
}
