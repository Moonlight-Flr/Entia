// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#include <stdarg.h>
#include <stdio.h>
#include "notice.h"

#define NOTICE_SECONDS 5.0    // tiempo que se ve el aviso
#define NOTICE_FADE    0.35   // segundos que tarda en aparecer y en desvanecerse

static char      text[300];
static double    until = 0.0;
static ToastKind kindShown = TOAST_OK;

void NoticeShow(ToastKind kind, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    kindShown = kind;
    until     = GetTime() + NOTICE_SECONDS;
}

bool        NoticeVisible(void) { return GetTime() < until; }
const char *NoticeText(void)    { return text; }

void NoticeDraw(Rectangle canvas)
{
    double left = until - GetTime(), shown = NOTICE_SECONDS - left;
    if (left <= 0.0) return;
    double fadeIn  = (shown < NOTICE_FADE) ? shown / NOTICE_FADE : 1.0;
    double fadeOut = (left  < NOTICE_FADE) ? left  / NOTICE_FADE : 1.0;
    UiDrawToast(canvas, text, kindShown, (float)((fadeIn < fadeOut) ? fadeIn : fadeOut));
}

bool NoticeAnimating(void)
{
    double left = until - GetTime(), shown = NOTICE_SECONDS - left;
    return left > 0.0 && (shown < NOTICE_FADE || left < NOTICE_FADE);
}

double NoticeSecondsToChange(void)
{
    double left = until - GetTime();
    return (left > NOTICE_FADE) ? left - NOTICE_FADE : 1e9;
}
