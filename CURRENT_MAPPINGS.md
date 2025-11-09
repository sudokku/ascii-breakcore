# 🎵 Current Key Mappings

## ✅ Active Mappings (Samples Available)

| Key | Sound | File |
|-----|-------|------|
| `a` | Kick Drum | kick.wav |
| `s` | Snare | snare.wav |
| `d` | Hi-Hat | hat.wav |
| `k` | Clap | clap.wav |
| `l` | Percussion | perc.wav |

**Background Loop:** melody.wav ✅

---

## 🎮 System Controls

| Key | Action |
|-----|--------|
| `+` or `=` | Increase BPM |
| `-` or `_` | Decrease BPM |
| `r` or `R` | Reset sequencer |
| `q` or `Q` | Quit |

---

## 📦 Extra Samples Found

You also have these bonus melody files that could be used:
- melody-1.wav
- melody-2.wav

To use a different melody, edit `config/config.json` and change:
```json
"background_loop": "assets/samples/melody-1.wav"
```

---

## ➕ To Add More Sounds Later

If you find the missing samples (glitch, bass, amen), you can add them back by:

1. Adding the WAV files to `assets/samples/`
2. Editing `config/config.json` to add mappings like:

```json
{
  "key": "f",
  "sample": "assets/samples/glitch.wav",
  "description": "Glitch"
},
{
  "key": "j",
  "sample": "assets/samples/bass.wav",
  "description": "Bass Hit"
},
{
  "key": " ",
  "sample": "assets/samples/amen.wav",
  "description": "Amen Break"
}
```

3. Restart the program - no recompilation needed!

---

## 🚀 You're Ready to Run!

```bash
cd /Users/radu/Developer/ascii-breakcore/build
./ascii-breakcore
```

The program will:
- ✅ Load your 5 samples successfully
- ✅ Start the background melody loop
- ✅ Show "Loaded 5 out of 5 samples"
- ✅ Display the terminal UI
- ✅ Let you jam immediately!

Any unmapped keys (like `f`, `j`, space) will just show "Unmapped key" and won't crash.

Happy jamming! 🎧

