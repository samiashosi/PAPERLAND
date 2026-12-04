# PAPERLAND - Chapters 1 & 2

## Build
**Windows (MinGW / MSYS2):** double-click `build.bat`, or run  
`g++ -std=c++11 -O2 -Iinclude src\core\*.cpp src\shared\*.cpp src\chapters\chapter1\*.cpp src\chapters\chapter2\*.cpp -o PAPERLAND.exe -lfreeglut -lopengl32 -lglu32`  
**Linux:** `make` (needs freeglut: `sudo apt install freeglut3-dev`)

> The old `g++ src\*.cpp` command no longer works: sources are now in sub-folders
> and headers are found through `-Iinclude`.
> `backup/` holds your old `animation_backup.cpp` on purpose; do not compile it.

## Folder structure
```
include/ and src/ mirror each other
  core/                 main.cpp, menu, game.cpp (chapter registry + routing), chapter.h (interface)
  shared/               used by every chapter: paper toolkit, particles, audio, book animation
  chapters/chapter1/    The Enchanted Forest - everything specific to Chapter 1
  chapters/chapter2/    The Paper Village - everything specific to Chapter 2
  chapters/chapter3-4/  empty, ready for the next chapters
```
Chapter 1 is reached only through `chapters/chapter1/chapter1.h`
(`startChapter1, updateChapter1, drawChapter1, handleChapter1Mouse / MouseMove /
Keyboard / SpecialKey, isChapter1Complete`). Chapter 1 does not include anything
from other chapters; `main.cpp` and the book only talk to `core/game`.

**Adding a chapter (as Chapter 2 was added):** create `src/chapters/chapterN/` + `include/chapters/chapter2/`,
expose `const Chapter& chapterN()` (copy the table at the end of `chapter1.cpp`),
register it in `game::init()` (`src/core/game.cpp`), and add its folder to `build.bat`.
The Makefile picks new folders up automatically.

## Visual polish pass (storyline unchanged)
Presentation only; story, characters, discoveries, puzzles and object positions are the same.
* **Flowers** - daisy / sunflower / bluebell / fantasy variants, layered petals, centres, stems, leaves, contact shadow, individual sway, hover swell and a click wiggle (`forest_objects.cpp`).
* **Trees and ground** - pines with scalloped tiers and facets, oaks with layered canopies, leaf-clump sway, varied grass tufts with travelling wind, a darker front ground layer.
* **Butterflies** - four-wing shape, antennae, smooth flight paths, lean and hover. Clicking a flower excites them *cumulatively* (speed and flap rate rise, drifting toward the flower, capped at `EXCITE_MAX`, easing back over a few seconds).
* **Birds / fox / rabbit / deer** - two-joint wing flap, per-bird flight variation; breathing, smooth ear flicks, head and tail movement.
* **Interaction** - soft hover halo, "found it" rings, flying-icon trail, counter flash, smoother toasts, eased back-button hover, clearer hint rings.
* **Environment** - 3-stop sky and sunlight wash, softer drifting clouds, layered waterfall + spray, river reflection, pond ripples and sparkles.
* **Particles** - eased fade-in/out, pooled storage.
* **Story** - dialogue panel layering (text and timing unchanged).

## Controls
| Key / input | Action |
|---|---|
| Mouse click | Interact with creatures, objects, hidden treasures |
| SPACE | Pause / resume |
| H | Hint rings on undiscovered treasures |
| S | Skip the unfolding / skip the story |
| ENTER or N | Start the story now / next dialogue |
| T | Replay the story (after the forest is ready) |
| R | Restart Chapter 1 |
| M | Mute / unmute sound |
| ESC | Back to menu, Q = quit |
| LEFT / RIGHT arrows | Chapter navigation messages (Ch. 2-3 not built yet); RIGHT = next dialogue in the story |

## Flow
1. **Book opens** - the cover flips over the spine.
2. **Unfolding (7 stages, ~12 s)** - landscape, trees, water, village, inhabitants, magic, alive.
3. **Exploration** - click everything, find 5 hidden treasures (counter top-right).
   The story starts when all 5 are found (after a short message) or after 55 s,
   or when you press ENTER.
4. **Cinematic** - page dims, magic particles, "Once upon a time", then 5 illustrated
   scenes with camera movement and typewriter dialogue (auto-advances; click / ENTER to speed up).
5. **After the story** - forest restored, clicks re-enabled, BACK TO BOOK pulses and closes the book.

## Modules
| File | Responsibility |
|---|---|
| `core/main.cpp` | window, GLUT callbacks, single 16 ms frame timer |
| `core/menu.cpp` | your original menu |
| `core/game.cpp` | chapter registry; routes input / update / draw to the active chapter |
| `shared/book_animation.cpp` | open book: cover flip, pages, closing (chapter-agnostic) |
| `shared/paper.cpp` | paper-cut toolkit (shapes + offset shadows, easing, text, time) |
| `shared/particles.cpp` | particle pool (sparkles, motes, leaves, drops, mist, coins) |
| `shared/audio.cpp` | synthesized sound effects + lullaby (Windows waveOut; silent elsewhere) |
| `chapters/chapter1/chapter1.cpp` | Chapter 1 director: 7-stage timeline, phases, input |
| `.../forest_environment.cpp` | sky, sun, clouds, mountains, hills, ground (+ init/update) |
| `.../forest_trees.cpp` | trees: unfold, click, hover |
| `.../forest_water.cpp` | waterfall, river, bridge, pond, path stones |
| `.../forest_characters.cpp` | Flick the fox, Pip the rabbit, the deer, butterflies, birds |
| `.../forest_objects.cpp` | mushroom houses, Ancient Tree, chest, flowers, mushrooms, discovery icons |
| `.../forest_effects.cpp` | fireflies, ripples, falling leaves, waterfall spray |
| `.../forest_interactions.cpp` | click dispatch, 5 discoveries, messages, hover, HUD, back button |
| `.../forest_story.cpp` | cinematic: transition, 5 scenes, camera, dialogue |
| `.../forest_layout.h` | Chapter 1 coordinates and constants |

Camera design: **Option A** - fixed book view while exploring, camera movement (pan/zoom) only
inside the cinematic.

## Notes
* Sound needs no files. It is generated at start-up and plays on Windows only.
  `winmm.dll` is loaded at run time, so no extra linker flag is required.
* The window can be resized; the scene scales with it.


---
# Chapter 2 - The Paper Village: "The Mystery of the Missing Clock"

Chapter 1 is untouched (pixel-identical frames verified). Chapter 2 is reached from START > CHAPTERS.
**START** plays Chapter 1 and, once it is finished, asks whether to continue to Chapter 2 (CHAPTERS still lets you pick either chapter directly).
Finishing Chapter 2 unlocks the Chapter 3 button on the chapter screen. With START, Chapter 2 also offers to continue to Chapter 3.

## Files (`src/chapters/chapter2/`, headers in `include/chapters/chapter2/`)
| File | Role |
|---|---|
| chapter2.cpp | Director: phase machine (Arrival, Clock introduction, Exploration, Puzzle, Clock repair, Restoration, Complete), input, draw order, restoration timeline |
| village_layout.h | Positions and constants |
| village_state | One struct holding all Chapter 2 state (gears, solved puzzles, eased world scalars) |
| village_environment | Sky, hills, river, bridge, paths, trees, foreground, frame |
| village_objects | Clock tower, windmill, marketplace, fountain, houses, gear art |
| village_characters | Flick and Pip (shared art with Chapter 1), Tock, Professor Owl, villagers, birds |
| village_effects | Sparkles, gold dust, confetti (shared particle pool) |
| village_puzzles | Windmill, market, fountain and clock puzzles |
| village_story | Approved dialogue (Scenes 1-4), typewriter, portraits |
| village_interactions | HUD, gear counter, toast, reward-gear flight, Back to Book, completion panel |

Shared additions: `shared/character_art` (Flick and Pip drawn for both chapters), new audio effects, `Chapter::escape` hook, `game::chapterCompleted`.

## Storybook flow
Six scenes: A Village Beyond the Forest, The Mystery of the Missing Clock, A Warning from Professor Owl, the three gear pages (windmill, marketplace, fountain), the clock tower's final secret, and the village coming alive. Narrator passages and the original dialogue appear as typewriter pages; a page turn separates the scenes, and each gear's puzzle opens as its own page with its narration. The HUD is minimal (gear counter, hover tag, Back to Book).

## Interactive scenery
Click flowers (petals, butterflies get excited), trees and bushes (shake, leaves), birds (startle and hop), clouds (pushed along), the sun, lamps, the signpost, houses, the river (ripples), grass, butterflies and every villager.

## Puzzles
* **Windmill (Golden Gear):** click each sail to turn its pitch until it lines up with its golden guide.
* **Market (Silver Gear):** click the fruit in the order shown on the card; a wrong fruit empties the basket and restarts the order (the order changes on every retry).
* **Fountain (Crystal Gear):** turn the stone tiles so the water runs from the tap to the fountain.
* **Clock:** pick a gear in the tray, then click its slot (shape matches the gear). A wrong slot refuses the gear.
Closing a puzzle unfinished loses nothing (clock placements are kept); a solved puzzle never gives a second gear.

## Controls
Mouse click / hover | **Space or Enter** next dialogue | **P** pause | **R** replay open puzzle / current scene (Replay on the completion panel) | **M** sound | **Esc** closes a puzzle, then returns to the menu | **Left / Right** Flick walks.


# Chapter 3 - The Magical Castle: "The Castle That Lost Its Story"

Chapters 1 and 2 are unchanged (Chapter 1 frames pixel-identical, Chapter 2 script passes). Core changes are limited to registering the chapter,
the Chapter 3 menu button (unlocked by finishing Chapter 2) and a "continue to next chapter?" prompt shared by Chapters 1 and 2.

**Phases:** CASTLE_UNFOLDING > CASTLE_EXTERIOR > HALL_OF_IMPOSSIBLE_THINGS > LIBRARY_OF_LOST_MEMORIES > UPSIDE_DOWN_TOWER > FINAL_PAGE >
DRAGON_REVELATION > CASTLE_TRANSFORMATION > CHAPTER_COMPLETED > PAPERLAND_CLOSING. The four rooms can be revisited at any time (page-turn
transition); puzzle progress is kept.

**Play:**
1. Exterior - ring the bell by the moat to lower the drawbridge (ring it 4 times fast: a tiny bird pops out; click tower windows: eyes appear), click the gate.
2. Hall - Puzzle 1: answer the portrait's riddle (flower). Collect Story Fragment 1; the new door leads on.
3. Library - click the 3 glowing floating books for clues, then the reading table: Puzzle 2, order the three story pages. Watch the memory, collect Fragment 2, take the spiral stairs.
4. Tower - Puzzle 3: turn the 3 gears onto their golden marks, turn both mirrors to guide the light into the orb, stop the pendulum in the green zone, click the mechanism. Collect Fragment 3; the fragments combine into a page with a blank ending.
5. Final page - the dragon is confronted, the truth is revealed, touch Courage (heart), Friendship (flower), Wisdom (key) in order. The castle remembers its story, the dragon smiles, the castle folds into a pop-up page, a small star appears, the book closes: "PAPERLAND - The End... or is it?".

**Help:** "? HINT" button (or H) gives escalating hints; an idle nudge appears after a while. Many hidden interactions (chair, portraits, fireplace, mirrors, floating and dusty books, mouse hole, sliding shelf, tower pendulum, gears and mirrors) add banter without touching the main story.
**Skip Story:** every chapter has a SKIP STORY button (Chapter 2 and 3: pill above the dialogue page, or the S key). In Chapter 3 it keeps every scripted event, so puzzles and rooms work exactly as if the lines had been read, and it skips straight-following scenes too. There is no hint button on the final stage.

**Ending page:** after the book's last scene the page turns into a storybook finale - Flick, Pip, Tock, Ember the Friendly Dragon and Professor Owl celebrate together on the grass (jumping, waving, cheering, speech bubbles). Click anyone, the tiny star, CHEER! (or Space), then CLOSE THE BOOK when you are ready.

Keys: Space/Enter or click = next line, S = skip story, P = pause, M = mute, R = restart the chapter, Esc = close puzzle / menu.

| Module (src/chapters/chapter3) | Role |
|---|---|
| chapter3 | Director: phase machine, rooms, camera, events, finale, `Chapter` table |
| castle_state / castle_layout | State struct, coordinates, clickable object ids |
| castle_environment | Exterior scenery and the final terrace |
| castle_objects | Castle (leaning/floating towers), bell, bird, drawbridge, fragment/page/symbol props |
| castle_rooms | Hall, Library, Tower, memory scene, all hidden interactions |
| castle_puzzles | The three puzzles and the final symbol sequence, hints |
| castle_characters | Flick, Pip, Tock (shared art) and the Mysterious Dragon |
| castle_effects | Stars, particles, swirls, dust, flames, light overlay |
| castle_dialogue / castle_story | All lines (story scenes + banter) and the dialogue panel |
| castle_interactions | Hover tag, hint pill, toast, hint button, fragment counter, Back button, ending card |
