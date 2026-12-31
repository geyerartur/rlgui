#include "internal.h"

#if defined(__has_include)
    #if __has_include(<raylib.h>)
        #include <raylib.h>
        #define RLGUI_HAS_RAYLIB 1
    #endif
#endif

#ifndef RLGUI_HAS_RAYLIB
    #define RLGUI_HAS_RAYLIB 0
#endif

static RLGuiWidget *rlgui_render_get_widget(RlGui *gui, RLGuiId id) {
    if (id.kind != RLGUI_ID_WIDGET || id.index >= gui->widget_count) {
        return NULL;
    }

    RLGuiWidget *widget = gui->widgets[id.index];
    if (widget == NULL || widget->id.generation != id.generation) {
        return NULL;
    }
    return widget;
}

static void
rlgui_render_widget(RlGui *gui, RLGuiId widget_id, float parent_x, float parent_y, size_t depth) {
    if (depth >= gui->widget_count) {
        return;
    }

    RLGuiWidget *widget = rlgui_render_get_widget(gui, widget_id);
    if (widget == NULL || !widget->visible) {
        return;
    }

    float x = parent_x + widget->position.x;
    float y = parent_y + widget->position.y;

#if RLGUI_HAS_RAYLIB
    if (widget->kind == RLGUI_WIDGET_PANEL) {
        DrawRectangleRec((Rectangle){x, y, widget->size.x, widget->size.y},
                         (Color){widget->data.panel.background_color.r,
                                 widget->data.panel.background_color.g,
                                 widget->data.panel.background_color.b,
                                 widget->data.panel.background_color.a});
    } else if (widget->kind == RLGUI_WIDGET_LABEL) {
        if (widget->data.label.text != NULL && widget->data.label.font_size > 0) {
            DrawText(widget->data.label.text,
                     (int)x,
                     (int)y,
                     widget->data.label.font_size,
                     (Color){widget->data.label.text_color.r,
                             widget->data.label.text_color.g,
                             widget->data.label.text_color.b,
                             widget->data.label.text_color.a});
        }
    }
#endif

    RLGuiId child_id = widget->first_child;
    for (size_t visited = 0; visited < gui->widget_count && child_id.index != RLGUI_INVALID_INDEX;
         visited++) {
        RLGuiWidget *child = rlgui_render_get_widget(gui, child_id);
        if (child == NULL) {
            break;
        }

        RLGuiId next_sibling = child->next_sibling;
        rlgui_render_widget(gui, child_id, x, y, depth + 1);
        child_id = next_sibling;
    }
}

void rlgui_render(RlGui *gui) {
    if (gui == NULL || gui->active_screen.kind != RLGUI_ID_SCREEN
        || gui->active_screen.index >= gui->screen_count) {
        return;
    }

    RLGuiScreen *screen = &gui->screens[gui->active_screen.index];
    if (screen->id.generation != gui->active_screen.generation
        || screen->root_widget_id.index == RLGUI_INVALID_INDEX) {
        return;
    }

    rlgui_render_widget(gui, screen->root_widget_id, 0.0f, 0.0f, 0);
}