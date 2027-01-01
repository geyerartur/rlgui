#define RLGUI_IMPLEMENTATION
#include <rlgui.h>
#include <stddef.h>

int main(void) {
    RlGui *gui = rlgui_create();
    if (gui == NULL) {
        return 1;
    }

    RLGuiId screen = rlgui_screen_create(gui);
    if (screen.index == RLGUI_INVALID_INDEX) {
        rlgui_destroy(gui);
        return 2;
    }

    RLGuiId panel = rlgui_panel_create(gui,
                                       screen,
                                       (RLGuiVector2){.x = 10.0f, .y = 20.0f},
                                       (RLGuiVector2){.x = 200.0f, .y = 100.0f},
                                       (RLGuiColor){.r = 30, .g = 40, .b = 50, .a = 255});
    if (panel.index == RLGUI_INVALID_INDEX) {
        rlgui_destroy(gui);
        return 3;
    }

    RLGuiId child_panel = rlgui_panel_create(gui,
                                             panel,
                                             (RLGuiVector2){.x = 5.0f, .y = 5.0f},
                                             (RLGuiVector2){.x = 80.0f, .y = 40.0f},
                                             (RLGuiColor){.r = 60, .g = 70, .b = 80, .a = 255});
    if (child_panel.index == RLGUI_INVALID_INDEX) {
        rlgui_destroy(gui);
        return 4;
    }

    rlgui_panel_destroy(gui, panel);
    rlgui_panel_destroy(gui, panel);

    RLGuiId stale_parent_child = rlgui_panel_create(gui,
                                                    panel,
                                                    (RLGuiVector2){.x = 0.0f, .y = 0.0f},
                                                    (RLGuiVector2){.x = 10.0f, .y = 10.0f},
                                                    (RLGuiColor){.r = 0, .g = 0, .b = 0, .a = 255});
    if (stale_parent_child.index != RLGUI_INVALID_INDEX) {
        rlgui_destroy(gui);
        return 5;
    }

    RLGuiId replacement_panel =
        rlgui_panel_create(gui,
                           screen,
                           (RLGuiVector2){.x = 0.0f, .y = 0.0f},
                           (RLGuiVector2){.x = 100.0f, .y = 60.0f},
                           (RLGuiColor){.r = 10, .g = 20, .b = 30, .a = 255});
    if (replacement_panel.index == RLGUI_INVALID_INDEX) {
        rlgui_destroy(gui);
        return 6;
    }

    rlgui_destroy(gui);
    return 0;
}
