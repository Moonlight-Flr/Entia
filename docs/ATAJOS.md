# Entia — Atajos de teclado y ratón

Lista de trabajo con todos los atajos que tiene la app (o que tenemos reservados).
Sirve para no repetir ni pisar ninguno. La ventana de atajos de la app (F1) muestra lo mismo:
si se cambia algo aquí, hay que cambiarlo también en `src/help.c` (tabla SECTIONS).

Última actualización: pulido 2 (edición: flechas, restablecer, ajustar a la selección).

---

## Archivo

| Atajo | Acción |
|---|---|
| Ctrl + N | Diagrama nuevo, en una pestaña nueva |
| Ctrl + O | Abrir un diagrama .entia (en una pestaña nueva; si ya está abierto, va a su pestaña) |
| Ctrl + S | Guardar (la primera vez pregunta dónde) |
| Ctrl + Mayús + S | Guardar como |
| Ctrl + E | Exportar a PDF |
| Ctrl + Mayús + C | Copiar el diagrama como imagen (para pegarlo en Word, apuntes...) |
| Soltar archivos .entia sobre la ventana | Abrirlos (cada uno en su pestaña) |

## Pestañas

| Atajo | Acción |
|---|---|
| Ctrl + Tab / Ctrl + Mayús + Tab | Pestaña siguiente / anterior |
| Ctrl + W | Cerrar la pestaña (pregunta si hay cambios sin guardar) |
| Clic en la X de una pestaña, o botón central | Cerrarla |
| Clic en el + | Pestaña nueva (como mucho 8 abiertas) |
| Arrastrar una pestaña a un lado | Cambiarla de sitio |

## Herramientas

| Atajo | Acción |
|---|---|
| C | Herramienta cursor (seleccionar y mover). También cancela colocar o conectar |
| H | Herramienta mano (arrastrar el lienzo). También cancela colocar o conectar |
| Esc | Por orden: cancela colocar un símbolo → suelta el origen de la conexión → desactiva la herramienta de conexión → quita la selección |

## Lienzo y zoom

| Atajo | Acción |
|---|---|
| Rueda | Desplazar arriba y abajo |
| Mayús + rueda | Desplazar a los lados |
| Touchpad, dos dedos | Desplazar en cualquier dirección |
| Ctrl + rueda / pellizco en el touchpad | Zoom hacia el cursor |
| Botón central + arrastrar | Mover el lienzo (con cualquier herramienta) |
| Ctrl + 0 | Ajustar la hoja a la ventana |
| Ctrl + 1 | Ajustar a lo seleccionado (sin selección, a todo lo dibujado) |
| Doble clic en el % del zoom | Escribir el zoom a mano |

## Panel de símbolos

| Atajo | Acción |
|---|---|
| Arrastrar el borde derecho del panel | Cambiar su ancho (de 180 a 420 píxeles; se recuerda) |
| Doble clic en ese borde | Volver al ancho de siempre (250) |
| Dejar el ratón sobre un símbolo | Qué representa (ayuda) |

## Selección

| Atajo | Acción |
|---|---|
| Clic | Seleccionar un símbolo, una conexión o una etiqueta |
| Mayús + clic / Ctrl + clic | Añadir o quitar de la selección |
| Arrastrar en vacío | Recuadro de selección |
| Ctrl + A | Seleccionar todo |
| Supr | Borrar lo seleccionado |

## Portapapeles (fuera del texto)

| Atajo | Acción |
|---|---|
| Ctrl + C | Copiar los símbolos seleccionados (y las conexiones entre ellos) |
| Ctrl + X | Cortar |
| Ctrl + V | Pegar (cada vez un poco más desplazado; mantener pulsado repite) |
| Ctrl + D | Duplicar (sin tocar el portapapeles) |

## Mover, redimensionar y girar

| Atajo | Acción |
|---|---|
| Arrastrar un símbolo | Moverlo (con guías de alineación si el imán está activo) |
| Flechas | Mover lo seleccionado 1 mm (mantener pulsado repite) |
| Mayús + flechas | Mover lo seleccionado 5 mm |
| Arrastrar un punto de la esquina | Redimensionar manteniendo la proporción |
| Arrastrar un punto de un lado | Cambiar solo el ancho o solo el alto |
| Ctrl + arrastrar un punto | Redimensionar desde el centro (crecen los dos lados a la vez) |
| Arrastrar el punto de giro (triángulo ES) | Girar |
| Mayús al girar | Girar de 15° en 15° |
| I | Activar o desactivar el imán (guías y ángulos rectos) |
| G | Mostrar u ocultar la rejilla (los centros se ajustan a ella) |
| Alt mientras se arrastra | Anular el imán y la rejilla en ese momento |

## Conexiones (con una conexión seleccionada)

| Atajo | Acción |
|---|---|
| Arrastrar la línea | Mover ese tramo en paralelo (sin girarlo) |
| Arrastrar el rombo del centro de un tramo | Crear un doblez |
| Arrastrar un doblez | Moverlo |
| Doble clic en un doblez | Quitarlo |
| Arrastrar un extremo (círculo) | Deslizarlo por el borde del símbolo |
| Doble clic en un extremo | Volver a calcularlo automáticamente |
| O | Activar o desactivar el modo ortogonal |
| R | Restablecer: quitar los dobleces y dejar los extremos y la etiqueta automáticos |
| Doble clic en la línea / Enter / F2 | Escribir la etiqueta |
| Arrastrar la etiqueta | Moverla (queda unida a su línea) |

## Texto (símbolos y etiquetas)

| Atajo | Acción |
|---|---|
| Doble clic en un símbolo / Enter / F2 | Empezar a escribir (todo el texto queda seleccionado) |
| Enter | Terminar |
| Mayús + Enter | Nueva línea |
| Esc | Cancelar (vuelve el texto anterior) |
| Clic | Colocar el cursor |
| Doble clic | Seleccionar la palabra |
| Triple clic | Seleccionar todo el texto |
| Arrastrar | Seleccionar con el ratón |
| Mayús + clic | Ampliar la selección hasta ahí |
| ← → ↑ ↓ | Mover el cursor |
| Ctrl + ← → | Saltar de palabra en palabra |
| Inicio / Fin | Principio o final de la línea |
| Ctrl + Inicio / Fin | Principio o final del texto |
| Mayús + cualquiera de los anteriores | Ampliar la selección |
| Retroceso / Supr | Borrar (lo seleccionado o una letra) |
| Ctrl + Retroceso / Ctrl + Supr | Borrar la palabra anterior o la siguiente |
| Ctrl + A | Seleccionar todo el texto |
| Ctrl + C / Ctrl + X / Ctrl + V | Copiar, cortar y pegar |

## Ayuda

| Atajo | Acción |
|---|---|
| F1 | Abrir o cerrar la ventana de atajos (también con F1 o Esc dentro de ella) |
| Rueda, flechas, Re Pág / Av Pág, Inicio / Fin | Recorrer la ventana de atajos |

## Historial

| Atajo | Acción |
|---|---|
| Ctrl + Z | Deshacer (mantener pulsado repite) |
| Ctrl + Y / Ctrl + Mayús + Z | Rehacer |

---

## Reservados (aún sin hacer)

Previstos para pasos futuros. No usar para otra cosa.

| Atajo | Acción prevista |
|---|---|
| (ninguno por ahora) | |

## Teclas libres por ahora

A, B, D, E, F, J, K, L, M, N, P, Q, S, T, U, V, W, X, Y, Z (solas, sin Ctrl). Ocupadas: C, G, H, I, O, R.

Con Ctrl ya se usan: A, C, D, E, N, O, S, V, W, X, Y, Z, 0, 1 y Tab. (Ctrl + Mayús + 0 no sirve en Windows: lo reserva para cambiar el idioma del teclado.)
