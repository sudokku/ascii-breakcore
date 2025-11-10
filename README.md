# 🎧 ASCII Breakcore Terminal

A live-coding style terminal instrument with **4 independent audio tracks** (Hats, Kicks, Drums, Percs). Type any string to generate musically coherent breakcore patterns across all tracks, perfectly synced with background melodies.

> **"Multi-track text sequencer for breakcore"**

---

## 🎮 Quick Start

```bash
# Build
cd ascii-breakcore
mkdir -p build && cd build
cmake .. && make

# Run
./ascii-breakcore
```

---

## 🎵 How It Works

1. **Type a string** (e.g., "breakcore")
2. **Press ENTER** → Generates patterns across **4 independent tracks**
3. **Toggle tracks** (h/k/d/p) to layer sounds
4. **Switch melodies** (1-3) - auto-syncs BPM
5. **Everything stays in sync** - tracks & melody reset together

### Multi-Track System

Your input string generates patterns for **4 specialized tracks**:

```
Input: "breakcore"
   ↓
[HATS]  ████░█░█  Dense 16th note grooves
[KICKS] █░░░█░░░  Foundation on strong beats
[DRUMS] ░░█░░█░█  Snares & toms (backbeat + fills)
[PERCS] ░█░░█░░░  Sparse accents & effects
```

### Track-Specific Patterns

Each track generates its own musically appropriate pattern:

- **HATS** (5 samples): Dense groove (every 2-4 steps, higher on even steps)
- **KICKS** (4 samples): Foundation patterns (four-on-floor, syncopated, double-time, minimal)
- **DRUMS** (6 samples): Snares/toms (backbeat, amen-style, syncopated, + fills)
- **PERCS** (8 samples): Sparse accents (claps, percs, crashes, cowbell, shaker)

### Auto-Sync System

- **BPM Detection**: Automatically detects each melody's native tempo
- **Auto-Sync**: Sets sequencer BPM to match the melody
- **Reset on Change**: Switching melodies or patterns resets everything to step 0
- **Perfect Timing**: All tracks and melody start together

---

## 🎮 Controls

### Edit Mode System
The app has **two modes** to prevent accidental control triggers while typing:

**🟢 CONTROL MODE** (default)
- All controls (h/k/d/p, 1-7, +/-, Shift+E, etc.) are active
- Press **Shift+E** to enter EDIT MODE

**🟡 EDIT MODE** (seed editing)
- Only typing, backspace, ENTER, and ESC work
- All other controls are disabled
- Press **ESC** to cancel and return to CONTROL MODE
- Press **ENTER** to generate patterns and return to CONTROL MODE

### Key Bindings

| Key | Action | Available In |
|-----|--------|--------------|
| **Shift+E** | Enter EDIT MODE | Control Mode |
| **Type** | Build seed (max 32 chars) | Edit Mode |
| **ESC** | Cancel edit, return to CONTROL MODE | Edit Mode |
| **ENTER** | Generate patterns & return to CONTROL MODE | Edit Mode |
| **BACKSPACE** | Delete character | Edit Mode |
| **h** | Toggle Hats track | Control Mode |
| **k** | Toggle Kicks track | Control Mode |
| **d** | Toggle Drums track | Control Mode |
| **p** | Toggle Percs track | Control Mode |
| **1-7** | Switch melody (auto-syncs BPM & resets) | Control Mode |
| **+/-** | Adjust BPM | Control Mode |
| **Shift+R** | Reset (sync all tracks & melody to start) | Control Mode |
| **Shift+Q** | Quit | Control Mode |

> **Tip:** Press **Shift+E** to start editing a seed. The UI shows "EDIT MODE" when active. Press ESC to exit without saving.

---

## 📁 Project Structure

```
ascii-breakcore/
├── src/
│   ├── main.cpp              # Main application
│   ├── audio/                # Audio engine (RtAudio + libsndfile)
│   ├── core/                 # Pattern sequencer & timing
│   └── ui/                   # Terminal UI (ncurses)
├── config/
│   └── config.json           # Sample mappings & loops
├── assets/samples/
│   ├── *.wav                 # Drum samples
│   └── loop/*.wav            # Background melodies
└── build/
    └── ascii-breakcore       # Executable
```

---

## ⚙️ Configuration

Edit `config/config.json` to customize:

### Sample Mappings
All samples are loaded in order. The pattern sequencer automatically maps ASCII characters to samples deterministically.

```json
{
  "mappings": [
    {"key": "auto", "sample": "assets/samples/kick.wav", "description": "Kick"},
    {"key": "auto", "sample": "assets/samples/snare.wav", "description": "Snare"}
    // Add up to 99 samples!
  ]
}
```

### Track-Based Configuration
```json
{
  "tracks": {
    "hats": {
      "name": "Hats",
      "description": "Hi-hats and cymbals for groove",
      "samples": [
        {"sample": "assets/samples/hihat-808.wav", "description": "808 closed hihat"},
        ...
      ]
    },
    "kicks": { ... },
    "drums": { ... },
    "percs": { ... }
  }
}
```

### Background Loops
```json
{
  "background_loops": [
    {"name": "Melody 1", "file": "assets/samples/loop/melody-1.wav"},
    {"name": "Melody 2", "file": "assets/samples/loop/melody-2.wav"},
    {"name": "Melody 3", "file": "assets/samples/loop/melody-3.wav"},
    {"name": "Melody 4", "file": "assets/samples/loop/melody-4.wav"},
    {"name": "Melody 5", "file": "assets/samples/loop/melody-5.wav"},
    {"name": "Melody 6", "file": "assets/samples/loop/melody-6.wav"},
    {"name": "Melody 7", "file": "assets/samples/loop/melody-7.wav"}
  ]
}
```

**Auto-Sync:** The program detects each melody's native BPM on startup and automatically syncs the sequencer when you switch melodies. All tracks reset together for perfect timing.

---

## 🔧 Requirements

### Dependencies
- **C++17** compiler (Clang/GCC)
- **RtAudio** - Real-time audio playback
- **libsndfile** - WAV file loading
- **aubio** - Automatic BPM/tempo detection
- **ncurses** - Terminal UI
- **nlohmann-json** - Config parsing
- **CMake 3.15+**

### Install on macOS
```bash
brew install rtaudio libsndfile aubio ncurses nlohmann-json cmake
```

### Audio Samples
- Place WAV files in `assets/samples/`
- Background loops in `assets/samples/loop/`
- **Must be 44100 Hz sample rate**

Convert samples if needed:
```bash
sox input.wav -r 44100 output.wav
```

---

## 🎨 How Seed-Based Generation Works

### Algorithmic Pattern Generation
Your input string is hashed into a seed that deterministically generates a musical pattern:

1. **String → Hash**: "breakcore" → uint32 seed
2. **Seed → RNG**: Deterministic random number generator
3. **Template Selection**: RNG selects from 7 pattern templates
4. **Sample Placement**: Intelligently places samples by category:
   - **Kicks** on strong beats (0, 8, 16, 24)
   - **Snares** on backbeats and syncopated positions
   - **Hihats** creating groove density
   - **Percussion** fills on accents
   - **Breaks** for amen-style drum programming

### Category-Based Sampling
Samples are organized by function:
- **kick** - Low frequency foundation
- **snare** - Mid-range transients
- **hihat** - High frequency groove
- **openhat** - Accent and variation
- **clap** - Layered with snares
- **perc** - Fills and complexity
- **tom** - Melodic percussion
- **crash/ride** - Emphasis points

### Deterministic = Shareable
Same string always produces the same beat! Share patterns:
- `"breakcore"` → Always selects the same template & pattern
- `"glitch city"` → Different template, different vibe
- `"808 909"` → Yet another unique pattern

Try: `"DROP THE BASS"`, `"amen break"`, `"jungle fever"`, `"glitch"` 🔥

---

## 🎵 Pattern System

### 32-Step Patterns
All patterns are exactly **32 steps** (1/16th notes):
- Short input (e.g., "hi") → Padded with spaces (silence)
- Full input (32 chars) → All steps active
- Spaces = silence, creating rhythmic gaps

### Visual Display
```
Current Pattern: hello...........................
                 ^^^^^...........................
                 active  silence (27 steps)
Step: 5/32
```

---

## 🎯 Scaling to More Samples

The system automatically scales to any number of samples:
- **5 samples:** Many characters share sounds
- **99 samples:** Almost every character unique!
- Just add WAV files and update config.json

---

## 🐛 Troubleshooting

### Scratching/Distorted Audio
**Issue:** Sample rate mismatch  
**Fix:** Convert samples to 44100 Hz
```bash
for file in assets/samples/*.wav; do
    sox "$file" -r 44100 "temp_${file##*/}"
    mv "temp_${file##*/}" "$file"
done
```

### Samples Not Loading
- Check file paths in config.json
- Ensure WAV files exist
- Verify 44100 Hz sample rate
- Check console output for warnings

### Terminal Display Issues
- Ensure terminal is at least 80x24 characters
- Try different terminal emulator
- Check ncurses is properly installed

---

## 🔮 Future Ideas

- ASCII melody generator (character → scale notes)
- Live tempo glitches / BPM modulation  
- Random sample slicing (amen break style)
- Bitcrusher / distortion effects
- Session recording to WAV
- MIDI output support
- Preset pattern library

---

## 🎓 Technical Details

**Architecture:**
- Real-time audio mixing (RtAudio callback thread)
- Lock-free audio/UI communication (atomics)
- Sample-accurate timing synchronized to BPM
- Pattern sequencer with deterministic mapping
- ncurses-based visualization (~30 FPS)

**Audio Engine:**
- Sample rate: 44100 Hz
- Buffer size: 256 frames (~5.8ms latency)
- Format: 32-bit float, stereo
- Sample rate checking with warnings
- Automatic tempo detection using aubio (beat tracking)

---

## 📜 License

Open source project - feel free to use, modify, and share!

---

## 🎧 Credits

Built with:
- RtAudio for low-latency audio
- libsndfile for WAV support
- aubio for tempo detection
- ncurses for terminal UI
- nlohmann/json for configuration

---

**Now start making breakcore from text!** 🔊
