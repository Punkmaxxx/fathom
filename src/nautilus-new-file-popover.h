/*
 * Copyright (C) 2026
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "nautilus-types.h"

#include <glib.h>
#include <gtk/gtk.h>

typedef void (*NautilusNewFileCallback) (NautilusDirectory *directory,
                                         const char        *new_name,
                                         gpointer           user_data);

#define NAUTILUS_TYPE_NEW_FILE_POPOVER (nautilus_new_file_popover_get_type ())
G_DECLARE_FINAL_TYPE (NautilusNewFilePopover, nautilus_new_file_popover, NAUTILUS, NEW_FILE_POPOVER, GtkPopover)

GtkWidget * nautilus_new_file_popover_new (void);

void nautilus_new_file_popover_show_for_directory (NautilusNewFilePopover *self,
                                                   NautilusDirectory      *directory,
                                                   GdkRectangle           *pointing_to,
                                                   NautilusNewFileCallback callback,
                                                   gpointer                callback_data);
