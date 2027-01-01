#include "internal.h"

#include <stdlib.h>

RlGui *rlgui_create(void) {
    RlGui *gui = calloc(1, sizeof(*gui));
    if (gui == NULL) {
        return NULL;
    }

    gui->active_screen =
        (RLGuiId){.kind = RLGUI_ID_SCREEN, .index = RLGUI_INVALID_INDEX, .generation = 0};

    pool_init(&gui->widget_pool, sizeof(RLGuiWidget), 64);

    return gui;
}

void rlgui_destroy(RlGui *gui) {
    if (gui == NULL) {
        return;
    }

    pool_destroy(&gui->widget_pool);
    free((void *)gui->widgets);
    if (gui->screen_capacity > 0) {
        free(gui->screens); // NOLINT(clang-analyzer-unix.Malloc): NULL or realloc-owned storage.
    }
    free(gui);
}