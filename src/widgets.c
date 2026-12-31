#include "internal.h"

#include <stdlib.h>
#include <string.h>

static RLGuiId rlgui_invalid_widget_id(void) {
    return (RLGuiId){.kind = RLGUI_ID_WIDGET, .index = RLGUI_INVALID_INDEX, .generation = 0};
}

static bool rlgui_grow_widgets(RlGui *gui) {
    if (gui->widget_capacity > SIZE_MAX / 2) {
        return false;
    }

    size_t new_capacity = gui->widget_capacity == 0 ? 64 : gui->widget_capacity * 2;
    if (new_capacity > SIZE_MAX / sizeof(*gui->widgets)) {
        return false;
    }

    RLGuiWidget **widgets =
        (RLGuiWidget **)realloc((void *)gui->widgets, new_capacity * sizeof(*widgets));
    if (widgets == NULL) {
        return false;
    }

    gui->widgets = widgets;
    gui->widget_capacity = new_capacity;
    return true;
}

static RLGuiWidget *rlgui_get_widget(RlGui *gui, RLGuiId id) {
    if (id.kind != RLGUI_ID_WIDGET || id.index >= gui->widget_count) {
        return NULL;
    }

    RLGuiWidget *widget = gui->widgets[id.index];
    if (widget == NULL || widget->id.generation != id.generation) {
        return NULL;
    }
    return widget;
}

static RLGuiScreen *rlgui_get_screen(RlGui *gui, RLGuiId id) {
    if (id.kind != RLGUI_ID_SCREEN || id.index >= gui->screen_count) {
        return NULL;
    }

    RLGuiScreen *screen = &gui->screens[id.index];
    return screen->id.generation == id.generation ? screen : NULL;
}

RLGuiId rlgui_panel_create(RlGui *gui,
                           RLGuiId parent_id,
                           RLGuiVector2 position,
                           RLGuiVector2 size,
                           RLGuiColor background_color) {
    if (gui == NULL || gui->widget_count >= UINT32_MAX) {
        return rlgui_invalid_widget_id();
    }

    RLGuiScreen *parent_screen = rlgui_get_screen(gui, parent_id);
    RLGuiWidget *parent_widget = parent_screen == NULL ? rlgui_get_widget(gui, parent_id) : NULL;

    if (parent_screen != NULL) {
        if (parent_screen->root_widget_id.index != RLGUI_INVALID_INDEX) {
            return rlgui_invalid_widget_id();
        }
    } else if (parent_widget == NULL || parent_widget->kind != RLGUI_WIDGET_PANEL) {
        return rlgui_invalid_widget_id();
    }

    if (gui->widget_count >= gui->widget_capacity && !rlgui_grow_widgets(gui)) {
        return rlgui_invalid_widget_id();
    }

    RLGuiWidget *widget = pool_acquire(&gui->widget_pool);
    if (widget == NULL) {
        return rlgui_invalid_widget_id();
    }

    memset(widget, 0, sizeof(*widget));
    uint32_t index = (uint32_t)gui->widget_count;
    RLGuiId widget_id = {.kind = RLGUI_ID_WIDGET, .index = index, .generation = 1};
    *widget = (RLGuiWidget){
        .kind = RLGUI_WIDGET_PANEL,
        .id = widget_id,
        .parent = parent_id,
        .first_child = {RLGUI_ID_WIDGET, RLGUI_INVALID_INDEX, 0},
        .last_child = {RLGUI_ID_WIDGET, RLGUI_INVALID_INDEX, 0},
        .next_sibling = {RLGUI_ID_WIDGET, RLGUI_INVALID_INDEX, 0},
        .prev_sibling = {RLGUI_ID_WIDGET, RLGUI_INVALID_INDEX, 0},
        .position = position,
        .size = size,
        .visible = true,
        .enabled = true,
        .data.panel = {.position = position, .size = size, .background_color = background_color}};

    gui->widgets[index] = widget;
    gui->widget_count++;

    if (parent_screen != NULL) {
        parent_screen->root_widget_id = widget_id;
    } else {
        widget->prev_sibling = parent_widget->last_child;
        if (parent_widget->last_child.index == RLGUI_INVALID_INDEX) {
            parent_widget->first_child = widget_id;
        } else {
            RLGuiWidget *previous_sibling = rlgui_get_widget(gui, parent_widget->last_child);
            if (previous_sibling != NULL) {
                previous_sibling->next_sibling = widget_id;
            }
        }
        parent_widget->last_child = widget_id;
    }

    return widget_id;
}

static void rlgui_widget_destroy_subtree(RlGui *gui, RLGuiId widget_id) {
    RLGuiWidget *widget = rlgui_get_widget(gui, widget_id);
    if (widget == NULL) {
        return;
    }

    while (widget->first_child.index != RLGUI_INVALID_INDEX) {
        RLGuiId child_id = widget->first_child;
        if (rlgui_get_widget(gui, child_id) == NULL) {
            widget->first_child = rlgui_invalid_widget_id();
            widget->last_child = rlgui_invalid_widget_id();
            break;
        }
        rlgui_widget_destroy_subtree(gui, child_id);
    }

    if (widget->parent.kind == RLGUI_ID_SCREEN) {
        RLGuiScreen *parent_screen = rlgui_get_screen(gui, widget->parent);
        if (parent_screen != NULL && parent_screen->root_widget_id.index == widget_id.index
            && parent_screen->root_widget_id.generation == widget_id.generation) {
            parent_screen->root_widget_id = rlgui_invalid_widget_id();
        }
    } else {
        RLGuiWidget *parent_widget = rlgui_get_widget(gui, widget->parent);
        if (parent_widget != NULL) {
            if (widget->prev_sibling.index == RLGUI_INVALID_INDEX) {
                parent_widget->first_child = widget->next_sibling;
            } else {
                RLGuiWidget *previous_sibling = rlgui_get_widget(gui, widget->prev_sibling);
                if (previous_sibling != NULL) {
                    previous_sibling->next_sibling = widget->next_sibling;
                }
            }

            if (widget->next_sibling.index == RLGUI_INVALID_INDEX) {
                parent_widget->last_child = widget->prev_sibling;
            } else {
                RLGuiWidget *next_sibling = rlgui_get_widget(gui, widget->next_sibling);
                if (next_sibling != NULL) {
                    next_sibling->prev_sibling = widget->prev_sibling;
                }
            }
        }
    }

    gui->widgets[widget_id.index] = NULL;
    pool_release(&gui->widget_pool, widget);
}

void rlgui_panel_destroy(RlGui *gui, RLGuiId panel_id) {
    if (gui == NULL) {
        return;
    }

    RLGuiWidget *panel = rlgui_get_widget(gui, panel_id);
    if (panel == NULL || panel->kind != RLGUI_WIDGET_PANEL) {
        return;
    }

    rlgui_widget_destroy_subtree(gui, panel_id);
}
