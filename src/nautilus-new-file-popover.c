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
};

G_DEFINE_TYPE (NautilusNewFilePopover,
               nautilus_new_file_popover,
               GTK_TYPE_POPOVER)

static void
reset_state (NautilusNewFilePopover *self)
{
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

    reset_state (self);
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

static void
dump_bounds (GtkWidget *self,
             const char *when)
{
    GtkWidget *par = gtk_widget_get_parent (self);
    graphene_rect_t b = { 0 };

    if (par != NULL && gtk_widget_compute_bounds (self, par, &b))
    {
        g_printerr ("NEWFILE %s placed=%g,%g size=%gx%g parent_alloc=%dx%d halign=%d valign=%d\n",
                    when, b.origin.x, b.origin.y, b.size.width, b.size.height,
                    gtk_widget_get_width (par), gtk_widget_get_height (par),
                    (int) gtk_widget_get_halign (self), (int) gtk_widget_get_valign (self));
    }
    else
    {
        g_printerr ("NEWFILE %s unknown halign=%d valign=%d\n", when,
                    (int) gtk_widget_get_halign (self), (int) gtk_widget_get_valign (self));
    }
}

static gboolean
dump_bounds_idle (gpointer data)
{
    dump_bounds (GTK_WIDGET (data), "later");
    return G_SOURCE_REMOVE;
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

    if (pointing_to != NULL)
    {
        GtkWidget *par = gtk_widget_get_parent (GTK_WIDGET (self));
        g_printerr ("NEWFILE rect=%d,%d %dx%d parent=%s alloc=%dx%d\n",
                    pointing_to->x, pointing_to->y,
                    pointing_to->width, pointing_to->height,
                    par ? G_OBJECT_TYPE_NAME (par) : "(null)",
                    par ? gtk_widget_get_width (par) : -1,
                    par ? gtk_widget_get_height (par) : -1);
    }
    else
    {
        g_printerr ("NEWFILE no pointing rect\n");
    }

    gtk_popover_set_pointing_to (GTK_POPOVER (self), pointing_to);

    gtk_popover_popup (GTK_POPOVER (self));
    dump_bounds (GTK_WIDGET (self), "immediate");
    g_idle_add (dump_bounds_idle, self);
    gtk_widget_grab_focus (self->name_entry);
}
