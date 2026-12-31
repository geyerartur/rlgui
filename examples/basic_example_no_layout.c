#include <raylib.h>
#include <rlgui.h>
#include <stdbool.h>

/*
2026.12.31 21:11
First ever use of rlgui.
No layout system present at the moment, so the text looks scuffed.
*/

static bool is_invalid_id(RLGuiId id) {
    return id.index == RLGUI_INVALID_INDEX;
}

int main(void) {
    const int window_width = 960;
    const int window_height = 600;

    InitWindow(window_width, window_height, "rlgui - basic example");
    if (!IsWindowReady()) {
        return 1;
    }
    SetTargetFPS(60);

    int exit_code = 0;
    RlGui *gui = rlgui_create();
    if (gui == NULL) {
        exit_code = 1;
        goto cleanup;
    }

    RLGuiId screen = rlgui_screen_create(gui);
    if (is_invalid_id(screen)) {
        exit_code = 1;
        goto cleanup;
    }

    RLGuiId root = rlgui_panel_create(gui,
                                      screen,
                                      (RLGuiVector2){.x = 48.0f, .y = 40.0f},
                                      (RLGuiVector2){.x = 864.0f, .y = 520.0f},
                                      (RLGuiColor){.r = 29, .g = 36, .b = 50, .a = 255});
    if (is_invalid_id(root)) {
        exit_code = 1;
        goto cleanup;
    }

    RLGuiId sidebar = rlgui_panel_create(gui,
                                         root,
                                         (RLGuiVector2){.x = 24.0f, .y = 72.0f},
                                         (RLGuiVector2){.x = 220.0f, .y = 400.0f},
                                         (RLGuiColor){.r = 42, .g = 53, .b = 71, .a = 255});
    RLGuiId card = rlgui_panel_create(gui,
                                      root,
                                      (RLGuiVector2){.x = 268.0f, .y = 96.0f},
                                      (RLGuiVector2){.x = 548.0f, .y = 260.0f},
                                      (RLGuiColor){.r = 42, .g = 53, .b = 71, .a = 255});
    if (is_invalid_id(sidebar) || is_invalid_id(card)) {
        exit_code = 1;
        goto cleanup;
    }

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground((Color){.r = 18, .g = 22, .b = 31, .a = 255});

        rlgui_render(gui);

        DrawText("rlgui", 88, 62, 28, RAYWHITE);
        DrawText("Basic retained-mode UI", 88, 108, 16, (Color){150, 165, 185, 255});
        DrawText("Navigation", 96, 142, 18, RAYWHITE);
        DrawText("Panels can contain other panels.", 96, 178, 14, (Color){190, 201, 218, 255});
        DrawText("Content panel", 340, 158, 22, RAYWHITE);
        DrawText(
            "The colored regions are rlgui panels.", 340, 198, 16, (Color){190, 201, 218, 255});
        DrawText("Text is drawn with raylib after rlgui_render().",
                 340,
                 228,
                 16,
                 (Color){190, 201, 218, 255});
        DrawText("Close the window to exit.", 340, 262, 14, (Color){150, 165, 185, 255});

        EndDrawing();
    }

cleanup:
    rlgui_destroy(gui);
    CloseWindow();
    return exit_code;
}
