// Entia — editor de diagramas entidad-relación
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

#ifndef EMBEDDED_FONTS_H
#define EMBEDDED_FONTS_H

// Datos de las fuentes incrustadas en el ejecutable.
// El archivo .c correspondiente lo genera CMake a partir de assets/fonts/.
extern const unsigned char font_inter_regular[];
extern const unsigned int  font_inter_regular_size;

extern const unsigned char font_arimo_regular[];
extern const unsigned int  font_arimo_regular_size;

extern const unsigned char font_arimo_bold[];
extern const unsigned int  font_arimo_bold_size;

#endif
