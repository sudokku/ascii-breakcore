#pragma once

#include <string>
#include <vector>
#include <ncurses.h>

namespace ui {

/**
 * TerminalUI - ncurses-based terminal interface
 * Displays visualization, input feed, and controls
 */
class TerminalUI {
public:
    TerminalUI();
    ~TerminalUI();
    
    // Initialize ncurses
    bool initialize();
    void cleanup();
    
    // Update display
    void clear();
    void refresh();
    
    // Display components
    void drawHeader(const std::string& title);
    void drawBPM(double bpm);
    void drawCurrentBeat(double beat);
    void drawInputFeed(const std::string& recentInput);
    void drawAudioBar(const std::string& label, float level, int row);
    void drawHelp();
    void drawStatus(const std::string& message);
    
    // Input handling
    int getKey();  // Non-blocking key input (returns -1 if no key)
    
    // Utilities
    void setColor(int colorPair);
    int getHeight() const { return height_; }
    int getWidth() const { return width_; }

private:
    void initColors();
    void updateDimensions();
    
    int height_;
    int width_;
    bool initialized_;
    
    // Color pairs
    enum ColorPairs {
        COLOR_NORMAL = 1,
        COLOR_HEADER = 2,
        COLOR_ACTIVE = 3,
        COLOR_INACTIVE = 4,
        COLOR_ERROR = 5
    };
};

} // namespace ui

