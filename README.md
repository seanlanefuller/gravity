# Text-Based Musical DSL Interpreter

A **text-based musical programming language** and interpreter in **C++** for Ubuntu command line.  
This tool allows you to write algorithmic music using a **simple, human-readable DSL**, with support for **multiple stacks, measures, loops, conditionals, pitch/duration arithmetic, chords, drums, and stacked notes**.  

It produces **playable MIDI** files and **ABC notation** output.  

---

## Features

- Multiple **stacks/voices** (e.g., melody, bass, drums).  
- **Measures as variables**: define and reuse measures dynamically.  
- **Pitch and duration arithmetic**: transpose notes, change octaves, scale durations.  
- **Chords**: major, minor, diminished, augmented, inversions.  
- **Stacked notes**: multiple notes per measure.  
- **Loops** (`for .. endfor`) and **nested loops**.  
- **Conditionals** (`if .. endif`) with stack queries.  
- **Drum support**: `kick`, `snare`, `hihat` on MIDI channel 10.  
- **Tempo and key changes** at any point.  
- Output: **ABC notation** (`song.abc`) and **MIDI file** (`song.mid`).  

---

## Getting Started

### 1. Compile the Interpreter

```bash
g++ -o musicInterpreter musicInterpreter.cpp
2. Create a Script
Create a text file song.txt with your musical DSL code. Example:

key C
tempo 100

stack melody
stack bass
stack drums

let motif = [C4 1/4 D4 1/4 E4 1/4 G4 1/4]
let bassPattern = [C2 1/2 G2 1/2]
let chordC = [C4 E4 G4]

measure 1
melody: motif
bass: bassPattern
drums: kick 1/4 snare 1/4 kick 1/4 snare 1/4
endmeasure
3. Run the Interpreter
./musicInterpreter
This will generate:

song.abc — readable ABC notation.

song.mid — playable MIDI file.

DSL Syntax
1. Stacks
Define stacks (voices) for notes or drums:

stack melody
stack bass
stack drums
2. Measures
Define a measure by number (can use variables):

measure 1
# notes here
endmeasure
Multiple measure statements with the same number add notes to the same measure.

3. Notes & Chords
Notes: C4 1/4 (note octave duration).

Chords: [C4 E4 G4] 1/4.

Drum notes: kick 1/4, snare 1/4, hihat 1/8.

Notes can be stacked within a measure:

melody: C4 1/4
melody: E4 1/4
4. Variables / Motifs
Define reusable sequences:

let motif = [C4 1/4 D4 1/4 E4 1/4 G4 1/4]
let chordC = [C4 E4 G4]
Can be used like:

melody: motif
melody: chordC upOctave
5. Loops
for i in 1..4
    melody: motif up i
endfor
Supports nested loops.

Loop variables can be used for transposition and other operations.

6. Conditionals
if bass.last_note == C2
    melody: chordC upOctave
endif
Can query last note of any stack.

Conditionals can include loops or variable arithmetic.

7. Pitch & Duration Operators
Pitch: up <steps>, down <steps>, upOctave, downOctave.

Duration: add <value>, subtract <value>, multiply <factor>, divide <factor>.

Example:

melody: motif up 2 multiply 1.5
8. Tempo & Key
Global tempo and key:

tempo 120
key C
Can change mid-song for dynamic sections.

Example Full Script
key C
tempo 100

stack melody
stack bass
stack drums

let motif = [C4 1/4 D4 1/4 E4 1/4 G4 1/4]
let bassPattern = [C2 1/2 G2 1/2]
let chordC = [C4 E4 G4]

measure 1
melody: motif
bass: bassPattern
drums: kick 1/4 snare 1/4 kick 1/4 snare 1/4
endmeasure
Output
ABC notation (song.abc) for human-readable music.

MIDI file (song.mid) playable on any software or hardware MIDI player.

Notes
All operations use note names, octaves, and counts (no frequencies or milliseconds).

Can define measures dynamically and add notes incrementally.

Supports algorithmic composition with loops, conditionals, and variable arithmetic.

License
This program is provided copyleft — feel free to use, modify, and share.
