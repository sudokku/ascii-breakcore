# 🎧 ASCII Breakcore Terminal - Setup Guide

## ✅ Installation Complete!

The MVP has been successfully scaffolded and built. All dependencies are installed and the executable is ready to run.

---

## 📁 Project Structure

```
ascii-breakcore/
├── src/
│   ├── main.cpp              # Main application
│   ├── audio/
│   │   ├── AudioEngine.cpp   # RtAudio playback engine
│   │   └── Sample.cpp        # WAV sample loading
│   ├── core/
│   │   ├── AsciiMapper.cpp   # Character → sound mapping
│   │   └── Sequencer.cpp     # BPM-based timing
│   └── ui/
│       └── TerminalUI.cpp    # ncurses visualization
├── assets/
│   └── samples/              # ⚠️ PUT YOUR AUDIO SAMPLES HERE
├── config/
│   └── config.json           # ASCII character mappings
├── build/
│   └── ascii-breakcore       # ✅ Compiled executable
└── CMakeLists.txt
```

---

## 🎵 Next Steps: Add Audio Samples

### Required Sample Files

Based on the current `config.json`, you need these WAV files in `assets/samples/`:

1. **kick.wav** - Kick drum
2. **snare.wav** - Snare drum
3. **hat.wav** - Hi-hat
4. **glitch.wav** - Glitch sound
5. **bass.wav** - Bass hit
6. **clap.wav** - Clap
7. **perc.wav** - Percussion
8. **amen.wav** - Amen break (for spacebar)
9. **melody.wav** - Background melody loop (optional)

### Where to Get Samples

**Free Sample Sources:**
- [Freesound.org](https://freesound.org) - CC0/CC-BY licensed samples
- [99Sounds](https://99sounds.org) - Free sample packs
- [Bedroom Producers Blog](https://bedroomproducersblog.com/free-samples/) - Curated free packs
- [LoopCloud](https://www.loopcloud.com/cloud/free-sounds) - Free sounds

**Quick Test:**
If you just want to test the app, you can generate simple test tones:
```bash
# Install sox if needed
brew install sox

# Generate test samples (simple sine waves)
cd assets/samples/
sox -n kick.wav synth 0.1 sine 60
sox -n snare.wav synth 0.15 noise whitenoise
sox -n hat.wav synth 0.05 noise whitenoise
sox -n glitch.wav synth 0.2 noise pinknoise
sox -n bass.wav synth 0.3 sine 100
sox -n clap.wav synth 0.1 noise whitenoise
sox -n perc.wav synth 0.08 sine 800
sox -n amen.wav synth 1.0 sine 200
sox -n melody.wav synth 4.0 sine 440
```

---

## 🚀 Running the Application

### Option 1: Run from build directory
```bash
cd build
./ascii-breakcore
```

### Option 2: Run from project root
```bash
./build/ascii-breakcore
```

### Option 3: Install system-wide (optional)
```bash
cd build
sudo make install
ascii-breakcore  # Run from anywhere
```

---

## 🎮 Controls

Once running, you'll see a live terminal interface:

### Key Mappings (default config.json)
- `a` - Kick drum
- `s` - Snare
- `d` - Hi-hat
- `f` - Glitch
- `j` - Bass hit
- `k` - Clap
- `l` - Percussion
- `Space` - Amen break

### System Controls
- `+` / `=` - Increase BPM
- `-` / `_` - Decrease BPM
- `r` - Reset sequencer
- `q` - Quit

---

## ⚙️ Configuration

Edit `config/config.json` to customize:

```json
{
  "default_bpm": 140.0,
  "background_loop": "assets/samples/melody.wav",
  "mappings": [
    {
      "key": "a",
      "sample": "assets/samples/kick.wav",
      "description": "Kick Drum"
    }
    // ... add more mappings
  ]
}
```

### Add More Keys

You can map any printable ASCII character to a sample:

```json
{
  "key": "z",
  "sample": "assets/samples/your_custom_sample.wav",
  "description": "Custom Sound"
}
```

---

## 🧪 Testing Without Samples

If you want to test the app immediately without samples, you can:

1. **Comment out the background loop** in `config.json`:
   ```json
   "background_loop": "",
   ```

2. **Generate quick test tones** (see "Where to Get Samples" above)

3. **Or just run it** - unmapped keys will show a warning but won't crash

---

## 🐛 Troubleshooting

### "Failed to load sample"
- Ensure WAV files exist in `assets/samples/`
- Check file paths in `config.json` are correct
- WAV files should be 16-bit or 24-bit PCM format

### "No audio devices found"
- Check system audio settings
- Ensure nothing else is blocking audio
- Try running with `sudo` (not recommended for regular use)

### "Failed to initialize terminal UI"
- Your terminal must support ncurses
- Try a different terminal emulator
- Ensure terminal is at least 80x24 characters

### Audio Glitches / Dropouts
- Increase buffer size in `main.cpp` (line 26):
  ```cpp
  audioEngine.initialize(44100, 512);  // Increase from 256
  ```
- Close other audio applications
- Check CPU usage

---

## 🔧 Rebuilding

If you modify the code:

```bash
cd build
make
```

If you change CMakeLists.txt:

```bash
cd build
rm -rf *
cmake ..
make
```

---

## 🎨 Customization Ideas

1. **Change the BPM range** - Edit `Sequencer::setBPM()` in `src/core/Sequencer.cpp`
2. **Add more audio bars** - Modify `TerminalUI` to visualize individual samples
3. **Implement effects** - Add pitch shift, reverb in `AudioEngine`
4. **MIDI output** - Add MIDI support to trigger external gear
5. **Recording** - Implement recording to WAV using libsndfile

---

## 📚 MVP Milestone Completion

✅ **Milestone 1:** Load drum samples from `/assets/samples/`  
✅ **Milestone 2:** Play corresponding sample when an ASCII key is pressed  
✅ **Milestone 3:** Display basic amplitude bars in the terminal  
✅ **Milestone 4:** Loop a single melody sample in the background  
✅ **Milestone 5:** Maintain BPM-based timing for playback  

---

## 🎓 Next Development Steps

See `README.md` "Future Ideas" section for:
- ASCII melody generator
- Live tempo glitches
- Random sample slicing
- Bitcrusher/distortion
- Session seed system
- Preset kits

---

## 🆘 Need Help?

The project is fully scaffolded and functional. The main requirement now is:

**→ Add audio samples to `assets/samples/` directory**

Once you have samples in place, simply run:
```bash
cd /Users/radu/Developer/ascii-breakcore/build
./ascii-breakcore
```

Enjoy making breakcore beats with ASCII! 🎵🔊

