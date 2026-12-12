# Entia — Cómo hacer una extensión

Una extensión es una biblioteca de C (`extension.dll` en Windows, `extension.so` en Linux) en
su propia carpeta dentro de `extensiones/`, junto a `Entia.exe`.

## Lo mínimo

1. Copia `src/entia_extension.h` en tu proyecto. Es lo único que necesitas de Entia (solo C
   estándar: ni raylib ni nada más). Está comentado campo a campo.
2. Exporta una única función:

```c
#include "entia_extension.h"

static const EntiaHost *host;

static void Frame(const EntiaFrame *f, EntiaOverlay *overlay)
{
    // cada fotograma: f->time, f->dt, f->userActive...
    // para mostrar una imagen en el centro, rellena overlay (píxeles RGBA)
}

static const EntiaExtension EXTENSION = {
    .api = ENTIA_EXTENSION_API, .name = "Mi extensión", .version = "1.0",
    .author = "Yo", .description = "Qué hace, en una frase",
    .frame = Frame,
};

ENTIA_EXPORT const EntiaExtension *EntiaExtensionLoad(const EntiaHost *h)
{
    if (h->api < ENTIA_EXTENSION_API) return NULL;   // Entia demasiado antiguo para esta extensión
    host = h;
    return &EXTENSION;
}
```

3. Compílala como biblioteca compartida llamada exactamente `extension` (sin el prefijo `lib`):

```cmake
add_library(extension SHARED src/mi_extension.c)
set_target_properties(extension PROPERTIES PREFIX "" OUTPUT_NAME "extension" C_VISIBILITY_PRESET hidden)
```

## Dónde salen sus controles

En la pestaña **Extensiones** de Entia, a la derecha de Ayuda. Esa pestaña solo aparece si hay
alguna extensión instalada. Cada extensión tiene su grupo: su nombre (`name`) a la izquierda y
después sus interruptores, sus desplegables y sus ajustes numéricos, con una línea que lo separa
del grupo siguiente.

## Lo que puede hacer (versión 2 de la interfaz)

- **Cada fotograma** (`frame`): sabe el tiempo, el tamaño de la ventana, dónde está el lienzo y
  si se está usando Entia. El tamaño de la ventana, el lienzo y `drawWidth`/`drawHeight` van
  siempre en **píxeles reales** de la ventana, aunque la interfaz esté ampliada (125 %, 150 %...).
- **Mostrar una imagen** en el centro del lienzo, encima de todo y sin tapar los clics, con una
  sombra suave (`EntiaOverlay`: píxeles RGBA, tamaño, transparencia y, si se quiere, tamaño en
  pantalla). Nunca se sale del lienzo. Cambia `serial` cuando cambien los píxeles, para que
  Entia no los vuelva a subir cada fotograma.
- **Interruptores** (hasta 4 por extensión): Entia los cambia al pulsarlos
  y avisa con `onToggle`. Guardarlos entre sesiones es cosa de la extensión (por ejemplo, en un
  archivo dentro de `host->folder`).
- **Ajustes numéricos** (hasta 2 por extensión): su nombre y debajo
  `[−] valor [+]` (mantener pulsado repite). Entia respeta `min`, `max` y `step`, y avisa con
  `onNumber`.
- **Desplegables** (desde la versión 2; hasta 2 por extensión, de 2 a 8 opciones): su nombre y
  debajo la opción elegida; al pulsarlo se abre la lista. Para elegir una entre varias que se
  excluyen (por ejemplo «En orden / Al azar / Un solo GIF»), mejor que varios interruptores.
  Al elegir una opción (también la que ya estaba), Entia llama a `onChoice(índice, opción)`:
  si devuelve 1, la acepta (cambia `selected` y cierra la lista); si devuelve 0, la rechaza y
  la lista sigue abierta (por ejemplo, si para esa opción la extensión abre una ventana de
  elegir archivo y se cancela).
  Esc o un clic fuera cierran la lista sin cambiar nada.
- **Controles no disponibles** (desde la versión 2): con `isEnabled(tipo, índice)` la extensión
  dice qué controles se pueden usar ahora (`ENTIA_CONTROL_TOGGLE`, `_NUMBER` o `_CHOICE`, y su
  número entre los de ese tipo). Los que no, salen en gris y no se pueden pulsar; por ejemplo,
  el tamaño mientras la extensión está apagada. Se pregunta en cada fotograma: debe ser rápido.
- **Avisos** abajo en el lienzo: `host->notice(texto, 0)` (✓ verde) o `host->notice(texto, 1)`
  (triángulo ámbar).
- **Cargar imágenes** (GIF animados, PNG...): `host->loadImage` y `host->freeImage` (sin
  límites propios: la extensión decide qué tamaños acepta). Agitar y Suspensión usan en su lugar
  su propio lector de GIF (`gifdecode.c`), con límites y avisos.
- **La ventana** (`host->window`, el HWND en Windows), por ejemplo para escuchar sus mensajes.
  Si se cambia su función de ventana, hay que dejarla como estaba en `shutdown`: después,
  Entia suelta la biblioteca.

## Reglas

- `shutdown` debe dejarlo todo como estaba (memoria, sistema, ventana).
- No bloquear: `frame` se llama unas 60 veces por segundo; lo lento (cargar archivos grandes,
  descomprimir imágenes...), en un hilo aparte. Lo mismo si se escuchan mensajes de la ventana:
  ahí, nada pesado, o la ventana tardará en responder.
- Versiones: `host->api` es la versión más nueva de la interfaz que entiende Entia, y `.api`, la
  de la extensión. Entia carga las extensiones de cualquier versión desde la 1 hasta la suya
  (lo nuevo va siempre al final de las estructuras, y con `.api = 1` Entia no lo mira). Una
  extensión más nueva que Entia no se carga (con un aviso): hay que actualizar Entia.

| Versión | Entia | Qué añade |
|---|---|---|
| 1 | hasta 0.27 | Interruptores, ajustes numéricos, imagen encima del lienzo, avisos |
| 2 | desde 0.28 | Desplegables (`EntiaChoice`, `onChoice`), controles no disponibles (`isEnabled`) y la pestaña Extensiones |

Ejemplos completos (proyectos aparte): «Agitar» (escucha los movimientos de la ventana y muestra
un GIF en una ventanita propia en Windows) y «Suspensión» (inactividad, GIF y evitar la
suspensión). Las dos usan `gifanim.c`, que prepara los GIF en segundo plano (en un hilo aparte):
lo pesado nunca se hace dentro de `frame` ni al responder a la ventana.
