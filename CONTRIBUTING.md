# Contributing to AI-games

Contributions are welcome: new games and algorithms, reproducible experiments,
regression cases, translations, documentation, and bug fixes. Use English for
code comments, documentation, issues, and pull requests. The interface supports
English, Portuguese, Spanish, and Italian.

## Development

See [the README](README.md) for dependencies and build commands. From the root:

```sh
make MESON_ARGS=-Dwerror=true
make test
make test-ollama MESON_ARGS=-Dwerror=true
python3 scripts/test-ollama-harness-eval.py
python3 scripts/test-tournament.py
python3 scripts/test-pentalpha-runner.py
python3 scripts/test-heptalpha-runner.py
python3 scripts/test-peg-solitaire-runner.py
python3 scripts/test-pentalpha-crossed-circle-runner.py
python3 scripts/test-reversi-tournament.py
python3 scripts/test-hex-tournament.py
python3 scripts/test-tavli-tournament.py
python3 scripts/test-sokoban-runner.py
python3 scripts/test-go-tournament.py
python3 scripts/test-pentago-tournament.py
python3 scripts/test-gomoku-tournament.py
python3 scripts/test-senet-tournament.py
python3 scripts/test-coriovalli-tournament.py
python3 scripts/test-morris-tournament.py
python3 scripts/test-alquerque-tournament.py
python3 scripts/test-checkers-tournament.py
python3 scripts/test-fox-geese-tournament.py
python3 scripts/generate-pentalpha-crossed-circle-board.py --check
python3 scripts/generate-heptalpha-board.py --check
python3 scripts/test-audit-history.py
python3 scripts/audit-history.py
make test-ui MESON_ARGS=-Dwerror=true
```

GUI tests need a display. On a Linux machine with Xvfb, xauth, and D-Bus:

```sh
GDK_BACKEND=x11 GSK_RENDERER=cairo GTK_A11Y=none xvfb-run -a dbus-run-session -- make test-ui MESON_ARGS=-Dwerror=true
```

Ollama protocol tests use a mock service; no model download is required. Local
HTTP tests may skip when socket creation is blocked. Check the test log for
skips before claiming full validation. CI runs all twenty-one apps and the GUI tests on
Ubuntu with a virtual display.

## Games and algorithms

Pentalpha and Heptalpha use `src/search.*` for single-player maximizing search
and dedicated `puzzle-runner` executables. Heptalpha uses 64-bit move masks and
checked-in generated curve/topology data. Their READMEs document their controllers
and animation. Use `scripts/generate-heptalpha-board.py --check` to detect artwork
or topology drift; normal builds do not regenerate these assets.

Each game's directory contains its rules and scoring (`src/game.*`), Minimax
search (`src/minimax.*`), Ollama integration (`src/ollama.*`), GTK interface
(`src/main.c`), catalogs, and tests. Shared experiment and screenshot drivers
live in `tools/` and are compiled against each game's engine/interface.

For a new game, add its directory to the root Makefile and CI checks. Document
board representation, legal moves, termination, controls, evaluation weights,
and search limits. Keep engine tests usable with `-Dapp=false`; graphical
and network dependencies belong behind the application option. Add tests for
rules, illegal input, scoring priorities, and terminal positions.

For a new algorithm, preserve the distinction between its own decisions and
external tactical assistance. Extend controller configuration, cancellation,
history, and tests. Use copied game state for background work and discard
results from canceled or superseded turns. Document randomness and limitations.

Use the [experiment guide](docs/experiments.md) to compare changes. Include
seeds, exact board or opening, player order, depths, code revision, and results.
Check both colors and mirrored positions where appropriate. A selected sample
is not a general win rate or a proof of perfect play.

## Translations

Update `src/i18n-catalog.inc` in all applications. Columns are English, Portuguese,
Spanish, and Italian; preserve printf placeholders and their order. Keep the
shared catalog/helper copies synchronized. Add GUI labels through the existing
translation bindings so they change without resetting a game. `make test`
checks catalogs, locales, preferences, and concurrent translation reads.

## Reporting and reviewing changes

Report the game, OS/library versions, revision, controller/model configuration,
steps to reproduce, and expected/actual behavior. Include a minimal board or
move sequence when possible. Sanitize logs first: they include complete model
communication. See [logging guidance](docs/logging.md).

Keep pull requests focused. Explain the behavior change, relevant tradeoffs,
and checks performed, including skipped checks. Add a regression test for a
rule, search, protocol, or lifecycle bug. Do not commit local histories, logs,
credentials, generated builds, or raw experiment exports. Screenshot images
intended for documentation should come from the actual application.

All contributions are provided under the repository's GPL-3.0-or-later license.
Use `SPDX-License-Identifier: GPL-3.0-or-later` on new project source files.
Avoid introducing code or assets without compatible licensing and attribution.

Peg Solitaire uses `src/search.*` for bounded Backtracking and A* plans. Its tests independently enumerate triangular positions, replay CSV jumps, and verify search limits, certification, cancellation, and atomic animation. Keep all translation catalogs synchronized.

Pentalfa Cruzado Circulado uses explicit lists for its 120 movements and 64-bit occupancy for 36 points. Its Search uses bounded iterative deepening and a symmetry-aware sparse cache. Only complete root iterations may be used for decisions or Ollama assistance. Keep the topology, SVG, and animation geometry synchronized with the board generator.

Crossed Circle graph/algebra variations live separately from the legacy `search.c` and Ollama assistance. Its legal entry–destination graph has two components: target 35 is experimental and 34 is provably optimal. Keep board results separate from proof metadata. Tests compare the graph bound against exhaustive subsets, Gauss–Jordan rank against connectivity, symmetry-search values against baseline, and legacy CSV outputs against pre-variation digests.

Reversi uses `src/search.*` for bounded iterative alpha-beta Minimax and UCT Monte Carlo tree search. Its bitboard rules are checked against independent coordinate-based capture and pass logic. Keep forced passes distinct from placements, preserve atomic flip animations, and record both winners and draws.

Hex uses fixed-stride seven-bitboard rows, six-neighbor connectivity, and an optional pie-rule action (bit 63). Swap reflects and recolors the opening to keep controller colors fixed. Compare connection distances against independent replay; preserve no-draw termination, atomic placements/swap, bounded search, and stale-response cancellation.

Tavli uses dynamic complete-turn enumeration and legal prefixes, not fixed move masks. Keep variant-specific rules, dice quotas, cube actor versus active player, and match transitions in the engine. Real dice must remain isolated from search RNGs. Its independent Python replay engine validates exported sessions; Expectiminimax is checked against 36 ordered rolls. Preserve draft undo without rerolls, atomic animations, and complete-decision retention under limits.

Pentago uses explicit compound placement/rotation moves (up to 288 legal actions),
not a 64-bit action mask. Immediate placement wins skip rotation; after rotation
check both colors, including simultaneous-line draws. Keep plain Minimax and
alpha-beta evaluation, move order, root windows, and seeded tie-breaking equal.
Independent replay checks complete turns. Preserve atomic animation, provisional
human placement, and fixed scrolling text panels that keep board size stable.

Use `tools/ui-panels.h` for board-adjacent message and rules panels; keep the
outer panel visible when its contents are empty or hidden. GUI tests use
`tools/test-ui-panels.h` to verify board position and size through text overflow,
scrolling, and message visibility changes in each application.

Ollama clients expose an optional observer on each decision's `GCancellable`
through `tools/ollama-events.h`. Attach it before starting the worker. Capture
must not mutate payloads or logging, change model decisions, or add network
requests. `tools/ollama-view.c` copies events to a main-context idle queue, owns
no borrowed app-state pointers, and discards stale generations on reset/undo.
Hex builds the shared extraction and viewer/clipboard/contrast tests; every
app's mock HTTP lifecycle test verifies that its actual transcript receives text.

Go-Moku uses a 225-point cell array and one-coordinate moves, with freestyle
five-or-more wins and no forbidden moves. Plain Minimax and alpha-beta explore
all empty intersections using identical evaluation and full root windows. The
engine tests include an independent game replay and exhaustive search reference;
`test-gomoku-tournament.py` independently checks exported CSV games.

The optional reasoning harness uses shared orchestration with each game's own
prompt, schema, transport and validator. Keep the direct path unchanged when it
is off, and normalize harness+assistance to pure mode before generating choices.
All stages share one deadline/token; Tavli also shares it across assembled turn
decisions. Extend the mock adapter tests and public evaluation fixtures when
changing decision formats. See [the harness guide](docs/ollama-harness.md).

Royal Game of Ur uses private route squares 1–4 and 13–14, shared squares
5–12, reserve 0, and exact exit 15. Roll and move are separate engine actions;
forced pass is explicit. Expectiminimax weights dice sums 1:4:6:4:1 and preserves
bonus turns. Keep real dice separate from controller randomness and check
exported games with `python3 scripts/test-ur-tournament.py`.

Senet implements a documented modern teaching reconstruction on a 30-house
track. Preserve neighbor protection across row bends, exchanges, mandatory
stop 26, water relocation, final-house exact exits, forced passes and stick
probabilities 4:6:4:1:1. `scripts/test-senet-tournament.py` independently replays
exported games. Tests and GUI must distinguish this ruleset from other reconstructions.

Ludus Coriovalli uses the Ludii candidate graph with joined diagonals and no
extensions (stable vertices A–J). Player identity differs from dog/hare role;
round 2 exchanges roles while preserving controller identity. Keep immobilization
of both hares, survival scores, capped rounds, and forced dog passes distinct.
Minimax and alpha-beta retain only complete iterative search depths within the
node budget; independent replay checks both seats and search algorithms.

Nine Men’s Morris uses two 24-bit occupancy masks and compound placement/movement
plus capture actions. Keep reserves in material-loss checks, require exactly one
capture for a newly closed mill, and retain side-to-move-aware repetition history
in search copies. Flying starts only after placement finishes. Depth counts
complete turns. Preserve threefold/50-quiet-turn adjudication, draft capture
cancellation, complete-iteration search retention, and independent CSV replay.

Alquerque has two movement variants sharing compulsory captures and complete
multi-jump turns. Keep dynamic legal-turn lists, immediate victim removal,
directional home-rank restrictions, and threefold/50-quiet-turn adjudication in
the engine. Partial human chains use preview state; search, Ollama, history and
CSV use complete turns. `scripts/test-alquerque-tournament.py` independently
replays both variants, both seats and both search algorithms.

Checkers supports English and Brazilian draughts with complete-turn move lists.
Brazilian chains require global maximum captures, deferred removal of blocking
victims, and promotion only on the final square. Preserve kings, side to move,
and repetition context in search copies. The simplified automatic draws use
80/40 individual turns without capture or man movement, plus threefold repetition.
Run `python3 scripts/test-checkers-tournament.py
python3 scripts/test-fox-geese-tournament.py` for independent replay of both
variants, both seats and both search algorithms.

Fox and Geese uses a 33-point cross and 64-bit masks. Only the fox captures;
keep compulsory complete chains, geese direction by variant, the four-geese
threshold, trapping, and exact side-aware repetition keys in the engine.
The historical rules vary; the README specifies this implementation. Run
`scripts/test-fox-geese-tournament.py` for independent coordinate-based replay.
