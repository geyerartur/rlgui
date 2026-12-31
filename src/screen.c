#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "internal.h"



static bool rlgui_grow_screens(RlGui* gui)
{
    if (gui->screen_capacity > SIZE_MAX / 2)
        return false;

    size_t new_capacity =
        gui->screen_capacity == 0
            ? 4
            : gui->screen_capacity * 2;

    if (new_capacity > SIZE_MAX / sizeof(*gui->screens))
        return false;

    RLGuiScreen* screens = realloc(
        gui->screens,
        new_capacity * sizeof(*screens)
    );

    if (screens == NULL)
        return false;

    gui->screens = screens;
    gui->screen_capacity = new_capacity;

    return true;
}

RLGuiId rlgui_screen_create(RlGui *gui) {
    if (!gui) {
        return (RLGuiId){
            .kind = RLGUI_ID_SCREEN,
            .index = RLGUI_INVALID_INDEX,
            .generation = 0
        };
    }

    if (gui->screen_count >= UINT32_MAX) {
        return (RLGuiId){
            .kind = RLGUI_ID_SCREEN,
            .index = RLGUI_INVALID_INDEX,
            .generation = 0
        };
    }

    if (gui->screen_count >= gui->screen_capacity) {
        if (!rlgui_grow_screens(gui)) {
            return (RLGuiId){
                .kind = RLGUI_ID_SCREEN,
                .index = RLGUI_INVALID_INDEX,
                .generation = 0
            };
        }
    }

    size_t index = gui->screen_count;
    RLGuiScreen *screen = &gui->screens[index];
    *screen = (RLGuiScreen){
        .id = {
            .kind = RLGUI_ID_SCREEN,
            .index = (uint32_t)index,
            .generation = 1
        },
        .root_widget_id = {
            .kind = RLGUI_ID_WIDGET,
            .index = RLGUI_INVALID_INDEX,
            .generation = 0
        }
    };
    gui->screen_count++;

    if (gui->active_screen.index == RLGUI_INVALID_INDEX) {
        gui->active_screen = screen->id;
    }

    return screen->id;
}