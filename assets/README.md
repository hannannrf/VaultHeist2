# Assets

The game generates every picture and sound in code, so all of these folders can stay empty and
the game still runs. A file placed here replaces the generated version.

| Folder | Optional file | Replaces |
|---|---|---|
| `fonts/` | `display.ttf`, `body.ttf`, `mono.ttf`, `hand.ttf` | The Windows fonts Impact, Segoe UI Semibold, Courier New Bold and Segoe Print |
| `audio/sfx/` | `click.wav`, `step.wav`, `good.wav`, `wrong.wav`, `wipe.wav`, `star.wav`, `siren.wav`, `radio.wav`, `win.wav`, `bust.wav`, `type.wav` | The synthesized sound effects |
| `audio/music/` | `theme.ogg` | The generated noir jazz loop |
| `textures/`, `backgrounds/`, `characters/`, `cutscenes/`, `icons/` | (none) | Reserved. The halftone and grain textures, the parallax city, the silhouettes and the cutscene panels are drawn in code (`Game/ResourceManager.cpp`, `Backdrop.cpp`, `Art.cpp`, `Cutscene.cpp`). |
