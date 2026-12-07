# NOTICE

**btop-olivia** is a modified version (fork) of **btop++**.

- btop++: Copyright 2021 Aristocratos (jakob@qvantnet.com) and the btop++ contributors —
  <https://github.com/aristocratos/btop>
- btop-olivia modifications: Copyright 2026 the btop-olivia contributors —
  <https://github.com/Shallowhvh/btop-olivia>

Both are licensed under the Apache License, Version 2.0 (see [LICENSE](LICENSE)).
Third-party code bundled by upstream btop++ (for example `include/fmt`, `src/linux/intel_gpu_top`)
keeps its own license headers.

## What was changed

In accordance with section 4(b) of the Apache License 2.0, files modified for btop-olivia carry a
note where the change was made (`btop-olivia:` comments). New files written for this project:

- `src/btop_olivia.hpp`, `src/btop_olivia.cpp`, `src/btop_olivia_themes.inc` — themes, artwork,
  decorations, intro, session statistics, CSV logging, adaptive refresh
- `src/osx/apple_silicon.hpp`, `src/osx/apple_silicon.cpp` — Apple Silicon sensors
- `themes/olivia/*.theme`, `tools/olivia/*`, `tests/olivia.cpp`, `Formula/btop-olivia.rb`,
  `.github/workflows/build.yml`, `.github/workflows/release.yml`, `Img/olivia/*`

Upstream files modified: `src/btop.cpp`, `src/btop_cli.*`, `src/btop_config.cpp`, `src/btop_draw.cpp`,
`src/btop_input.cpp`, `src/btop_menu.*`, `src/btop_shared.hpp`, `src/btop_theme.cpp`,
`src/osx/btop_collect.cpp`, `src/osx/smc.*`, `Makefile`, `CMakeLists.txt`, `tests/CMakeLists.txt`,
`README.md`. The upstream README is preserved as [README.upstream.md](README.upstream.md).

## Fan project disclaimer

btop-olivia is an unofficial, non-commercial fan project. It is not affiliated with, authorised,
sponsored or endorsed by Olivia Rodrigo, her management, Geffen Records, Universal Music Group or
any related entity, nor by the btop++ authors. "Olivia Rodrigo", "SOUR" and "GUTS" are referenced
only to describe the aesthetic inspiration. The project contains no album artwork, photographs,
lyrics, logos or other copyrighted material belonging to them: all colors, ASCII artwork and
graphics were created for this project.

## AI-assisted development

Much of the btop-olivia code, artwork and documentation was written with the help of an AI coding
assistant (Anthropic's Claude, via Claude Code), directed and reviewed by the repository owner.
Commits made this way carry a `Co-Authored-By: Claude` trailer.
