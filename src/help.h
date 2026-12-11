#ifndef HELP_H
#define HELP_H

#include "raylib.h"

// ---------- Ventana de atajos (F1) ----------
// Es una ventana aparte, como cualquier otra: se puede mover fuera de Entia, poner en otra
// pantalla o al lado con la pantalla partida. Para ello Entia se lanza a sí mismo con
// "--atajos <número de proceso>,<pantalla>"; esa copia solo muestra la lista y se cierra sola
// si Entia se cierra. Sigue el modo claro u oscuro, y siempre se abre con su tamaño y sitio
// de partida (a la derecha de la pantalla donde está Entia).
#define HELP_WINDOW_ARG "--atajos"

// El "main" de esa copia: abre la ventana y vuelve al cerrarla
int   HelpWindowRun(unsigned parentPid, int monitor);

// ---------- Lista de atajos (igual que docs/ATAJOS.md) ----------
float HelpListHeight(float width);                 // alto total con ese ancho
void  HelpListDraw(Rectangle area, float scroll);  // dibuja lo que cae dentro de 'area'

#endif
