#ifndef RLGUI_H
#define RLGUI_H

typedef struct RLGuiContext RLGuiContext;

RLGuiContext *rlgui_create(void);
void rlgui_destroy(RLGuiContext *context);

#endif /* RLGUI_H */