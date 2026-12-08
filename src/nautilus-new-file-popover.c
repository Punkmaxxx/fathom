/*
 * Copyright (C) 2026
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <glib/gi18n.h>

#include "nautilus-new-file-popover.h"

#include "nautilus-directory.h"
#include "nautilus-filename-validator.h"

#define NEW_FILE_ENTRY_MIN_CHARS 30

struct _NautilusNewFilePopover
{
    GtkPopover parent_instance;

    NautilusFilenameValidator *validator;

    NautilusDirectory *directory;

    NautilusNewFileCallback callback;
    gpointer callback_data;

    GtkWidget *name_entry;

    GdkRectangle pointing_to;
    gboolean has_pointing_to;
    int last_height;

    guint settle_id;
};

G_DEFINE_TYPE (NautilusNewFilePopover,
               nautilus_new_file_popover,
               GTK_TYPE_POPOVER)

static void
reset_state (NautilusNewFilePopover *self)
{
    if (self->settle_id != 0)
    {
        g_source_remove (self->settle_id);
        self->settle_id = 0;
    }

    g_clear_object (&self->directory);
    self->callback = NULL;
    self->callback_data = NULL;
    gtk_popover_popdown (GTK_POPOVER (self));
}

static void
on_closed (GtkPopover *popover,
           gpointer    user_data)
{
    reset_state (NAUTILUS_NEW_FILE_POPOVER (user_data));
}

static void
on_name_accepted (gpointer user_data)
{
    NautilusNewFilePopover *self = NAUTILUS_NEW_FILE_POPOVER (user_data);
    g_autofree char *name = nautilus_filename_validator_get_new_name (self->validator);

    if (name != NULL && *name != '\0' && self->callback != NULL)
    {
        self->callback (self->directory, name, self->callback_data);
    }

    /* The popdown triggers "closed", which resets once. */
    gtk_popover_popdown (GTK_POPOVER (self));
}

static void
update_position (NautilusNewFilePopover *self,
                 int                     height)
{
    GtkWidget *parent;
    int parent_height;

    if (!self->has_pointing_to || height <= 0)
    {
        return;
    }

    parent = gtk_widget_get_parent (GTK_WIDGET (self));
    parent_height = parent != NULL ? gtk_widget_get_height (parent) : 0;
    if (parent_height <= 0)
    {
        return;
    }

    if (self->pointing_to.y + height > parent_height)
    {
        gtk_popover_set_position (GTK_POPOVER (self), GTK_POS_TOP);
    }
    else
    {
        gtk_popover_set_position (GTK_POPOVER (self), GTK_POS_BOTTOM);
    }

    gtk_popover_set_pointing_to (GTK_POPOVER (self), &self->pointing_to);
}

static gboolean
settle_cb (gpointer data)
{
    NautilusNewFilePopover *self = data;

    self->settle_id = 0;

    /* The popover only has a real height once allocated, and GTK positions
     * popovers before that, so it cannot flip them on its own. Correct the
     * placement here, and remember the height to place it correctly straight
     * away the next time. */
    self->last_height = gtk_widget_get_height (GTK_WIDGET (self));
    update_position (self, self->last_height);

    return G_SOURCE_REMOVE;
}

static void
nautilus_new_file_popover_init (NautilusNewFilePopover *self)
{
    gtk_widget_init_template (GTK_WIDGET (self));
}

static void
nautilus_new_file_popover_finalize (GObject *object)
{
    NautilusNewFilePopover *self = NAUTILUS_NEW_FILE_POPOVER (object);

    g_clear_object (&self->directory);

    G_OBJECT_CLASS (nautilus_new_file_popover_parent_class)->finalize (object);
}

static void
nautilus_new_file_popover_class_init (NautilusNewFilePopoverClass *klass)
{
    GObjectClass *oclass = G_OBJECT_CLASS (klass);
    GtkWidgetClass *wclass = GTK_WIDGET_CLASS (klass);

    oclass->finalize = nautilus_new_file_popover_finalize;

    gtk_widget_class_set_template_from_resource (wclass,
                                                 "/org/gnome/nautilus/ui/nautilus-new-file-popover.ui");

    gtk_widget_class_bind_template_callback (wclass, on_closed);
    gtk_widget_class_bind_template_callback (wclass, on_name_accepted);
    gtk_widget_class_bind_template_callback (wclass, nautilus_filename_validator_validate);
    gtk_widget_class_bind_template_callback (wclass, nautilus_filename_validator_try_accept);

    gtk_widget_class_bind_template_child (wclass, NautilusNewFilePopover, validator);
    gtk_widget_class_bind_template_child (wclass, NautilusNewFilePopover, name_entry);
}

GtkWidget *
nautilus_new_file_popover_new (void)
{
    return g_object_new (NAUTILUS_TYPE_NEW_FILE_POPOVER, NULL);
}

void
nautilus_new_file_popover_show_for_directory (NautilusNewFilePopover *self,
                                              NautilusDirectory      *directory,
                                              GdkRectangle           *pointing_to,
                                              NautilusNewFileCallback callback,
                                              gpointer                callback_data)
{
    g_return_if_fail (NAUTILUS_IS_NEW_FILE_POPOVER (self));
    g_return_if_fail (NAUTILUS_IS_DIRECTORY (directory));

    reset_state (self);

    self->directory = g_object_ref (directory);
    self->callback = callback;
    self->callback_data = callback_data;

    nautilus_filename_validator_set_containing_directory (self->validator, directory);
    nautilus_filename_validator_set_target_is_folder (self->validator, FALSE);

    gtk_editable_set_text (GTK_EDITABLE (self->name_entry), "");
    gtk_editable_set_width_chars (GTK_EDITABLE (self->name_entry), NEW_FILE_ENTRY_MIN_CHARS);

    self->has_pointing_to = pointing_to != NULL;

    if (pointing_to != NULL)
    {
        self->pointing_to = *pointing_to;

        update_position (self, self->last_height);
        gtk_popover_set_pointing_to (GTK_POPOVER (self), pointing_to);
    }

    gtk_popover_popup (GTK_POPOVER (self));

    self->settle_id = g_timeout_add (16, settle_cb, self);
    gtk_widget_grab_focus (self->name_entry);
}
