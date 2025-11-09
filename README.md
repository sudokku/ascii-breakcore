# 🎧 ASCII Breakcore Terminal

A live-coding style terminal instrument that transforms ASCII text into breakcore beats. Type any string, and it becomes a 32-step rhythmic pattern that plays over background loops.

> **"Text art meets breakcore sampler"**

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

1. **Type a string** (e.g., "Hello Breakcore")
2. **Press ENTER** → Your text becomes a 32-step beat pattern
3. **Each character** deterministically triggers drum sounds
4. **Press 1-3** to switch background melody loops live
5. **Pattern loops** over the melody in sync

### Example
```
Input:  "boom bap"
Result: b o o m   b a p   [24 silent steps]
        ↓ ↓ ↓ ↓   ↓ ↓ ↓
        Different sounds based on each character
```

---

## 🎮 Controls

| Key | Action |
|-----|--------|
| **Type** | Build pattern (max 32 chars) |
| **ENTER** | Play pattern |
| **BACKSPACE** | Delete character |
| **1-3** | Switch background loop |
| **+/-** | Adjust BPM |
| **Shift+R** | Reset pattern |
| **Shift+Q** | Quit |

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

### Background Loops
```json
{
  "background_loops": [
    {"name": "Melody 1", "file": "assets/samples/loop/melody-1.wav"},
    {"name": "Melody 2", "file": "assets/samples/loop/melody-2.wav"},
    {"name": "Melody 3", "file": "assets/samples/loop/melody-3.wav"}
  ]
}
```

---

## 🔧 Requirements

### Dependencies
- **C++17** compiler (Clang/GCC)
- **RtAudio** - Real-time audio playback
- **libsndfile** - WAV file loading
- **ncurses** - Terminal UI
- **nlohmann-json** - Config parsing
- **CMake 3.15+**

### Install on macOS
```bash
brew install rtaudio libsndfile ncurses nlohmann-json cmake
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

## 🎨 How Pattern Mapping Works

### Deterministic Seeding
Each ASCII character maps to specific sample(s) based on its value:
- **Lowercase (a-z):** Single drum hits
- **Uppercase (A-Z):** Often layered sounds
- **Numbers (0-9):** Specific patterns
- **Symbols (!@#$):** Complex combinations
- **Spaces:** Silence (rhythmic gaps)

### Example
```
"Hello" maps to:
H → samples based on ASCII(72)
e → samples based on ASCII(101)
l → samples based on ASCII(108)
l → same as above (repeating)
o → samples based on ASCII(111)
```

Same string always produces the same beat! Share patterns: "Try typing 'DROP THE BASS'!"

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

---

## 📜 License

Open source project - feel free to use, modify, and share!

---

## 🎧 Credits

Built with:
- RtAudio for low-latency audio
- libsndfile for WAV support
- ncurses for terminal UI
- nlohmann/json for configuration

---

**Now start making breakcore from text!** 🔊
