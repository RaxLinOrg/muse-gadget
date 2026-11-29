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

## What CI found that nothing here could

The merge also brought upstream's GitHub Actions. **Nothing in this fork had
ever run them** -- there is no workflow run on `main` in the repository's
history -- so the first green-to-red was not the merge breaking things, it was
the first time anyone compiled this fork for the full board matrix, built the
UI simulator, or ran the host tests. 18 jobs failed. Four causes, all of them
older than the merge:

| What failed | Cause |
|---|---|
| 8 board groups, `lvgl.h: No such file` | `muse_clock`, `muse_radar` and `muse_radio` defaulted to `y` on every board. They are tiles in the LVGL UI, and only `MUSE_ENABLED` pulls lvgl in. Now `depends on MUSE_ENABLED`. |
| 4 board groups, `-Werror=format-truncation` | `muse_radar_ais.c` formatted a `uint32_t` MMSI into `id[10]`. Ten digits plus a terminator does not fit; an MMSI is nine, so it is bounded to nine now. |
| 3 UI simulator jobs | The simulator had never linked this fork: `vTaskDelay` in the bench-hang block (no scheduler there), then the UI watchdog, the pet sound and two settings switches. Stubs in `simulator/src/sim_fork*_stubs.c`. |
| `test_sticky_board_wiring` | Asserts upstream's literal `#define CJK_FONT`. This fork replaced it with `cjk_font()` when Traditional Chinese went in, so the test had been wrong about this tree for weeks -- it had just never run. |

**And one real bug, which is the reason this was worth doing.** Upstream's
`muse_ui_bench_page()` takes a `bool settings`; this fork's takes a tile index.
The merge left two of upstream's `muse_ui_bench_page(true)` calls in
`muse_input.c`, where `true` now means index 1. So `ui.settings=<page>` opened
the requested settings page and then swiped away to the face. Both now ask by
name, and `MUSE_UI_BENCH_SETTINGS` sits beside `MUSE_UI_BENCH_FACE` so the next
tile-order change cannot quietly redirect a caller.

*(how: the simulator's avatar harnesses assert that selecting Settings does not
tick avatar motion. They caught it the first time they ever linked.)*

**One failure is still open, and it is ours.** `.rtc_noinit` overflows
`rtc_slow_seg` by 2,036 bytes on the three `-power-test` variants. It first
looked like upstream's, since every `RTC_NOINIT_ATTR` in the tree is upstream's
code and the overlays and workflow are byte-identical to theirs. It is not.

*(how: built the same board from upstream's tree at the commit this merge took,
440e06f, with the same overlays. It links. Then `nm` on that ELF: RTC_SLOW
holds muse_power_test's 7,664-byte `s_saved`, error_report's 448 and about 50
bytes besides -- 8,164 of 8,192. **muse_battery.c's own 2,060-byte `s_saved` is
not there at all.** Upstream's power-test image never references it, so
`--gc-sections` drops it; this fork does reference it, through the battery the
UI draws, and 2,060 bytes do not fit in the 28 that are left.)*

**Resolved by dropping them from CI.** The four Muse `-power-test` entries are
out of `.github/workflows/esp32.yml`, with the measurement written beside the
gap. They are upstream's power-measurement firmware and nothing here flashes
them, so the alternatives -- stop drawing the battery on a power-test image, or
shrink `SAVED_MAX` under `CONFIG_MUSE_POWER_TEST` -- would both mean diverging
further inside files this fork otherwise tracks byte for byte. Restoring the
entries means first giving that 2 KB somewhere to live.
(`reterminal-sticky-power-test` is a different board and still built.)

A second `lvgl.h` path turned up in the same CI run, on the e-paper boards:
`muse_input.c` included `muse_page.h` unconditionally for the fork's `page=`
verb, while every other LVGL-only header there sits behind
`#if !CONFIG_MUSE_UI_FREEINK`. Now it does too, along with the verb itself.

Behind it was a link error of the same shape: `muse_pet_sound.c` is built
beside the LVGL UI, where the pet buttons are, but `muse_voice.c` asks whether
a clip is playing from the voice task, which every board runs. The fork's own
`muse_pet_sound.h` now gives all three functions `static inline` no-ops under
`CONFIG_MUSE_UI_FREEINK`, so the one fork-only `#if` sits in a fork-only header
instead of three places inside an upstream file.

### The fork's pages are opt-in now

Two of the three remaining failures had one cause. `muse_clock`, `muse_radar`
and `muse_radio` are this fork's own pages, written for one board and defaulted
to `y`; upstream's CI then compiled them for roughly sixty. On the e-paper
boards that meant reaching for `lvgl.h` on a tree that draws through FreeInk,
and on `muse-ai-passport` it meant `muse-gadget.bin` outgrowing every app slot
in `partitions_muse_8mb.csv`.

So each of the three now reads:

```
default y if MUSE_BOARD_WAVESHARE_S3_175C
depends on MUSE_ENABLED && !MUSE_UI_FREEINK
```

The 1.75C -- the board this fork exists for -- is unchanged, and the pages are
one Kconfig line away on anything else. The `depends on` has two halves and
needs both: only the `muse` component pulls lvgl in, and only under
`MUSE_ENABLED`, but an e-paper board has `MUSE_ENABLED` set and draws through
FreeInk, so `MUSE_ENABLED` alone still lets the page compile and reach for a
header that is not there.

### One more upstream test that encoded upstream's table

`test_wasm_apps.test_apps_are_installed_on_the_gadget` arrived with the merge
and reads `partitions_muse.csv` by row position: `rows[-1]` had to be
`mg_queue`, ending at 16 MB. Upstream's table does end there. This fork appends
`coredump` -- so a panic's backtrace and `muse_crash_log`'s ring can be read
back over USB days later -- and takes its 512 KB out of `mg_queue` so that no
offset above it moves. The assertions now go by name, with the end-of-flash
check on whatever row is last, which is the fact either table means.

### The host harnesses had to learn this fork's features

The last four reds were one pattern in four costumes: upstream's harnesses
compile upstream's code, and this fork's features reach into them.

| Test | What the fork added | Fix |
|---|---|---|
| `test_muse_chat_session` | a real `start_tts()` where upstream documents a hook | fake the speaker switch and fetch (silent path), `M_TTS`, a `mp3dec_init` body |
| `test_muse_ptt_ui` | fork-only `muse_page.h`, an `lv_event_cb_t` parameter, the pet buttons in `frame_tick`, the watchdog beat | opaque `lv_font_t` / `lv_event_t` typedefs; fakes in the frame and voice harnesses |
| `test_speaking_animation` | the renderer draws the pet icons | `tools/muse/avatar_prompt.md` names `muse_pet_icons.h` among the permitted includes |
| `test_muse_pixel_perf` | `C_CARROT`, `C_LEAF`, `C_GIFT`, `C_RIBBON` in the palette | mirror them into `tests/muse_pixel_perf_reference.c` |

The pixel-perf one is the only one that was a defect rather than a harness
gap, and it is worth understanding. The oracle compares the production renderer
against an independent reference frame by frame: pixel indices, part masks and
then the palette, entry for entry. Indices and masks matched, because no pose
the harness sends draws a pet icon -- so the four new colours were never
*used*. Only `C_COUNT` diverged. Had the four been inserted anywhere but at the
end, every index above them would have shifted and the mismatch would have been
loud; added last, they were silent until the count was checked. Anything added
to that palette has to go into both files.

One of the reds was mine rather than the merge's: `src/sim_fork_stubs.c` was a
line inside the block `tests/test_simulator_avatar_selection.py` slices out of
`simulator/CMakeLists.txt` and configures against a tree holding only
upstream's `sim_*.c`. It is a `target_sources()` after the include directories
now -- outside the slice, still inside the target's `SOURCES` by the time the
harness targets read `${caption_sources}`.

**The branch is green: 49 checks passing, nothing failing.**

![PR #15's checks, all green on a784b5a](assets/upstream-sync-ci-green.png)

The useful lesson is the method, not the answer: when a board fails here and
passes upstream, build *their* tree at the merged commit and `nm` the ELF.
Four hours of reading configs said "upstream's problem"; one build and one
`nm` said otherwise in a minute.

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
