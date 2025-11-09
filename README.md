# 🎧 ASCII Breakcore Terminal

## Overview
**ASCII Breakcore Terminal** is a live-coding style terminal instrument that transforms ASCII characters into real-time breakcore and drum & bass sounds.  
Each character you type becomes part of the rhythm — kicks, snares, glitches, and melodic textures — while the terminal visualizes the performance in motion.

> Think: “text art meets breakcore sampler.”

---

## 🎵 Core Features

- **Real-Time Audio Engine**
  - Built with **RtAudio** or **PortAudio** for ultra-low-latency playback.
  - **libsndfile** for loading and playing WAV samples.
  - Supports basic effects: pitch shift, slice shuffle, and bitcrush.

- **ASCII → Sound Mapping**
  - Each ASCII character triggers a unique sound or sample.
  - Configurable mappings stored in a simple `config.json`.
  - Example:  
    ```
    a → kick
    s → snare
    d → hat
    f → glitch slice
    ```

- **Melody Loop**
  - Optional background ambient pad or arpeggio loop.
  - Loops continuously while ASCII events trigger percussive layers.

- **Terminal UI (ncurses)**
  - Displays:
    - Active tracks (kick/snare/hat/melody)
    - ASCII input feed
    - Visual amplitude bars
    - Current BPM, mode, and active melody
  - Supports keyboard input for:
    - Mode switching (drum / melody / config)
    - Tempo and kit selection

- **Sequencer**
  - Schedules triggers with timing based on BPM.
  - Random slice reordering for chaotic breakcore effects.

- **Recording**
  - Saves live jams to `.wav` using **libsndfile**.

---

## 🚀 Future Ideas

- ASCII-based **melody generator** (characters mapped to scale notes)
- Live **tempo glitches** and BPM modulation
- **Random sample slicing** for amen-break style variation
- **Bitcrusher / distortion** toggles
- **Session seed** system for reproducible jams
- **Preset kits** for quick switching
- **MIDI output** for external gear
- Optional **SDL / JUCE GUI** visualization layer

---

## 🧩 Project Structure

src/
├─ main.cpp
├─ audio/
│ ├─ AudioEngine.hpp/.cpp // Playback engine using RtAudio
│ ├─ Sample.hpp/.cpp // WAV loading & triggering
├─ ui/
│ ├─ TerminalUI.hpp/.cpp // ncurses-based live display
├─ core/
│ ├─ Sequencer.hpp/.cpp // Event timing / BPM
│ ├─ AsciiMapper.hpp/.cpp // Character → sound logic
assets/
├─ samples/
│ ├─ kick.wav
│ ├─ snare.wav
│ ├─ hat.wav
│ └─ amen.wav
config/
├─ config.json // Character mappings & settings

---

## ⚙️ Tech Stack

| Component | Library | Purpose |
|------------|----------|----------|
| Audio | RtAudio / PortAudio | Real-time audio playback |
| File I/O | libsndfile | WAV loading and saving |
| UI | ncurses | Terminal-based visualization |
| Config | nlohmann/json | Mappings and presets |
| Language | C++17+ | Core implementation |

---

## 🧠 MVP Milestones

1. Load drum samples from `/assets/samples/`.
2. Play corresponding sample when an ASCII key is pressed.
3. Display basic amplitude bars in the terminal.
4. Loop a single melody sample in the background.
5. Maintain BPM-based timing for playback.

---

## 🧪 Example Session

$ ./ascii-breakcore

Select melody: [1] ambient_pad [2] lofi_bass [3] none
Type your groove:
asddfaasfjjj!!11

Output:

[Melody] ▓▓▒░░░░░░
[Kick] █░█░█░█░█
[Snare] ░░█░░█░░█
[Hat] ████░░░░░
ASCII → "asddfaasfjjj!!11"


Each typed character triggers a sound while visuals update in sync with the beat.

---

## 🛠️ Build Instructions

**Dependencies:**
- C++17+
- RtAudio or PortAudio
- libsndfile
- ncurses
- nlohmann/json (header-only)

**Build with CMake:**
```bash
git clone https://github.com/yourname/ascii-breakcore.git
cd ascii-breakcore
mkdir build && cd build
cmake ..
make
./ascii-breakcore
