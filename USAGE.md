# 📖 Usage Guide

## Getting Started

```bash
cd build
./ascii-breakcore
```

---

## Pattern Creation

### Step-by-Step
1. **Type your text** (any ASCII characters, max 32)
2. **Press ENTER** to play
3. **Pattern loops** automatically (32 steps)

### Examples

**Simple:**
```
Input: "kick"
Result: 4 active steps + 28 silent steps
```

**Medium:**
```
Input: "boom bap boom bap"
Result: 17 active steps + 15 silent
```

**Full:**
```
Input: "asdkasdkasdkasdkasdkasdkasdkasd" (32 chars)
Result: All 32 steps active!
```

---

## Live Controls

### Loop Switching
- **1** = melody-1.wav
- **2** = melody-2.wav
- **3** = melody-3.wav

Switch anytime while pattern plays!

### BPM Control
- **+** or **=** to increase (default: 140 BPM)
- **-** or **_** to decrease

### Pattern Control
- **Shift+R** to reset and type new pattern
- **Shift+Q** to quit

---

## Character Mapping

### How It Works
Each character maps to sample(s) deterministically:

```
Lowercase (a-z) → Single drum hits
Uppercase (A-Z) → Layered sounds
Numbers (0-9)   → Patterns
Symbols (!@#)   → Complex layers
Spaces          → Silence
```

### Example Pattern
```
"A!B!C!" 
↓
Uppercase + symbols = dense layered beat
```

---

## Display Elements

### Input Mode
```
Enter Pattern: [your text here_]
```

### Playing Mode
```
Current Pattern: boom bap.......................
                      ^
                      Current step (highlighted)
Step: 5/32

[L] ████████░░░░░░░░░░  ← Left channel
[R] ███████░░░░░░░░░░░  ← Right channel
[Master] █████████░░░░  ← Volume
```

Dots (`.`) represent silent steps (spaces).

---

## Adding Samples

### Drum Samples
1. Add WAV files to `assets/samples/`
2. Update `config/config.json`:
```json
{
  "mappings": [
    {"key": "auto", "sample": "assets/samples/your-sample.wav", "description": "Name"}
  ]
}
```
3. Restart program

### Background Loops
1. Add WAV to `assets/samples/loop/`
2. Add to config:
```json
{
  "background_loops": [
    {"name": "Loop 4", "file": "assets/samples/loop/your-loop.wav"}
  ]
}
```
3. Restart, press **4** to use it

### Requirements
- **44100 Hz sample rate** (crucial!)
- 16 or 24-bit WAV format
- Mono or stereo

Convert if needed:
```bash
sox input.wav -r 44100 output.wav
```

---

## Pattern Tips

### Sparse Rhythm
```
"a s d k"
→ Short phrase with lots of space
→ Breathing room between hits
```

### Dense Rhythm
```
"asdkasdkasdkasdkasdkasdkasdkasd"
→ Every step filled
→ Constant action
```

### Using Spaces
```
"boom  bap  boom  bap"
→ Spaces create gaps
→ Rhythmic structure
```

### Capital for Emphasis
```
"aaaa AAAA"
→ Lowercase = normal
→ Uppercase = layered/emphasized
```

---

## Workflow Ideas

### Build-Up
1. Start: Type "hi" (sparse)
2. Switch: Press **2** (different melody)
3. Intensify: Reset, type "boom bap boom bap"
4. Drop: Type full 32-char pattern

### Live Performance
1. Prepare 3-4 patterns in your head
2. Type first pattern
3. Switch loops (1-3) for variation
4. Change BPM (+/-) for energy
5. Switch patterns (Shift+R) between sections

### Experimentation
- Try your name
- Try random typing
- Try repeated characters
- Try symbols only
- Same string always produces same beat!

---

## Troubleshooting

**No sound?**
- Check samples loaded (see startup messages)
- Verify audio device working
- Try increasing volume (+)

**Distorted/scratchy audio?**
- Check sample rate: must be 44100 Hz
- Look for warnings in startup output
- Convert samples using sox

**Loop won't switch?**
- Check loop loaded successfully
- Verify file path in config.json
- Look for "Loaded loop X" messages

**Display glitches?**
- Increase terminal size (80x24 minimum)
- Try different terminal emulator
- Check ncurses installed

---

## Sample Rate Fix

If sounds are distorted, scratchy, or wrong speed:

```bash
cd assets/samples

# Fix all samples
for file in *.wav; do
    sox "$file" -r 44100 "fixed_${file}"
    mv "fixed_${file}" "$file"
done

# Fix all loops
cd loop
for file in *.wav; do
    sox "$file" -r 44100 "fixed_${file}"
    mv "fixed_${file}" "$file"
done
```

---

## Quick Reference Card

```
┌─────────────────────────────────────────┐
│ ASCII BREAKCORE - QUICK REFERENCE       │
├─────────────────────────────────────────┤
│ TYPE          Build pattern (max 32)    │
│ ENTER         Play pattern              │
│ BACKSPACE     Delete character          │
│                                          │
│ 1-3           Switch loops              │
│ +/-           Adjust BPM                │
│                                          │
│ Shift+R       Reset pattern             │
│ Shift+Q       Quit                      │
└─────────────────────────────────────────┘
```

---

Happy jamming! 🎧

