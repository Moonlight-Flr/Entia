#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "raylib.h"

void UiDrawPanel(Rectangle r, Color fill, Color border, float radius);
void UiDrawTopBar(Rectangle menu, Rectangle ribbon, int activeTab);
void UiDrawLeftPanel(Rectangle r);
void UiDrawDocArea(Rectangle tabs, Rectangle canvas, const char *fileName, bool saved);
void UiDrawStatusBar(Rectangle r, int zoomPercent);

#endif