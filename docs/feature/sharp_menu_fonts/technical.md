# Sharp menu fonts: technical notes

**Status:** no commit yet · **Commits:** none · **Last checked against:** c9b4832

## Goal

Sharp text above 720p, without changing the layout and without shipping the game's or anyone else's font.

## Design

1. `PrepareSharpFonts` (`src/core/fable_2_app.h`, called from `OnConfigureFonts`) reads `gpu.resolution_scale_y`. Below 2 nothing happens; above 4 it counts as 4, because the atlases sit in guest memory.
2. `FindTypeface` looks for `MAIAN.TTF` in `assets/fonts` next to the executable, then in the font folders of Windows, or in `~/.local/share/fonts` on Linux.
3. `Prepare` builds `gui_large.bft`, `gui_normal.bft` and `gui_small.bft` of every language on the disc into `<cache>/menu_fonts/x<scale>/data/language/...`, again at every start.
4. `OnLoadXexImage` lays that folder over the game folder, together with the keycap texture bank. The game's files are not touched.

No game code changes: the file states the size of its atlas, and the glyph table holds fractions of it. No game function was hooked or named.

### The .bft file

Big-endian. The part before the glyph table is also described in `src/core/photo_mode_font.h`.

| Offset | Content |
|---|---|
| 0 | u32 version (1), u32 line height (32, 27, 24), u32 400, 5 bytes, u32 28 / 23 / 21, u32 glyph count (307) at 21 |
| 25 | glyphs, 22 bytes each: f32 u0 v0 u1 v1, s16 bearing, width, advance |
| then | u16 0, u16 count (8483), one u16 glyph index per character code. 0x80 to 0x9F are Windows-1252 |
| then | 88-byte texture header: data size + 4 at 4, width at 16, height at 20, data size at 84 |
| then | the atlas, BC4, tiled, 16-bit byte-swapped |

### The match with Maiandra GD

- Found by comparing 36 glyphs with every font on a Windows system with Office: 0.143 for Maiandra GD, 0.217 for the next one.
- The em is 25, 21 and 18 pixels for the three sizes; the baseline is read from the letter H.
- The original letters are hinted to whole pixels. Each new letter keeps the font's own width, centred on the ink of the old one.
- The game draws a glyph one 720p pixel larger than its cell and takes half an atlas pixel more on every side. In a larger atlas that is less, and the letters came out about 10% wider. The glyph table makes up for it. Measured on screen at 4K: the letters start within a pixel of the original ones and are 1 to 3 pixels wider, because their edges are sharp.

### The outline of place names

- **Verified:** two pixel shaders draw outlined text from the eight texels one atlas pixel around, a step they take from `c46.xy`: `94C373AB309F37DB`, seen on place names, and `B6DE6FCA418C4484`, the same with a coloured outline, not seen in the game.
- In a larger atlas that step is a fraction of a 720p pixel, so `OutlineOverrides` multiplies it by the scale of the atlas through the SDK setting `gpu.xenos.pixel_shader_constant_overrides`. A value the player sets there wins.
- Both drivers have the setting, and the outline has been seen on both.

### Photo mode and the difficulty cards

`OnConfigureFonts` reads the redrawn files before the game's own. `src/core/photo_mode_font.h` takes the size of the atlas from the file and keeps its glyph table in 720p pixels, so the layout does not depend on the scale.

## What changed

- `src/gui/sharp_menu_fonts.h` (new): finds the typeface and builds the files.
- `src/core/photo_mode_font.h`: reads atlases of any scale.
- `src/core/fable_2_app.h`: `PrepareSharpFonts` and the overlay.

## Verification

- `tests/native/test_sharp_menu_fonts.cpp` (new): a made-up font file at 2x, 3x and 4x, the photo mode reader on the result, the outline setting and malformed files.
- In the game (Linux, Vulkan, GOTY Italy, 4K at 3x), next to the same screens with the game's own fonts: place name, photo mode, difficulty cards. With the new fonts only: pause menu, options, items, a book, a shop, a building for sale, a subtitle and the prompts over people.

## Not tested

- Windows and D3D12, except the outline of place names.
- 2x and 4x in the game.
- Discs with several languages.
