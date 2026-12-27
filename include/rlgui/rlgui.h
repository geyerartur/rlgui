#ifndef RLGUI_H
#define RLGUI_H

typedef struct UIContext UIContext;

UIContext* rlgui_create(void);
void rlgui_destroy(UIContext* context);

#endif /* RLGUI_H */