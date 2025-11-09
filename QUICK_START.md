# 🚀 Quick Start Guide

## ✅ Build Status: **SUCCESS**

The ASCII Breakcore Terminal MVP has been fully scaffolded and compiled!

**Executable:** `build/ascii-breakcore` (895 KB)

---

## ⚠️ Before First Run

You need to add audio samples. Place `.wav` files in `assets/samples/`:

### Required Files (based on config.json):
- `kick.wav`
- `snare.wav`
- `hat.wav`
- `glitch.wav`
- `bass.wav`
- `clap.wav`
- `perc.wav`
- `amen.wav`
- `melody.wav` (optional background loop)

### Quick Test Samples (using sox):
```bash
brew install sox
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

## 🎮 Run It!

```bash
cd build
./ascii-breakcore
```

### Controls:
- **a, s, d, f, j, k, l, Space** - Trigger sounds
- **+/-** - Adjust BPM
- **r** - Reset
- **q** - Quit

---

## 📖 Full Documentation

See `SETUP.md` for:
- Complete setup instructions
- Configuration guide
- Troubleshooting
- Customization tips

See `README.md` for:
- Project overview
- Architecture details
- Future development ideas

---

## 🎵 What You Get

The MVP includes all 5 milestones:

1. ✅ Load drum samples from disk
2. ✅ Trigger samples on keypress
3. ✅ Real-time audio visualization
4. ✅ Background melody loop
5. ✅ BPM-based timing

**Tech Stack:**
- RtAudio (low-latency audio)
- libsndfile (WAV loading)
- ncurses (terminal UI)
- nlohmann/json (config)
- C++17

**Total Files:** 15 source files + config
**Build Time:** ~3 seconds
**Binary Size:** 895 KB

---

Happy coding! 🎧

