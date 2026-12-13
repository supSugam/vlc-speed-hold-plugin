/*****************************************************************************
 * speed_hold.c : Speed hold playback acceleration and subtitle navigation
 *****************************************************************************
 * Copyright (C) 2025 supSugam
 *
 * Authors: supSugam
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#ifdef HAVE_CONFIG_H
# include "config.h"
#else
# define N_(str) (str)
#endif

#include <vlc/libvlc_version.h>
#include "version.h"

#if LIBVLC_VERSION_MAJOR >= 3
# define VLC_MODULE_LICENSE VLC_LICENSE_LGPL_2_1_PLUS
# define VLC_MODULE_COPYRIGHT VERSION_COPYRIGHT
#endif

#include <vlc_common.h>
#include <vlc_plugin.h>

#if LIBVLC_VERSION_MAJOR == 2 && LIBVLC_VERSION_MINOR == 1
# include "third_party/vlc/2.1.0/include/vlc_interface.h"
#elif LIBVLC_VERSION_MAJOR == 2 && LIBVLC_VERSION_MINOR == 2
# include "third_party/vlc/2.2.0/include/vlc_interface.h"
#elif LIBVLC_VERSION_MAJOR >= 3
# include <vlc_interface.h>
#else
# error "VLC version < 2.1 is not supported"
#endif

#include "config.h"
#include "hotkey_interface.h"
#include "speed_filter.h"

static const int mouse_button_values[] = {
    MOUSE_BUTTON_OPTION_LEFT,
    MOUSE_BUTTON_OPTION_MIDDLE,
    MOUSE_BUTTON_OPTION_RIGHT,
};
static const char *const mouse_button_labels[] = {
    N_("Left"),
    N_("Middle"),
    N_("Right"),
};

#if LIBVLC_VERSION_MAJOR >= 4
# define _add_bool(name, v, text, longtext, advc) add_bool(name, v, text, longtext)
# define _add_integer(name, value, text, longtext, advc) add_integer(name, value, text, longtext)
# define _add_integer_with_range(name, value, i_min, i_max, text, longtext, advc) \
    add_integer_with_range(name, value, i_min, i_max, text, longtext)
# define _add_float(name, value, text, longtext, advc) add_float(name, value, text, longtext)
# define _add_string(name, value, text, longtext, advc) add_string(name, value, text, longtext)
# define _set_help(str) set_help_html(str)
#else
# define _add_bool add_bool
# define _add_integer add_integer
# define _add_integer_with_range add_integer_with_range
# define _add_float add_float
# define _add_string add_string
# define _set_help(str) set_help(str)
#endif

vlc_module_begin()
    set_description(N_("Click to pause/play, hold to speed up, and jump between subtitles"))
    set_shortname(N_("Pause/Speed Hold"))
#if LIBVLC_VERSION_MAJOR == 2
    set_capability("video filter2", 0)
#elif LIBVLC_VERSION_MAJOR == 3
    set_capability("video filter", 0)
#endif
#if LIBVLC_VERSION_MAJOR >= 4
    set_callback_video_filter((vlc_filter_open)OpenFilter)
#else
    set_category(CAT_VIDEO)
    set_callbacks(OpenFilter, CloseFilter)
#endif
    set_subcategory(SUBCAT_VIDEO_VFILTER)
    _set_help(N_("<p>v" VERSION_STRING "<br>Copyright " VERSION_COPYRIGHT "</p>"
                 "<p>Homepage: <a href=\"" VERSION_HOMEPAGE "\">" VERSION_HOMEPAGE "</a></p>"))

    set_section(N_("General"), NULL)
    _add_integer(MOUSE_BUTTON_CFG, MOUSE_BUTTON_DEFAULT,
                 N_("Mouse button"),
                 N_("Mouse button used for click pause/play and hold acceleration."), false)
        change_integer_list(mouse_button_values, mouse_button_labels)
    _add_float(ACCELERATION_RATE_CFG, ACCELERATION_RATE_DEFAULT,
               N_("Acceleration rate"),
               N_("Playback rate to set when acceleration is active."), false)
    _add_integer_with_range(HOLD_DELAY_CFG, HOLD_DELAY_DEFAULT, HOLD_DELAY_MIN_MS, HOLD_DELAY_MAX_MS,
                            N_("Hold delay (ms)"),
                            N_("Time to hold the mouse button to trigger acceleration."), false)
    _add_bool(DISPLAY_SPEED_CFG, DISPLAY_SPEED_DEFAULT,
              N_("Display speed text"),
              N_("Show the current speed on screen when accelerating."), false)
    _add_bool(REGIONAL_SPEED_CFG, REGIONAL_SPEED_DEFAULT,
              N_("Enable regional speed control"),
              N_("Enable different speed controls based on mouse position."), false)

    set_section(N_("Regional Speed"), NULL)
    _add_float(EDGE_ACCELERATION_RATE_CFG, EDGE_ACCELERATION_RATE_DEFAULT,
               N_("Edge acceleration rate"),
               N_("Playback rate for the edges of the screen (first and last 20%)."), true)

    set_section(N_("Subtitle Navigation"), NULL)
    _add_string(SUBTITLE_PREV_KEY_CFG, SUBTITLE_PREV_KEY_DEFAULT,
                N_("Previous subtitle hotkey"),
                N_("Key combination to jump to the previous subtitle (leave empty to disable)."), false)
    _add_string(SUBTITLE_NEXT_KEY_CFG, SUBTITLE_NEXT_KEY_DEFAULT,
                N_("Next subtitle hotkey"),
                N_("Key combination to jump to the next subtitle (leave empty to disable)."), false)

    add_submodule()
    set_capability("interface", 0)
#if LIBVLC_VERSION_MAJOR <= 3
    set_category(CAT_INTERFACE)
#endif
    set_subcategory(SUBCAT_INTERFACE_CONTROL)
    set_callbacks(OpenSpeedHoldInterface, CloseSpeedHoldInterface)
vlc_module_end()
