# Croissant - Mini-Notation Music Player

A Flipper Zero application for procedural music generation using Strudel/TidalCycles-inspired mini-notation.

## Project Status

**Current Phase:** Implementation Complete
**Last Updated:** 2026-02-05

## Architecture

### Components

```
┌─────────────────────────────────────────────────────┐
│                    Croissant App                     │
├─────────────────┬─────────────────┬─────────────────┤
│  Scene: Player  │  Scene: Editor  │  File Browser   │
├─────────────────┴─────────────────┴─────────────────┤
│                   Pattern Engine                     │
│         (parsing, evaluation, note generation)       │
├─────────────────────────────────────────────────────┤
│                   music_worker                       │
│              (speaker output, timing)                │
└─────────────────────────────────────────────────────┘
```

**Pattern Engine** - Runs independently of UI, loops continuously, supports hot-reload
**Scene: Player** - Displays pattern, note visualization, volume/tempo controls
**Scene: Editor** - Cursor-based editing with navigation bar palette

### Scene Flow

```
File Browser → Player ←→ Editor
                 ↓
               Exit
```

Playback continues when switching between Player and Editor.

---

## Mini-Notation Syntax (Strudel Subset)

| Feature | Syntax | Example | Description |
|---------|--------|---------|-------------|
| Notes | `c d e f g a b` | `c3 e3 g3` | Basic notes |
| Octave | number suffix | `c4` | Octave 4 (middle C = c4) |
| Sharp | `s` suffix | `cs3` | C# in octave 3 |
| Flat | `f` suffix | `bf4` | Bb in octave 4 |
| Rest | `~` | `c3 ~ e3 ~` | Silence |
| Sequence | space-separated | `c3 e3 g3` | Play in order |
| Grouping | `[ ]` | `[c4 e4] g4` | Subdivide time |
| Repeat | `*n` | `c4*4` | Repeat n times |
| Subdivide | `!n` | `c4!2` | Play n times faster |

### Examples

```
c4 e4 g4             # Simple C major arpeggio
[c4 e4] g4           # First two notes share half the time
c4*4                 # C repeated 4 times
[c4 e4 g4]*2 c5      # Arpeggio twice, then high C
c4 ~ e4 ~            # Notes with rests between
```

---

## File Format (.txt)

Plain text, human-editable:

```
Filetype: Croissant Pattern
Version: 1
BPM: 120
---
[c4 e4 g4]*2 [d4 fs4 a4]*2
```

- `---` separates metadata from pattern
- Newlines in pattern treated as spaces
- Comments start with `#`

---

## Data Structures

### Pattern Node (Parsed Tree)

```c
typedef enum {
    PatternNodeType_Note,      // Single note (c4, ds3, ~)
    PatternNodeType_Sequence,  // Space-separated children
    PatternNodeType_Group,     // [ ] bracketed group
    PatternNodeType_Repeat,    // *n modifier
    PatternNodeType_Subdivide, // !n modifier
} PatternNodeType;

typedef struct PatternNode {
    PatternNodeType type;
    union {
        struct {
            int8_t semitone;    // 0-127, or -1 for rest
        } note;
        struct {
            struct PatternNode** children;
            size_t count;
        } sequence;
        struct {
            struct PatternNode* child;
            uint8_t times;      // repeat/subdivide count
        } modifier;
    };
} PatternNode;
```

### Parse Result

```c
typedef struct {
    PatternNode* root;       // NULL if parse failed
    bool success;
    size_t error_pos;        // Character position of error
    const char* error_msg;   // Human-readable message
} ParseResult;
```

### Timed Event (Evaluation Output)

```c
typedef struct {
    uint32_t start_ms;    // When to start (relative to cycle)
    uint32_t duration_ms; // How long to play
    int8_t semitone;      // Note to play (-1 = rest)
} PatternEvent;
```

### Pattern Engine State

```c
typedef struct {
    PatternNode* root;           // Parsed pattern tree
    FuriString* source;          // Original pattern string
    uint16_t bpm;                // Beats per minute
    uint32_t cycle_ms;           // Cycle duration in ms
    bool dirty;                  // Needs re-parse
    bool running;                // Playback active
    FuriThread* thread;          // Playback thread
    MusicWorker* worker;         // Audio output

    // Error state
    bool has_error;
    size_t error_pos;
    char error_msg[64];
} PatternEngine;
```

---

## Error Handling

### Parser Design

- Parser validates as it goes, never crashes
- Returns `ParseResult` with error details on failure
- Unknown notes, unmatched brackets, invalid modifiers all produce clear errors

### Graceful Degradation

When hot-reload parse fails:
1. Keep **old valid pattern** running
2. Set `has_error` flag on engine
3. Display error in Player scene
4. User fixes file, next reload clears error

### Editor Protection

- Validates pattern before saving
- Invalid patterns show error inline, don't save
- User can navigate and fix before leaving

---

## UI Design

### Player Scene

```
┌────────────────────────────────────────┐
│ ♪ Croissant            BPM:120   ▁▃▅▇ │
├────────────────────────────────────────┤
│                                        │
│  [c4 e4 g4]*2 [d4 fs4 a4]*2           │
│       ▲                                │
│                                        │
├────────────────────────────────────────┤
│  ┌──┐ ┌──┐ ┌──┐ ┌──┐ ┌──┐ ┌──┐ ┌──┐  │
│  │C4│ │E4│ │G4│ │C4│ │E4│ │G4│ │D4│  │
│  └──┘ └──┘ └──┘ └──┘ └──┘ └──┘ └──┘  │
│  ────────────●─────────────────────── │
└────────────────────────────────────────┘
```

**Controls:**
- Up/Down: Volume
- Left/Right: BPM (±5)
- OK: Open Editor
- Back: Exit to file browser

### Editor Scene

```
┌────────────────────────────────────────┐
│ Edit                          ▁▃▅▇    │
├────────────────────────────────────────┤
│                                        │
│  [c4 e4 g4]*2 [d4 fs4 a4]*2           │
│         ▲                              │
│        ┌─┐                             │
│        │g4│                            │
│        └─┘                             │
├────────────────────────────────────────┤
│  ◀ Notes ▶                             │
│   c  d  e  f [g] a  b  ~              │
└────────────────────────────────────────┘
```

**Palette Categories:**

| Category | Options |
|----------|---------|
| Notes | `c d e f g a b ~` |
| Octave | `1 2 3 4 5 6 7` |
| Accidental | `(none) s f` |
| Modify | `*2 *3 *4 !2 !3 !4` |
| Structure | `[ ] space delete` |

**Controls:**
- Left/Right: Move cursor in pattern
- Up/Down: Scroll palette options
- Long-press Left/Right: Switch palette category
- OK: Insert selected item at cursor
- Back: Return to Player (auto-saves if valid)

---

## Hot-Reload Mechanism

```c
typedef struct {
    PatternEngine* engine;
    uint32_t file_mtime;         // Last modification time
    uint32_t last_check_tick;    // When we last checked
} PlayerScene;
```

Every ~500ms, Player compares file modification time:
1. If changed, re-read file from storage
2. Update `engine->source`, set `engine->dirty = true`
3. Engine re-parses at next cycle boundary

---

## Semitone Mapping

```
C=0, C#=1, D=2, D#=3, E=4, F=5, F#=6, G=7, G#=8, A=9, A#=10, B=11
Absolute semitone = (octave * 12) + note_semitone
Middle C (c4) = 48
```

---

## Dependencies

- `music_worker` library (from firmware)
- `gui` service
- `storage` service
- `dialogs` service

---

## File Structure

```
applications_user/croissant/
├── application.fam              # App manifest
├── croissant_app.c              # Main app entry, scene management
├── croissant_app.h              # Shared types and app state
├── pattern_parser.c             # Mini-notation parser
├── pattern_parser.h
├── pattern_engine.c             # Playback engine thread
├── pattern_engine.h
├── croi_file.c                  # Pattern file format handler
├── croi_file.h
├── views/
│   ├── player_view.c            # Player view (visualization, controls)
│   ├── player_view.h
│   ├── editor_view.c            # Editor view (palette navigation)
│   └── editor_view.h
├── scenes/
│   ├── croissant_scene.h        # Scene includes
│   ├── croissant_scene_config.h # Scene enumeration
│   ├── croissant_scenes.c       # Scene handlers table
│   ├── croissant_scene_start.c  # File browser scene
│   ├── croissant_scene_player.c # Player scene
│   └── croissant_scene_editor.c # Editor scene
├── icons/
│   └── croissant_icon_10px.png  # App icon
├── assets/
│   ├── Hedwigs_Theme.fmf        # Legacy FMF format example
│   └── example.txt              # Example pattern file
└── CROISSANT.md                 # This documentation
```

---

## Usage

### Getting Started

1. Launch **Croissant** from the Media category in Applications
2. Use the file browser to select a pattern file (`.txt`)
3. The Player scene will begin playback automatically

### Player Controls

| Button | Action |
|--------|--------|
| Up/Down | Adjust volume |
| Left/Right | Adjust BPM (+/- 5) |
| OK | Open Editor |
| Back | Return to file browser |

### Editor Controls

| Button | Action |
|--------|--------|
| Left/Right | Move cursor in pattern |
| Up/Down | Navigate palette options |
| Long-press Left/Right | Switch palette category |
| OK | Insert/apply selected item |
| Back | Save and return to Player |

### Palette Categories

- **Notes**: c d e f g a b ~ (rest)
- **Octave**: 1-7 (set note octave)
- **Accidental**: natural, sharp (s), flat (f)
- **Modify**: *2 *3 *4 (repeat), !2 !3 !4 (subdivide)
- **Structure**: [ ] (grouping), space, delete

### Creating Pattern Files

Pattern files use the `.txt` extension with this format:

```
Filetype: Croissant Pattern
Version: 1
BPM: 120
---
[c4 e4 g4]*2 [d4 fs4 a4]*2
```

Place pattern files in `/ext/apps_data/croissant/` on your SD card.

### Hot-Reload

Edit pattern files externally while the Player is running. Changes are detected automatically and applied at the next cycle boundary.

---

## Work Log

### 2026-02-05: Implementation Complete

**Completed:**
- All 10 implementation tasks completed
- Deleted legacy single-file implementation (croissant.c)
- Final documentation update

**Features Implemented:**
- Pattern parser with full mini-notation support (notes, octaves, sharps/flats, rests, grouping, repeat, subdivide)
- Pattern engine with background playback thread
- Player view with note visualization and progress bar
- Editor view with palette-based navigation
- Volume and BPM controls
- Hot-reload for external file changes
- Pattern file format support (.txt)

### 2026-02-04: Design Complete

**Completed:**
- Established three-component architecture (Pattern Engine, Player, Editor)
- Defined Strudel mini-notation subset (notes, octaves, sharps/flats, rests, grouping, repeat, subdivide)
- Designed data structures (PatternNode tree, ParseResult, PatternEvent, PatternEngine)
- Designed error handling (graceful degradation, editor validation)
- Designed Player scene UI (pattern display, note timeline, progress bar)
- Designed Editor scene UI (cursor editing, palette navigation bar)
- Defined pattern file format (.txt)
- Defined hot-reload mechanism
