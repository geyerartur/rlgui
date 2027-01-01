#ifndef RLGUI_H
#define RLGUI_H

#include <stdint.h>

typedef struct RlGui RlGui;

typedef enum { RLGUI_ID_SCREEN = 1, RLGUI_ID_WIDGET = 2 } RLGuiIdKind;

typedef struct RLGuiId {
    RLGuiIdKind kind;
    uint32_t index;
    uint32_t generation;
} RLGuiId;

typedef struct {
    float x;
    float y;
} RLGuiVector2;

typedef struct {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} RLGuiColor;

#define RLGUI_INVALID_INDEX UINT32_MAX

RlGui *rlgui_create(void);
// NOTE: not yet implemented
void rlgui_destroy(RlGui *gui);

/* Draws the active screen using raylib. Call between BeginDrawing/EndDrawing. */
void rlgui_render(RlGui *gui);

RLGuiId rlgui_screen_create(RlGui *gui);

/* Creates a panel under a screen or another panel. Returns an invalid ID on failure. */
RLGuiId rlgui_panel_create(RlGui *gui,
                           RLGuiId parent,
                           RLGuiVector2 position,
                           RLGuiVector2 size,
                           RLGuiColor background_color);

/* Destroys a panel and its descendants. Invalid IDs are ignored. */
void rlgui_panel_destroy(RlGui *gui, RLGuiId panel);

#endif /* RLGUI_H */