#ifndef RLGUI_INTERNAL_H
#define RLGUI_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    float x;
    float y;
    float width;
    float height;
} UiRect;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} UiColor;

typedef struct {
    float x;
    float y;
} UiVec2;

typedef struct {
    uint32_t index;
    uint32_t generation;
} UiScreenId;

typedef struct {
    uint32_t index;
    uint32_t generation;
} UiWidgetId;

typedef enum {
    WIDGET_PANEL,
    WIDGET_BUTTON,
    WIDGET_LABEL,
    WIDGET_CHECKBOX,
    WIDGET_SLIDER,
    WIDGET_TEXT_INPUT
} WidgetType;

typedef struct Widget {
    WidgetType type;

    UiWidgetId id;
    UiWidgetId parent;

    UiRect bounds;

    bool visible;
    bool enabled;

    union {
        struct {
            UiColor background;
            float border_radius;
        } panel;

        struct {
            const char *text;
            UiColor background;
            UiColor text_color;
            void (*on_click)(UiWidgetId);
        } button;

        struct {
            const char *text;
            UiColor text_color;
            int font_size;
        } label;

        struct {
            const char *text;
            bool checked;
        } checkbox;

        struct {
            float value;
            float min;
            float max;
        } slider;

        struct {
            char *text;
            size_t capacity;
            size_t length;
        } text_input;
    } data;
} Widget;

typedef struct {
    Widget widget;
    uint32_t generation;
    bool alive;
} WidgetSlot;

typedef struct {
    UiScreenId id;

    UiWidgetId root;

    UiWidgetId *widgets;
    size_t widget_count;
    size_t widget_capacity;

    bool visible;
    bool enabled;

    bool layout_dirty;
} Screen;

typedef struct {
    Screen screen;
    uint32_t generation;
    bool alive;
} UiScreenSlot;

typedef struct {
    UiScreenSlot *slots;
    size_t count;
    size_t capacity;
} UiScreenPool;

typedef struct RLGuiContext {
    UiScreenPool screens;
    UiScreenId active_screen;
} RLGuiContext;

#endif