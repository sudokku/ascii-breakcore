# 🎵 Pattern Generator Implementation

## Overview

The ASCII Breakcore Terminal now uses **seed-based algorithmic pattern generation** instead of simple character-to-sound mapping. This creates musically coherent breakcore patterns that lay well over melodies.

---

## What Changed?

### Before (Character Mapping):
```
"Hello" → H e l l o
          ↓ ↓ ↓ ↓ ↓
     [kick][hat][snare][snare][perc]
```
**Problem:** Random, unmusical patterns that don't groove

### After (Seed-Based Generation):
```
"Hello" → hash(0x12AB34CD) → RNG → Template: "Breakbeat"
          ↓
    Generated 32-step pattern with:
    - Kicks on beats 0, 6, 16, 22
    - Snares on 4, 10, 14, 20, 26, 30
    - Hihat groove with density variation
    - Percussion fills on accents
    - Amen-style drum breaks
```
**Result:** Musically coherent patterns that actually sound like breakcore

---

## Architecture

### 1. Pattern Generator (`src/core/PatternGenerator.cpp`)
**Core component** that generates patterns from seeds.

**Key Functions:**
- `hashString()` - Converts string to deterministic uint32 seed
- `generate()` - Main generation function
- `getTemplates()` - Returns 7 predefined pattern templates
- `generateKicks/Snares/Hihats()` - Layer-specific generation
- `addBreaks()` - Amen-style drum break fills

### 2. Pattern Templates
**7 different styles** inspired by breakcore/electronic music:

| Template | Style | Characteristics |
|----------|-------|-----------------|
| **Four-on-Floor** | Techno | Steady kicks, simple backbeat |
| **Breakbeat** | Amen | Complex snares, syncopation, breaks |
| **Halftime** | Slow | Sparse groove, emphasis on space |
| **Glitch** | Chaotic | Erratic placement, high density |
| **Minimal** | Sparse | Few elements, clean |
| **Drum Roll** | Build-up | Snare rolls, tension |
| **Jungle** | DnB | Double-time patterns, fast breaks |

### 3. Sample Categories
Samples are now organized by **function**, not just loaded in order:

```json
{
  "sample": "assets/samples/kick-808.wav",
  "description": "Classic 808 kick",
  "category": "kick"  // ← NEW!
}
```

**Categories:**
- `kick` - Foundation (5 samples)
- `snare` - Backbeat (5 samples)
- `hihat` - Groove (5 samples)
- `openhat` - Accent (3 samples)
- `clap` - Layer (3 samples)
- `perc` - Fills (5 samples)
- `tom` - Melodic (4 samples)
- `crash`, `ride`, `shaker`, `cowbell` - Accents

---

## How It Works

### Step 1: Seed Hashing
```cpp
uint32_t seed = hashString("breakcore");
// seed = 0x8F3A21B4 (deterministic)
```

### Step 2: Template Selection
```cpp
std::mt19937 rng(seed);  // Seeded RNG
int templateIdx = selectTemplate(rng, 7);
// templateIdx = 1 (Breakbeat template)
```

### Step 3: Pattern Generation
```cpp
const PatternTemplate& tmpl = templates[1];  // Breakbeat

// Generate kicks on template positions
for (int pos : tmpl.kickPositions) {  // {0, 6, 16, 22}
    int kickSample = pickSample(categoryMap.kicks, rng);
    pattern[pos].push_back(kickSample);
}

// Same for snares, hihats, percussion...
```

### Step 4: Add Variations
- **Hihat density** based on template groove pattern
- **Percussion fills** on accent positions
- **Amen breaks** in last 8 steps (if template allows)
- **Clap layering** on snares for punch

---

## Example Patterns

### `"breakcore"` → Breakbeat Template
```
Step: 0  2  4  6  8 10 12 14 16 18 20 22 24 26 28 30
Kick: X     .  X  .  .  .  .  X  .  .  X  .  .  .  .
Snar: .  .  X  .  .  X  .  X  .  .  X  .  .  X  .  X
Hhat: X  .  X  .  X  .  X  .  X  .  X  .  X  .  X  .
Perc: .  .  .  .  .  .  .  .  .  .  .  .  X  X  X  X
      ↑                          ↑              ↑Break
    Strong                     Strong          Fill
```

### `"808 909"` → Four-on-Floor Template
```
Step: 0  2  4  6  8 10 12 14 16 18 20 22 24 26 28 30
Kick: X  .  .  .  X  .  .  .  X  .  .  .  X  .  .  .
Snar: .  .  X  .  .  .  X  .  .  .  X  .  .  .  X  .
Hhat: X  .  X  .  X  .  X  .  X  .  X  .  X  .  X  .
```

### `"glitch"` → Glitch Template
```
Step: 0  2  4  6  8 10 12 14 16 18 20 22 24 26 28 30
Kick: X  .  .  X  .  .  .  X  .  .  .  .  X  .  .  .
Snar: .  .  X  .  .  X  .  .  .  X  .  X  .  X  .  .
Hhat: X  X  X  .  X  X  X  .  X  X  X  .  X  X  X  .
Perc: .  X  .  X  .  X  .  X  .  X  .  X  .  X  .  X
      ↑  ↑  ↑  ↑  Dense, chaotic placement
```

---

## Code Structure

### New Files:
```
src/core/
├── PatternGenerator.hpp  (Interface)
├── PatternGenerator.cpp  (7 templates, generation logic)
└── PatternSequencer.cpp  (Updated to use generator)
```

### Modified Files:
```
config/config.json        (Added "category" to each sample)
src/main.cpp             (Build category map, pass to sequencer)
CMakeLists.txt           (Added PatternGenerator.cpp)
README.md                (Updated documentation)
```

---

## Musical Intelligence

### Beat Placement
- **Kicks** on downbeats (0, 8, 16, 24) or syncopated (0, 6, 16, 22)
- **Snares** on backbeat (4, 12, 20, 28) or broken (4, 10, 14, 20, 26, 30)
- **Hihats** follow groove density patterns (0.8, 0.6, 0.8, 0.6...)

### Density Control
Each template has `percDensity` (0.0-1.0):
- **Minimal**: 0.2 (very sparse)
- **Four-on-Floor**: 0.3 (clean)
- **Breakbeat**: 0.5 (medium)
- **Glitch**: 0.8 (dense chaos)

### Accent Positions
Templates define specific steps to emphasize:
```cpp
accentPositions: {0, 4, 10, 16, 20, 26}
```
These get higher probability of percussion hits.

### Amen Breaks
When `useBreaks = true`:
- Rapid snare/tom fills in steps 24-31
- 60% probability per step
- Alternates between snares (70%) and toms (30%)
- Creates classic breakcore drum break feel

---

## Benefits

✅ **Musically coherent** - Patterns actually groove  
✅ **Deterministic** - Same seed = same pattern (shareable!)  
✅ **Breakcore authentic** - Amen breaks, glitch patterns, jungle rhythms  
✅ **Variety** - 7 templates × infinite seeds = endless patterns  
✅ **Smart layering** - Samples placed by function, not random  
✅ **Scalable** - Easy to add more templates or modify existing ones  

---

## Future Enhancements

### Potential Additions:
1. **Velocity/accent control** - Emphasize certain hits
2. **More templates** - Dubstep, trap, footwork, etc.
3. **Template blending** - Mix two templates based on seed
4. **Melody generation** - Extend to melodic elements
5. **Fill patterns** - Every 4/8/16 bars trigger variations
6. **User templates** - Let users define custom templates
7. **Live variation** - Slight randomization per loop

---

## Testing

Try these seeds to explore different templates:

- `"breakcore"` - Breakbeat style
- `"glitch"` - Chaotic glitch
- `"minimal"` - Sparse groove  
- `"jungle"` - Fast DnB
- `"808 909"` - Techno steady
- `"drum roll"` - Build-up
- `"halftime"` - Slower feel

**Same seed always produces same pattern!** 🎵

---

## Technical Notes

### Deterministic RNG
Uses `std::mt19937` seeded with hashed string:
```cpp
uint32_t seed = hashString("breakcore");
std::mt19937 rng(seed);
// Same seed → same sequence of random numbers
```

### Hash Function
Simple but effective DJB2-style hash:
```cpp
uint32_t hash = 5381;
for (char c : str) {
    hash = ((hash << 5) + hash) + c;
}
```

### Template Data Structure
```cpp
struct PatternTemplate {
    std::string name;
    std::vector<int> kickPositions;
    std::vector<int> snarePositions;
    std::vector<float> hihatDensity;  // Per-step probability
    std::vector<int> accentPositions;
    float percDensity;
    float fillProbability;
    bool useBreaks;
};
```

---

**Now your ASCII strings generate actual breakcore!** 🔥

