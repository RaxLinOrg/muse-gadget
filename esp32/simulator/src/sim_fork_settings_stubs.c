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
 * What the settings harnesses need from this fork, which they do not get
 * because they build muse_settings_ui.c without muse_ui.c.
 *
 * Kept apart from sim_fork_stubs.c on purpose: the page registry really does
 * live in muse_ui.c, so a target that has muse_ui.c must not also get these,
 * or the two definitions collide at link time.
 */

#include <stdbool.h>
#include <stddef.h>

#include "muse_page.h"

/* No registered swipe pages: these harnesses exercise the Settings list
 * itself, and a plug-in page would only add rows they do not check. */
int muse_page_count(void)
{
    return 0;
}

const muse_page_t *muse_page_get(int i)
{
    (void)i;
    return NULL;
}

/* Both switches read as off, as on a fresh device. */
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
