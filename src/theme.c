#include "theme.h"

static const UiTheme LIGHT = {
    .windowBg    = { 222, 225, 230, 255 },
    .panel       = { 248, 248, 250, 255 },
    .panelBorder = { 200, 204, 210, 255 },
    .hover       = { 228, 232, 238, 255 },
    .canvasBg    = { 205, 209, 216, 255 },
    .text        = {  40,  42,  48, 255 },
    .textMuted   = { 110, 115, 125, 255 },
    .disabled    = { 175, 180, 188, 255 },
    .accent      = {  50, 110, 200, 255 },
    .unsaved     = { 200,  40,  40, 255 },
    .saved       = {  30, 140,  60, 255 },
    .iconFill    = { 238, 238, 238, 255 },
    .iconStroke  = {  30,  30,  35, 255 },
    .field       = { 255, 255, 255, 255 },
};

static const UiTheme DARK = {
    .windowBg    = {  30,  32,  37, 255 },
    .panel       = {  43,  46,  53, 255 },
    .panelBorder = {  64,  68,  77, 255 },
    .hover       = {  60,  64,  73, 255 },
    .canvasBg    = {  22,  24,  28, 255 },
    .text        = { 226, 229, 234, 255 },
    .textMuted   = { 150, 156, 166, 255 },
    .disabled    = {  96, 101, 111, 255 },
    .accent      = {  96, 156, 240, 255 },
    .unsaved     = { 240,  95,  95, 255 },
    .saved       = {  95, 205, 125, 255 },
    .iconFill    = {  72,  76,  86, 255 },
    .iconStroke  = { 222, 225, 230, 255 },
    .field       = {  28,  30,  35, 255 },
};

static const UiTheme *current = &LIGHT;

const UiTheme *ThemeGet(void)  { return current; }
void ThemeSetDark(bool dark)   { current = dark ? &DARK : &LIGHT; }
