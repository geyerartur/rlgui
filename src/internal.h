#ifndef RLGUI_INTERNAL_H
#define RLGUI_INTERNAL_H

#include "obj_pool.h"
#include "rlgui/rlgui.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    RLGUI_WIDGET_PANEL = 1,
    RLGUI_WIDGET_LABEL = 2,
    RLGUI_WIDGET_SLIDER = 3
} RLGuiWidgetKind;

typedef struct {
    RLGuiVector2 position;
    RLGuiVector2 size;

    RLGuiColor background_color;
} RLGuiPanel;

typedef struct {
    const char *text;
    RLGuiColor text_color;
    int font_size;
} RLGuiLabel;

typedef struct {
    const char *text;
    bool hovered;
    bool pressed;
    void (*on_click)(void *userdata);
    void *userdata;
} RLGuiButton;

typedef struct {
    RLGuiWidgetKind kind;

    RLGuiId id;
    RLGuiId parent;
    RLGuiId first_child;
    RLGuiId last_child;
    RLGuiId next_sibling;
    RLGuiId prev_sibling;

    RLGuiVector2 position;
    RLGuiVector2 size;

    bool visible;
    bool enabled;

    union {
        RLGuiPanel panel;
        RLGuiLabel label;
        RLGuiButton button;
    } data;
} RLGuiWidget;

typedef struct {
    RLGuiId id;
    RLGuiId root_widget_id;
} RLGuiScreen;

struct RlGui {
    RLGuiId active_screen;
    RLGuiScreen *screens;
    size_t screen_count;
    size_t screen_capacity;
    DynamicPool widget_pool;
    RLGuiWidget **widgets;
    size_t widget_count;
    size_t widget_capacity;
};

#endif