#ifndef VLC_SPEED_HOLD_FILTER_H
#define VLC_SPEED_HOLD_FILTER_H

#include <vlc_common.h>
#include <vlc_interface.h>

void RegisterFilterInterface(intf_thread_t *p_intf);
int OpenFilter(vlc_object_t *p_this);
void CloseFilter(vlc_object_t *p_this);

#endif /* VLC_SPEED_HOLD_FILTER_H */
