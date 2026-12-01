/* Copyright (C) 2011-2013 by rickyrockrat <gpib at rickyrockrat dot net>
 *
 * This file is part of Parcellite.
 *
 * Parcellite is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * Parcellite is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

/** \file ******************************************************************
\n\b File:        attr_list.c
\n\b Author:      Doug Springer
\n\b Company:     DNK Designs Inc.
\n\b Date:        01/09/2013  9:22 pm
\n\b Description: General attribute changing and list manipulation routines.
*/ /************************************************************************
*/

#include "parcellite.h"
/***************************************************************************/
/** Get the underline on the given lable, or allocate new one.
\n\b Arguments:
\n\b Returns:
****************************************************************************/
PangoAttrInt *get_underline_attr(GtkLabel *label)
{
	PangoAttrList *attrs=gtk_label_get_attributes (label);
	PangoAttribute *attr;
	
  if (NULL == attrs){/**no existing list. Add one  */
		/*attrs = pango_attr_list_new (); 
		attr=NULL;*/
		return(NULL);
	}else{ /**grab attribte, if there is one.  */
		PangoAttrIterator* iter;
		iter=pango_attr_list_get_iterator(attrs);
		attr=pango_attr_iterator_get (iter,PANGO_ATTR_UNDERLINE);
		pango_attr_iterator_destroy(iter);	
	}
	return (PangoAttrInt *)attr;
}
/***************************************************************************/
/** Returns 0 if not strikethrough, 1 if it is.
\n\b Arguments:
\n\b Returns:
****************************************************************************/
gboolean is_underline(GtkLabel *label)
{
	PangoAttrInt *strike=get_underline_attr(label);
	if(NULL == strike || strike->value == FALSE)
		return FALSE;
	return TRUE;
}

/***************************************************************************/
/** Set the strike through on/off. Create a new strike through and/or attr
list.
\n\b Arguments:
\n\b Returns:
****************************************************************************/
void set_underline(GtkLabel *label, gboolean mode)
{
	PangoAttrInt *strike;
	PangoAttrList *attrs;
	
	strike=get_underline_attr(label);
	if(NULL ==(attrs=gtk_label_get_attributes (label)) )
		attrs = pango_attr_list_new ();
	
	/** printf("strike=%p attrs=%p\n",strike,attrs);	fflush(NULL);*/
	if(NULL ==strike || strike->value != mode){
		PangoAttribute *attr=pango_attr_underline_new(mode);
		pango_attr_list_change (attrs, attr);
		gtk_label_set_attributes (label, attrs);
	}
}
/***************************************************************************/
/** Get the strikethrough on the given lable, or allocate new one.
\n\b Arguments:
\n\b Returns:
****************************************************************************/
PangoAttrInt *get_strikethrough_attr(GtkLabel *label)
{
	PangoAttrList *attrs=gtk_label_get_attributes (label);
	PangoAttribute *attr;
	
  if (NULL == attrs){/**no existing list. Add one  */
		/*attrs = pango_attr_list_new (); 
		attr=NULL;*/
		return(NULL);
	}else{ /**grab attribte, if there is one.  */
		PangoAttrIterator* iter;
		iter=pango_attr_list_get_iterator(attrs);
		attr=pango_attr_iterator_get (iter,PANGO_ATTR_STRIKETHROUGH);
		pango_attr_iterator_destroy(iter);	
	}
	if(0 && NULL == attr){ /**No existing strikethrough. Add the attribute.  */
		attr=pango_attr_strikethrough_new(FALSE);
		pango_attr_list_change (attrs, attr);
		gtk_label_set_attributes (label, attrs);
	}
	return (PangoAttrInt *)attr;
}

/***************************************************************************/
/** Returns 0 if not strikethrough, 1 if it is.
\n\b Arguments:
\n\b Returns:
****************************************************************************/
gboolean is_strikethrough(GtkLabel *label)
{
	PangoAttrInt *strike=get_strikethrough_attr(label);
	if(NULL == strike || strike->value == FALSE)
		return FALSE;
	return TRUE;
}

/***************************************************************************/
/** Set the strike through on/off. Create a new strike through and/or attr
list.
\n\b Arguments:
\n\b Returns:
****************************************************************************/
void set_strikethrough(GtkLabel *label, gboolean mode)
{
	PangoAttrInt *strike;
	PangoAttrList *attrs;
	
	strike=get_strikethrough_attr(label);
	if(NULL ==(attrs=gtk_label_get_attributes (label)) )
		attrs = pango_attr_list_new ();
	
	/** printf("strike=%p attrs=%p\n",strike,attrs);	fflush(NULL);*/
	if(NULL ==strike || strike->value != mode){
		PangoAttribute *attr=pango_attr_strikethrough_new(mode);
		pango_attr_list_change (attrs, attr);
		gtk_label_set_attributes (label, attrs);
	}
}
/* Resolve the record in the current list. A copy can replace its GList link. */
GList *history_menu_element(GtkWidget *item)
{
    gpointer record = g_object_get_data(G_OBJECT(item), "history-record");
    const gchar *text = g_object_get_data(G_OBJECT(item), "history-text");
    GList *element = record ? g_list_find(history_list, record) : NULL;

    if (element && g_strcmp0(((struct history_item *)element->data)->text, text) == 0)
        return element;
    return NULL;
}

void remove_deleted_items(struct history_info *h)
{
    GList *i;
    if (!h || !h->delete_list)
        return;

    g_mutex_lock(&hist_lock);
    for (i = h->delete_list; i; i = i->next) {
        GList *element = history_menu_element(i->data);
        if (element) {
            g_free(element->data);
            history_list = g_list_delete_link(history_list, element);
        }
    }
    g_mutex_unlock(&hist_lock);
    g_list_free_full(h->delete_list, g_object_unref);
    h->delete_list = NULL;
    if (get_pref_int32("save_history"))
        save_history();
}

void handle_marking(struct history_info *h, GtkWidget *item, gint which)
{
    GList *element = history_menu_element(item);
    GtkLabel *label;

    if (!element)
        return;
    label = GTK_LABEL(gtk_bin_get_child(GTK_BIN(item)));
    if (which == OPERATE_DELETE) {
        GList *marked = g_list_find(h->delete_list, item);
        set_strikethrough(label, marked == NULL);
        if (marked) {
            h->delete_list = g_list_delete_link(h->delete_list, marked);
            g_object_unref(item);
        } else {
            h->delete_list = g_list_prepend(h->delete_list, g_object_ref(item));
        }
    } else if (which == OPERATE_PERSIST) {
        struct history_item *record = element->data;
        record->flags ^= CLIP_TYPE_PERSISTENT;
        h->change_flag |= CLIP_TYPE_PERSISTENT;
        set_underline(label, !is_underline(label));
    }
}
