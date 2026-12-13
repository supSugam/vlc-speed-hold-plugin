#ifndef VLC_SPEED_HOLD_SUBTITLE_LOADER_H
#define VLC_SPEED_HOLD_SUBTITLE_LOADER_H

#include <stdbool.h>
#include <vlc_common.h>
#include <vlc_interface.h>

#include "subtitle_cues.h"

char *resolve_external_subtitle_path(intf_thread_t *p_intf_thread);
bool load_subtitle_cues_from_file(const char *path, subtitle_cue_list_t *cues_out);

#endif /* VLC_SPEED_HOLD_SUBTITLE_LOADER_H */
