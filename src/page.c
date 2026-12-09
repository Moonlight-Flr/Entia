#include "page.h"

Vector2 PageGetSize(PageSize size)
{
    switch (size) {
        case PAGE_A5: return (Vector2){  794.0f,  559.0f };   // 210 x 148 mm
        case PAGE_A3: return (Vector2){ 1587.0f, 1123.0f };   // 420 x 297 mm
        case PAGE_A4:
        default:      return (Vector2){ 1123.0f,  794.0f };   // 297 x 210 mm
    }
}

const char *PageGetName(PageSize size)
{
    switch (size) {
        case PAGE_A5: return "A5";
        case PAGE_A3: return "A3";
        case PAGE_A4:
        default:      return "A4";
    }
}
