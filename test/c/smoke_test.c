#define RLGUI_IMPLEMENTATION
#include <rlgui.h>
#include <stddef.h>

int main(void) {
    RLGuiContext *context = rlgui_create();
    if (context == NULL) {
        return 1;
    }

    rlgui_destroy(context);
    return 0;
}
