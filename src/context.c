#include "internal.h"

#include <stdlib.h>

RLGuiContext *rlgui_create(void) {
    RLGuiContext *ctx = calloc(1, sizeof(*ctx));
    if (ctx == NULL) {
        return NULL;
    }

    ctx->active_screen.index = UINT32_MAX;

    return ctx;
}

void rlgui_destroy(RLGuiContext *ctx) {
    if (ctx == NULL) {
        return;
    }

    if (ctx->screens.slots != NULL) {
        for (size_t i = 0; i < ctx->screens.count; ++i) {
            free(ctx->screens.slots[i].screen.widgets);
        }
    }

    free(ctx->screens.slots);
    free(ctx);
}