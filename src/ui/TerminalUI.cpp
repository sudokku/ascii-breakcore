#include "ui/TerminalUI.hpp"
#include <iostream>
#include <algorithm>

namespace ui {

TerminalUI::TerminalUI()
    : height_(0)
    , width_(0)
    , initialized_(false)
{
}

TerminalUI::~TerminalUI() {
    cleanup();
}

bool TerminalUI::initialize() {
    // Initialize ncurses
    initscr();
    
    if (!has_colors()) {
        std::cerr << "Terminal does not support colors" << std::endl;
        endwin();
        return false;
    }
    
    start_color();
    cbreak();              // Disable line buffering
    noecho();              // Don't echo input
    keypad(stdscr, TRUE);  // Enable special keys
    nodelay(stdscr, TRUE); // Non-blocking input
    curs_set(0);           // Hide cursor
    
    initColors();
    updateDimensions();
    
    initialized_ = true;
    return true;
}

void TerminalUI::cleanup() {
    if (initialized_) {
        endwin();
        initialized_ = false;
    }
}

void TerminalUI::initColors() {
    init_pair(COLOR_NORMAL, COLOR_WHITE, COLOR_BLACK);
    init_pair(COLOR_HEADER, COLOR_CYAN, COLOR_BLACK);
    init_pair(COLOR_ACTIVE, COLOR_GREEN, COLOR_BLACK);
    init_pair(COLOR_INACTIVE, COLOR_BLUE, COLOR_BLACK);
    init_pair(COLOR_ERROR, COLOR_RED, COLOR_BLACK);
}

void TerminalUI::updateDimensions() {
    getmaxyx(stdscr, height_, width_);
}

void TerminalUI::clear() {
    ::clear();
    updateDimensions();
}

void TerminalUI::refresh() {
    ::refresh();
}

void TerminalUI::drawHeader(const std::string& title) {
    attron(COLOR_PAIR(COLOR_HEADER) | A_BOLD);
    mvprintw(0, (width_ - title.length()) / 2, "%s", title.c_str());
    attroff(COLOR_PAIR(COLOR_HEADER) | A_BOLD);
    
    // Draw separator line
    mvhline(1, 0, ACS_HLINE, width_);
}

void TerminalUI::drawBPM(double bpm) {
    attron(COLOR_PAIR(COLOR_NORMAL));
    mvprintw(2, 2, "BPM: %.1f", bpm);
    attroff(COLOR_PAIR(COLOR_NORMAL));
}

void TerminalUI::drawCurrentBeat(double beat) {
    attron(COLOR_PAIR(COLOR_NORMAL));
    mvprintw(2, 20, "Beat: %.2f", beat);
    attroff(COLOR_PAIR(COLOR_NORMAL));
}

void TerminalUI::drawInputFeed(const std::string& recentInput) {
    int feedRow = 4;
    attron(COLOR_PAIR(COLOR_ACTIVE));
    mvprintw(feedRow, 2, "ASCII Input: ");
    attroff(COLOR_PAIR(COLOR_ACTIVE));
    
    attron(COLOR_PAIR(COLOR_NORMAL) | A_BOLD);
    // Display last N characters that fit on screen
    int maxChars = width_ - 17;
    std::string display = recentInput;
    if (display.length() > static_cast<size_t>(maxChars)) {
        display = display.substr(display.length() - maxChars);
    }
    mvprintw(feedRow, 15, "%s", display.c_str());
    attroff(COLOR_PAIR(COLOR_NORMAL) | A_BOLD);
}

void TerminalUI::drawAudioBar(const std::string& label, float level, int row) {
    const int barWidth = std::min(50, width_ - 20);
    const int filledWidth = static_cast<int>(level * barWidth);
    
    // Draw label
    attron(COLOR_PAIR(COLOR_NORMAL));
    mvprintw(row, 2, "[%s]", label.c_str());
    attroff(COLOR_PAIR(COLOR_NORMAL));
    
    // Draw bar
    int barStartX = 15;
    for (int i = 0; i < barWidth; ++i) {
        if (i < filledWidth) {
            if (level > 0.9f) {
                attron(COLOR_PAIR(COLOR_ERROR) | A_BOLD);
                mvaddch(row, barStartX + i, ACS_BLOCK);
                attroff(COLOR_PAIR(COLOR_ERROR) | A_BOLD);
            } else if (level > 0.7f) {
                attron(COLOR_PAIR(COLOR_ACTIVE) | A_BOLD);
                mvaddch(row, barStartX + i, ACS_BLOCK);
                attroff(COLOR_PAIR(COLOR_ACTIVE) | A_BOLD);
            } else {
                attron(COLOR_PAIR(COLOR_INACTIVE));
                mvaddch(row, barStartX + i, ACS_BLOCK);
                attroff(COLOR_PAIR(COLOR_INACTIVE));
            }
        } else {
            attron(COLOR_PAIR(COLOR_NORMAL));
            mvaddch(row, barStartX + i, ACS_CKBOARD);
            attroff(COLOR_PAIR(COLOR_NORMAL));
        }
    }
}

void TerminalUI::drawHelp() {
    int helpRow = height_ - 5;
    
    attron(COLOR_PAIR(COLOR_HEADER));
    mvprintw(helpRow, 2, "Controls:");
    attroff(COLOR_PAIR(COLOR_HEADER));
    
    attron(COLOR_PAIR(COLOR_NORMAL));
    mvprintw(helpRow + 1, 2, "Type characters to trigger sounds");
    mvprintw(helpRow + 2, 2, "'+/-' = Adjust BPM  |  'q' = Quit  |  'r' = Reset");
    attroff(COLOR_PAIR(COLOR_NORMAL));
}

void TerminalUI::drawStatus(const std::string& message) {
    int statusRow = height_ - 1;
    attron(COLOR_PAIR(COLOR_ACTIVE));
    mvprintw(statusRow, 2, "%s", message.c_str());
    clrtoeol();  // Clear to end of line
    attroff(COLOR_PAIR(COLOR_ACTIVE));
}

int TerminalUI::getKey() {
    return getch();
}

void TerminalUI::setColor(int colorPair) {
    attron(COLOR_PAIR(colorPair));
}

} // namespace ui

