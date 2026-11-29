# Upstream sync (236 commits)

**Status:** in progress
**Branch:** `sync/upstream-main`
**Last updated:** 2026-11-28

## Goal

Bring the fork up to date with `facebookincubator/muse-gadget-sdk` main, without
losing the pages this fork adds — the clock, the radar, the radio — and without
the swipe order changing under the user's thumb.

## What the merge actually touched

236 upstream commits, 20 conflicted files, roughly 1,900 lines. Most of it was
mechanical. One seam was not: **upstream rebuilt the tileview.**

Before, this fork owned the tile list: the face sat at column 0 and every
registered page (`muse_page.h`) was appended after it. Upstream now adds fixed
tiles of its own — the latest reply, Status, the face or the v1.0 home,
Settings — with its own dot count and measured dot geometry.

The resolution keeps the page registry as the source of truth. `s_tile_obj`
carries upstream's tiles as well, in column order, so `active_tile()`, the dots
and the per-page ticks all read one list. `TILES_MAX` became
`MUSE_PAGES_MAX + 4`. `muse_page_count()` and `muse_page_get()` had to stop
deriving indices from `s_tile_n` — they now count real entries, because the
registered pages are no longer the only tiles and no longer start at a fixed
column.

**`CONFIG_MUSE_LATEST_REPLY=y` on the 1.75C, so the face is column 1, not 0.**
That is the thing most likely to trip up the next change here.

## What it looks like on the board

Six tiles. Every shot below is the real panel, and the dot row at the bottom of
each one shows which column it is.

| | |
|---|---|
| ![The face, column 1](assets/upstream-sync-tile-face.png) | ![Clock and weather, column 2](assets/upstream-sync-tile-clock.png) |
| The face — second dot lit | Clock and weather — third dot lit |
| ![Radar, column 3](assets/upstream-sync-tile-radar.png) | ![Radio, column 4](assets/upstream-sync-tile-radio.png) |
| Radar — fourth dot lit | Radio — fifth dot lit |

Column 0 is upstream's latest-reply tile and column 5 is Settings; both draw,
and the Settings shot is left out of this folder on purpose because it shows the
Wi-Fi SSID and this repository is public.

The radio page is also the proof that the CJK font chaining survived the merge:
upstream's new `muse_lang.c` had no `MUSE_CJK_FONT_NOTO_TC` branch, so the
Traditional face it wanted was not in the build at all until one was added.

## The bug the merge introduced

Worth recording, because it cost most of a session and looked like something
else entirely.

The merge put `muse_ui_watchdog_beat()` into `muse_ui_page_name()` instead of
`frame_tick()` — the conflict lined up two unrelated function bodies and "keep
both sides" looked right. `muse_ui_page_name()` only runs for the bench console,
so a shipping build never beat, and the UI watchdog panicked ten seconds after
arming. Thirteen crash-loops that read exactly like a frozen screen while the UI
was perfectly healthy.

*(how: `CONFIG_MUSE_UI_WATCHDOG=n` turned the board into a 45-second clean run
drawing 9,001 frames. Ruling the UI in or out that way, before reading any UI
code, is the cheap first move whenever ui_wdt fires.)*

Upstream also split the callback into `frame_tick()` and `frame_tick_body()`.
The beat belongs at the top of `frame_tick()`, before anything else in the
frame: it should mean "the timer ran", not "the frame finished".

## Partition table

A genuine overlap, not a textual conflict. Resolved by shrinking `mg_queue` by
512 KB (1856 → 1344 KB, about 4.2 → 3.0 minutes of SBC) and moving `coredump`
to the end of flash, where it keeps its full 512 KB. The table now ends exactly
at `0x1000000`.

*(how: the bootloader printed the new table on the next boot —
`coredump 0x00f80000 0x00080000`.)*

## Findings

- Builds on ESP-IDF **v6.0.3**, not v6.0.1 — upstream's `sdkconfig.defaults`
  now sets `CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_CROSS_SIGNED_VERIFY`, which the
  older IDF does not have. *(how: cmake refused it by name)*
- Image is 3,477,504 bytes, 82.9% of the 4 MB slot. *(how: build output)*
- 180-second soak after the watchdog fix: 0 panic markers, 1 boot, no reboots —
  against roughly 12-second crash-loops before it. *(how: console capture)*
- An existing `build-<board>/sdkconfig` beats the defaults files, and a stale
  build directory makes `board.sh flash` write an old image while reporting
  success. Delete the directory when an overlay changes, and check the binary's
  mtime against the source before believing a result. *(how: twice, the second
  time while testing this very page's `ui=face` verb)*
- `board.sh flash`'s "NO BOOT within 60 s" check looks for a marker that
  WARN-level logging never prints. On the shipping config it is a false alarm.
  *(how: the board was drawing frames the whole time)*

## Open questions

- Whether `mg_queue` at 3.0 minutes is enough headroom for a long reply. Nothing
  has been measured against the shorter queue yet.

## References

- Files: `esp32/components/muse/muse_ui.c`, `muse_input.c`, `muse_lang.c`,
  `muse_settings_ui.c`, `esp32/partitions_muse.csv`
- PR: RaxLinOrg/muse-gadget#15
- See also: [ui-watchdog.md](ui-watchdog.md), [radio.md](radio.md),
  [radar.md](radar.md), [weather.md](weather.md)
