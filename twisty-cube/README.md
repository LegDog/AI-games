# AI Games — Twisty Cube

Solve a 2×2×2 cube by making each face a single color. The initial camera
shows white on top, green in front and red on the right on a solved cube.
The controls stay relative to these original faces when you orbit.

## Play

From the repository root, run `make GAME=twisty-cube run`. The app uses
C11, Meson, GTK 4, libadwaita, GLib, libsoup 3 and JSON-GLib.

- Choose Beginner (3), Easy (5), Medium (10) or Hard (25), then Shuffle.
  Length counts random turns without consecutive repetitions of a face.
  Cancellations can make a long scramble easy. Optimal shows the exact
  remaining distance after the background table loads.
- Paste space-separated moves into the top field and press Apply to start
  from a specific scramble. Restart restores the original scramble.
  Select and copy the lower history field to export your moves.
- The two synchronized views show opposite sides. Drag a sticker in either view along a row or column. Drag the background to orbit.
  Camera restores the original view.
- Focus the cube and press R, L, U, D, F or B for the right, left, up,
  down, front or back face. Clockwise is viewed from outside that face.
  Hold Shift for an inverse turn (apostrophe). Use the 2 buttons for
  half turns. Each turn costs one move. Let each animation finish before
  starting the next turn.
- Hint displays one optimal move. Undo and Redo navigate committed moves.
  The clock starts on the first move and stops at completion. Pause cancels
  pending playback and leaves the puzzle clock running.
- Select a controller, then Step once or Begin for up to Limit moves.
  Speed changes animation playback. A green victory heading stays visible until you undo or start another puzzle.
  Solves append to twisty-cube-history.md in the working directory.
  Language preferences live in ~/.config/ai-games/twisty-cube.ini.

## Controllers

Random samples all 18 turns uniformly. Heuristic looks one move ahead,
charging one point per misplaced corner and one per incorrect twist after
normalization. Ties are random. Both controllers can cycle.

Optimal relabels the colors to solve the back-left-down corner. Permutations
of the other seven corners and six independent twists give 5040 × 729 states.
A reverse breadth-first search uses the nine R/U/F turns. Opposite turns
are equivalent up to cube rotation. The table covers all 3,674,160 states,
with maximum distance 11. Construction uses about 18 MiB including the
temporary queue. Each optimal step picks the first distance-decreasing turn.

Ollama uses the model entered beside the controller (default llama3.2)
and the local /api/generate endpoint on port 11434. It receives sticker
locations, history and legal notation. A failed request or invalid response
stops playback. Begin retries. No solver moves are supplied to the model.

## Experiments

From this directory run

```sh
make
build/puzzle-runner --controller=optimal --length=25 --seed=42 --runs=10
build/puzzle-runner --controller=heuristic --scramble="R U F2 L'" --limit=100
make test
make test-ollama
xvfb-run -a dbus-run-session -- make test-ui
```

The headless runner supports random, heuristic and optimal. Each run advances
the seed by one. CSV reports the scramble, initial distance, committed turns,
positions expanded (zero for Random), elapsed microseconds excluding table
construction, solved flag and replay sequence. A limit is a cutoff, not
evidence of impossibility. Engine-only builds use Meson -Dapp=false.
Code and original artwork are GPL-3.0-or-later.
