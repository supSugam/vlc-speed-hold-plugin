#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vlc_common.h>
#include <vlc_fs.h>
#include <vlc_input.h>
#include <vlc_input_item.h>
#if LIBVLC_VERSION_MAJOR >= 4
# include <vlc_player.h>
#endif
#include <vlc_playlist.h>
#include <vlc_url.h>

#include "subtitle_loader.h"
#include "subtitle_parser.h"

#define MAX_SUBTITLE_FILE_BYTES (16 * 1024 * 1024)

static char *to_local_path(const char *uri_or_path)
{
    if (!uri_or_path || uri_or_path[0] == '\0') return NULL;
    return strstr(uri_or_path, "://") != NULL
        ? vlc_uri2path(uri_or_path)
        : strdup(uri_or_path);
}

static char *validate_subtitle_candidate(const char *uri_or_path)
{
    char *path = to_local_path(uri_or_path);
    if (!path || detect_subtitle_format(path) == SUBTITLE_FORMAT_UNKNOWN) {
        free(path);
        return NULL;
    }
    FILE *file = vlc_fopen(path, "rb");
    if (!file) {
        free(path);
        return NULL;
    }
    fclose(file);
    return path;
}

static char *find_sibling_subtitle(const char *media_uri)
{
    static const char *const extensions[] = { ".srt", ".vtt", ".ass", ".ssa" };
    char *local_path = to_local_path(media_uri);
    if (!local_path) return NULL;

    char *last_slash = strrchr(local_path, '/');
    char *last_backslash = strrchr(local_path, '\\');
    char *sep = last_slash > last_backslash ? last_slash : last_backslash;
    char *dot = strrchr(local_path, '.');
    size_t stem_len = (dot && (!sep || dot > sep)) ? (size_t)(dot - local_path) : strlen(local_path);

    char *found = NULL;
    for (size_t i = 0; i < sizeof(extensions) / sizeof(extensions[0]); i++) {
        size_t ext_len = strlen(extensions[i]);
        char *candidate = malloc(stem_len + ext_len + 1);
        if (!candidate) break;
        memcpy(candidate, local_path, stem_len);
        memcpy(candidate + stem_len, extensions[i], ext_len + 1);
        found = validate_subtitle_candidate(candidate);
        free(candidate);
        if (found) break;
    }
    free(local_path);
    return found;
}

static char *resolve_from_input_item(input_item_t *p_item)
{
    if (!p_item) return NULL;
    vlc_mutex_lock(&p_item->lock);
    char *found = NULL;
    for (int i = 0; i < p_item->i_slaves && !found; i++) {
        const input_item_slave_t *slave = p_item->pp_slaves[i];
        if (slave && slave->i_type == SLAVE_TYPE_SPU) {
            found = validate_subtitle_candidate(slave->psz_uri);
        }
    }
    char *media_uri = (!found && p_item->psz_uri) ? strdup(p_item->psz_uri) : NULL;
    vlc_mutex_unlock(&p_item->lock);

    if (!found && media_uri) found = find_sibling_subtitle(media_uri);
    free(media_uri);
    return found;
}

char *resolve_external_subtitle_path(intf_thread_t *p_intf_thread)
{
    if (!p_intf_thread) return NULL;
#if LIBVLC_VERSION_MAJOR >= 4
    vlc_player_t *player = vlc_playlist_GetPlayer(vlc_intf_GetMainPlaylist(p_intf_thread));
    if (!player) return NULL;
    vlc_player_Lock(player);
    input_item_t *p_item = vlc_player_GetCurrentMedia(player);
    if (p_item) input_item_Hold(p_item);
    vlc_player_Unlock(player);
    char *found = resolve_from_input_item(p_item);
    if (p_item) input_item_Release(p_item);
    return found;
#else
    playlist_t *p_playlist = pl_Get(p_intf_thread);
    input_thread_t *p_input = p_playlist ? playlist_CurrentInput(p_playlist) : NULL;
    if (!p_input) return NULL;
    char *sub_file = var_GetNonEmptyString(p_input, "sub-file");
    char *found = validate_subtitle_candidate(sub_file);
    free(sub_file);
    if (!found) found = resolve_from_input_item(input_GetItem(p_input));
    vlc_object_release(p_input);
    return found;
#endif
}

bool load_subtitle_cues_from_file(const char *path, subtitle_cue_list_t *cues_out)
{
    subtitle_format_t format = detect_subtitle_format(path);
    if (format == SUBTITLE_FORMAT_UNKNOWN) return false;
    FILE *file = vlc_fopen(path, "rb");
    if (!file) return false;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return false;
    }
    long file_size = ftell(file);
    if (file_size <= 0 || file_size > MAX_SUBTITLE_FILE_BYTES || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return false;
    }
    char *buffer = malloc((size_t)file_size + 1);
    if (!buffer) {
        fclose(file);
        return false;
    }
    size_t read_bytes = fread(buffer, 1, (size_t)file_size, file);
    fclose(file);
    buffer[read_bytes] = '\0';

    bool parsed = parse_subtitle_buffer(buffer, read_bytes, format, cues_out);
    free(buffer);
    return parsed;
}
