# Christmas Jolly

**Status:** in progress
**Branch:** `feat/christmas-jolly`
**Last updated:** 2026-12-22

## Goal

In December, Jolly wears a small red Santa hat on the first page, with tiny
coloured lights around him and a MERRY caption — the seasonal variant from
the 2026-12-21 mockup, without changing anything else on the face.

## Mockup

![Christmas Jolly mockup: Santa hat, coloured lights, MERRY caption, top battery row unchanged](assets/christmas-jolly-mockup.svg)

The actual 2026-12-21 mockup, not a panel capture. It was made by
editing the real first-page capture (`battery-top.png`): same layout
and top battery row, Santa hat tipped over the top right of the head,
little coloured pixel lights around Jolly, and MERRY where FED usually
sits. The image is embedded in the SVG above (466 x 466) because this
change was pushed through a text-only route; replace it with a real
466 x 466 panel capture once the branch is flashed.

## Plan

1. Draw the hat as pixel art in the pet icons' string form (`#` red,
   `o` white), blown up over the canvas, plus eight coloured light dots
   and a MERRY label — all in one overlay container built under the
   status row and the pet buttons, so neither moves or is covered.
2. Gate it on the date: `muse_clock_local()` (the phone-set wall clock)
   and December in local time. Until the phone sets the clock there is
   no date, so the face stays plain rather than guessing.
3. Show it only while idle. MERRY steps aside whenever a real caption
   (FED, DANCING, A GIFT, a reply) is up; those captions are unchanged.
4. Compact screens skip it — the mockup is the full round face and there
   is no room for a hat on the small layout.

## Findings

- `muse_clock_local()` already gives local date/time in this component's
  reach and returns false until the phone sets it, so no new config flag
  or clock plumbing is needed — *(how: read `muse_clock.h` / `muse_clock.c`
  on `main` at b31ac51)*.
- The pet buttons' pixel-art form (`muse_pet_icons.h`, blown up in
  `muse_ui.c`) is the right shape for the hat: same chunky pixels, no new
  image asset in firmware — *(how: read `build_pet_button` / `pet_icon`)*.

## Blockers

- Firmware build and on-panel capture are unverified: this was written
  without ESP-IDF or a board to flash. Build with
  `MUSE_BENCH=1 tools/muse/board.sh build|flash s3`, then capture the
  face in December (or with the phone clock set to December) and check
  the hat sits on the head, the lights clear the pet buttons, and MERRY
  gives way to FED. That capture should replace the mockup above.

## Open questions

- Whole of December, or a narrower window (say 1–26 Dec)? December is
  what is implemented; narrowing is a one-line change in
  `christmas_now()`.
- Should the lights twinkle? Static for now, matching the mockup and
  keeping the frame cost at zero.

## References

- Files: `esp32/components/muse/muse_ui.c` (`build_christmas`,
  `christmas_sync`), `esp32/components/muse/muse_clock.h`
- Mockup: 2026-12-21, edited from the first-page capture; actual mockup
  image embedded in `assets/christmas-jolly-mockup.svg`
