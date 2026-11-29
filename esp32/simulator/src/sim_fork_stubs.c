/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * The firmware calls these from muse_ui.c; this fork adds them, and their real
 * implementations are tied to the device -- a FreeRTOS watchdog task, the
 * speaker, NVS-backed settings. The simulator only needs them to link and to
 * behave sensibly, so they live here rather than in upstream's sim_services.c,
 * where every sync would have to merge them again.
 */

#include <stdbool.h>

#include "muse_state.h"

/* The UI watchdog panics the device when the frame timer stops. There is no
 * second thread here to notice, and nothing to reboot. */
void muse_ui_watchdog_beat(void) {}

void muse_ui_watchdog_start(void) {}

/* The pet's reaction sounds go to the speaker the simulator does not have. */
void muse_pet_sound_play(muse_reaction_t r)
{
    (void)r;
}

/* Both switches read as off, which is what a fresh device shows: the pet
 * buttons hidden and the Debug log switch down. The UI reads them every frame
 * and writes them only from Settings, so a plain pair of flags is enough to
 * let a harness drive them. */
static bool s_pet_on;
static bool s_debug_log;

bool muse_settings_pet_on(void)
{
    return s_pet_on;
}

void muse_settings_set_pet_on(bool on)
{
    s_pet_on = on;
}

bool muse_settings_debug_log(void)
{
    return s_debug_log;
}

void muse_settings_set_debug_log(bool on)
{
    s_debug_log = on;
}
