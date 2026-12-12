# Entia — Mapa del código

Qué hace cada archivo de `src/`. Cada `.c` tiene su `.h` con lo que ofrece a los demás
(comentado); lo que solo usa él va dentro del `.c` como `static`.

## Arranque y bucle principal

| Archivo | Qué hace |
|---|---|
| `main.c` | Arranque y bucle de cada fotograma: pestañas, entrada, lienzo y dibujo. Reparte el trabajo entre los módulos de abajo |
| `appwindow.c` | La ventana: crearla a su tamaño, tamaño de la interfaz, título, cursor y cancelar el cierre |
| `idle.c` | Reposo: si no se toca nada, el bucle espera (casi no gasta) |
| `uiscale.c` | Tamaño de la interfaz (125 %, 150 %...): ratón, recorte y cámara en "unidades de interfaz" |

## El diagrama

| Archivo | Qué hace |
|---|---|
| `document.c` | El diagrama: símbolos y conexiones, recorridos, extremos, etiquetas, pruebas de clic |
| `shape.c` | Cada símbolo: forma, dibujo, contorno, caja visible, girar el triángulo ES |
| `connection.c` | Cada conexión: puntos de doblez, línea doble, punta de flecha |
| `page.c` | Tamaños de hoja (A5, A4, A3) y paso de milímetros a unidades |
| `textlayout.c` | Repartir el texto de un símbolo en líneas |
| `selection.c` | Lo seleccionado y lo que se le hace: mover, borrar, letra, tamaño, alinear, repartir... |
| `history.c` | Deshacer y rehacer (fotos del diagrama) |
| `clipboard.c` | Copiar, cortar, pegar y duplicar dentro de Entia |

## Herramientas del lienzo

| Archivo | Qué hace |
|---|---|
| `canvas.c` | La vista del lienzo (zoom, desplazamiento) y dibujar el diagrama |
| `selectiontool.c` | Seleccionar, mover, redimensionar, girar y doblar conexiones con el ratón |
| `placement.c` | Colocar un símbolo elegido en el panel |
| `connecttool.c` | Crear conexiones entre dos símbolos |
| `texteditor.c` | Escribir en un símbolo o en la etiqueta de una conexión |
| `shortcuts.c` | Atajos de teclado que cambian el diagrama o las preferencias |

## Interfaz

| Archivo | Qué hace |
|---|---|
| `ui.c` | Piezas comunes: paneles, barra de estado, avisos, ayudas, cortar texto |
| `theme.c` | Colores del modo claro y oscuro (y la transición entre ellos) |
| `fonts.c` | Letras de la interfaz (Inter) y de los diagramas (Arimo), incrustadas en el .exe |
| `gfx.c` | Dibujo auxiliar (polígonos, líneas discontinuas...) |
| `layout.c` | Zonas de la ventana (barra, panel, pestañas, lienzo, barra de estado) |
| `ribbon.c` | La barra de botones (Archivo, Inicio, Opciones, Ayuda y Extensiones): colocación, dibujo y clics |
| `actions.c` | Qué hace cada botón de la barra que cambia el diagrama o una preferencia |
| `palette.c` | Panel de símbolos (con su ayuda al dejar el ratón encima) |
| `tabstrip.c` | Fila de pestañas de diagramas (cerrar, +, arrastrar para reordenar) |
| `doctabs.c` | Los diagramas abiertos: uno por pestaña, con su historial, archivo y vista |
| `statustext.c` | Texto de la barra de estado |
| `notice.c` | Avisos temporales ("Guardado", "Exportado"...) |
| `textinput.c` | Campos de texto de una línea (zoom, letra, tamaño) |
| `scroll.c` | Rueda del ratón y touchpad |
| `recentmenu.c` | Lista desplegable de Recientes |
| `choicemenu.c` | Lista de los desplegables de las extensiones (pestaña Extensiones) |
| `about.c` | Ventana "Acerca de" y licencias |
| `help.c` | Ventana de atajos (F1), que es otra copia de Entia |
| `licenses.c` | Textos de las licencias de raylib, Inter y Arimo |

## Archivos y sistema

| Archivo | Qué hace |
|---|---|
| `docfile.c` | Leer y escribir el formato `.entia` (ver `FORMATO_ENTIA.md`) |
| `filestate.c` | Archivo de cada diagrama: guardar, guardar como, abrir, cambios sin guardar |
| `fileactions.c` | Botones y atajos de la pestaña Archivo: guardar, exportar, copiar como imagen |
| `opener.c` | Abrir diagramas por su ruta (Abrir, Recientes, soltar archivos, otra copia de Entia) |
| `recent.c` | Lista de recientes (`recientes.txt`) |
| `recovery.c` | Copias de recuperación si Entia se cierra de golpe |
| `export.c` | Exportar a PNG y PDF, y copiar como imagen |
| `pdf.c` | Escribir PDF vectoriales |
| `settings.c` | Preferencias (`entia.cfg`) |
| `platform.c` | Todo lo que depende del sistema (Windows / Linux): ventanas de abrir y guardar, rutas, procesos, una sola copia... |
| `extensions.c` | Cargar extensiones (ver `EXTENSIONES.md` y `entia_extension.h`); sus controles salen en la pestaña Extensiones |

## Cabeceras sin `.c`

| Archivo | Qué hace |
|---|---|
| `version.h` | Versión, autor y copyright |
| `entia_extension.h` | La interfaz que usan las extensiones |
| `embedded_fonts.h` | Las fuentes incrustadas (el `.c` lo genera CMake al compilar) |
