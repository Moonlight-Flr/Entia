# Entia — Notas para el manual de usuario

Apuntes que irán en la ayuda (F1) o en el manual: comportamientos que conviene explicar
porque pueden sorprender al usuario, aunque no son fallos.

---

## Conexiones

### Extremos fijados a mano
- Al arrastrar un extremo de una conexión, ese extremo queda **fijado** (círculo azul) en ese
  punto del borde del símbolo. Aunque luego se mueva el símbolo, el extremo sigue en el
  mismo sitio del borde.
- Si después se mueven los símbolos a otra posición, la línea puede quedar atravesando un
  símbolo, porque sale del punto que se eligió a mano (y más aún si tiene dobleces).
- **Solución:** doble clic sobre el círculo azul para que el extremo vuelva a ser
  automático (círculo blanco). Después se puede volver a colocar la línea arrastrándola
  en paralelo.
- Mover un tramo en paralelo también fija los extremos.

### Dobleces
- Arrastrar el rombo pequeño del centro de un tramo crea un doblez.
- Doble clic sobre un doblez lo quita.
- Si un doblez queda en línea recta con sus vecinos (el imán ayuda a dejarlo justo), al
  soltar desaparece solo.

### Modo ortogonal
- Si los dos símbolos están "de frente" (sus alturas o sus anchuras se solapan), la
  conexión es una sola recta; si no, se forman codos.
- Para enderezar una escalera: arrastrar un tramo hasta la altura del otro; el imán los
  junta y al soltar queda una sola recta.

### Línea doble
- Las dos líneas son siempre paralelas. Si una pasa justo junto a una punta o esquina del
  símbolo sin tocarlo, termina a la misma altura que la otra (corte recto).

### Notación
- Una conexión puede ser a la vez **doble** (participación total) y con **flecha**
  (cardinalidad "a uno"): son propiedades independientes.
- En la notación de Silberschatz las flechas apuntan a **entidades**, no a rombos.

## Imán (guías de alineación)
- Tecla **I**: activar o desactivar el imán. **Alt** mientras se arrastra: lo anula solo en
  ese momento.
- El imán actúa al mover símbolos (centros alineados, conexiones rectas), dobleces,
  extremos y tramos.

## Portapapeles
- **Copiar** copia los símbolos seleccionados y las conexiones que unen dos de ellos (con su
  etiqueta, dobleces y extremos). Una conexión sola, sin sus símbolos, no se copia.
- **Pegar** coloca la copia un poco desplazada; cada vez que se vuelve a pegar, un poco más
  (en cascada). Nunca se sale de la hoja. Lo pegado queda seleccionado.
- **Duplicar** (Ctrl+D) hace copiar y pegar de una vez sin cambiar lo que había copiado.
- El texto copiado mientras se escribe va al portapapeles del sistema (se puede pegar en
  otros programas); los símbolos copiados solo se pegan dentro de Entia.

## Tamaño de letra
- Los botones de **Letra** cambian el tamaño de lo seleccionado: el texto de los símbolos y
  también las **etiquetas** de las conexiones seleccionadas.
- Sin nada seleccionado, cambian todo el diagrama (símbolos y etiquetas).
- Si lo seleccionado tiene tamaños distintos, el campo aparece vacío; `−` y `+` cambian cada
  uno por separado, y escribir un número los iguala.
- **A todos** pone el tamaño de lo seleccionado en todos los símbolos y etiquetas.
- Tener tamaños distintos no es un error (el triángulo ES empieza más pequeño a propósito).

## Tamaño de los símbolos
- **An.** y **Al.** muestran el ancho y el alto en milímetros (A4 apaisado = 297 × 210 mm).
  Se puede escribir con coma o con punto decimal.
- Cada símbolo conserva su centro. Si el tamaño pedido no cabe en la hoja o deja el texto sin
  sitio (incluso con la letra mínima), se queda en el tamaño posible más cercano.
- **Igualar** da a todos los seleccionados el tamaño del **primero que se seleccionó**.

## Rejilla
- **G** o el botón **Rejilla**: muestra una rejilla de 5 mm (más marcada cada 10 mm). Solo se
  ve en pantalla; no aparece al exportar.
- Con la rejilla activa, el **centro** de lo que se mueve o se coloca cae en un punto de la
  rejilla (también los dobleces). Mientras tanto, las guías de alineación no actúan.
- **Alt** mientras se arrastra: se mueve libre, sin rejilla ni imán.

## Reducir letra al encoger
- **Desactivado** (por defecto): al encoger un símbolo, su letra no cambia; el símbolo no se
  puede hacer más pequeño de lo que necesita su texto.
- **Activado**: al encoger, la letra se reduce para que el texto quepa (hasta un mínimo de 6).

## Guardar y abrir
- Los diagramas se guardan en archivos **.entia** (texto; se pueden abrir con el Bloc de notas).
- El nombre del diagrama aparece en el título de la ventana y en su pestaña: **rojo con `*`**
  si hay cambios sin guardar, **verde** si está guardado. Si se deshacen los cambios hasta
  volver a lo guardado, vuelve a verde.
- Al cerrar la ventana, abrir otro diagrama o crear uno nuevo con cambios sin guardar, Entia
  pregunta si se guardan (Sí = guardar, No = descartar, Cancelar = seguir donde estaba).
- Si un archivo está dañado, se abre lo que se pueda leer y se omite lo demás.

## Exportar
- **PDF** (Ctrl+E): vectorial, se ve nítido a cualquier tamaño y se imprime perfecto. Usa la
  letra Helvetica, que tiene las mismas medidas que la del diagrama (Arimo).
- **PNG**: imagen de 1280 (HD), 1920 (Full HD) o 2560 (2K) píxeles de ancho; el alto sale
  proporcional a la hoja.
- Solo se exporta la hoja con el diagrama: sin rejilla, selección ni marcas de edición.
- Al guardar o exportar aparece un aviso abajo en el lienzo durante unos segundos, con ✓ verde.
  Si algo no se puede hacer (por ejemplo, abrir una novena pestaña), el aviso lleva un
  triángulo ámbar.
- En PDF, los pocos caracteres que Helvetica no tiene (por ejemplo, flechas ← →) salen como "?".

## Recuperación automática
- Mientras haya cambios sin guardar, Entia guarda una **copia de seguridad después de cada
  cambio** en la carpeta `recuperacion`, junto al programa (o, si ahí no se puede escribir, en
  la carpeta de datos del usuario). Nunca escribe encima del archivo del usuario.
- Al guardar, o si se deshacen los cambios hasta lo guardado, la copia se borra. Al cerrar
  Entia normalmente, también.
- Si Entia se cierra de golpe (corte de luz, cuelgue...), al abrirlo de nuevo pregunta si se
  recuperan los cambios. Hay una copia por pestaña: se pregunta por cada una y cada diagrama
  recuperado se abre en su pestaña. Aparece "sin guardar" (rojo con `*`), con el nombre de su
  archivo original; hay que guardarlo para conservarlo.
- Si hay varios Entia abiertos, cada uno tiene su copia y nunca se ofrece la de otro que
  siga abierto.
- Lo que se esté escribiendo en ese momento (texto aún sin confirmar con Enter) no entra en
  la copia hasta que se termina de escribir.

## Guardado seguro
- Al guardar, Entia escribe primero un archivo temporal y después lo cambia por el
  definitivo. Si el ordenador se apaga a mitad, el archivo anterior queda intacto.

## Pestaña Opciones
- **Hoja A5 / A4 / A3** (siempre en horizontal). Es parte del diagrama: se guarda en el
  `.entia` y se puede deshacer. Al pasar a una hoja más pequeña, los símbolos conservan su
  tamaño; los que quedarían fuera se meten dentro, lo más cerca posible de donde estaban (los
  que ya cabían no se mueven). La vista se ajusta a la hoja nueva.
- **Flecha abierta o cerrada**: cómo se dibuja la punta de todas las flechas (abierta: dos
  trazos, como en Silberschatz; cerrada: triángulo relleno). Es una preferencia de Entia, no
  del archivo: se aplica a todos los diagramas, también al exportar.
- **Claro / Oscuro**: aspecto de la interfaz (el cambio se hace con una transición suave de
  un cuarto de segundo). La hoja sigue siendo blanca y el diagrama no
  cambia, para que se vea igual que al exportar o imprimir.
- **Rejilla, Imán y Reducir letra**: los mismos interruptores que en Inicio.

## Preferencias (entia.cfg)
- Imán, rejilla, reducir letra, flecha, modo oscuro y ancho del panel se recuerdan entre
  sesiones en `entia.cfg`, junto al programa (o, si ahí no se puede escribir, en la carpeta de
  datos del usuario). Se guardan en cuanto cambian.
- Es texto (`clave = valor`) y se puede editar a mano. Si se borra o tiene algo mal, Entia usa
  los valores por defecto para lo que falte.

## Ayuda
- **Atajos (F1)**: abre una ventana aparte con todos los atajos de teclado y ratón. Es una
  ventana normal de Windows: se puede mover fuera de Entia, llevar a otra pantalla o ponerla
  al lado con la pantalla partida (Win + ← / →), y se puede seguir trabajando en Entia con
  ella abierta (al abrirla, Entia no pierde el foco).
- Se cierra con su X, con F1 o Esc estando en ella, o con F1 desde Entia. Si Entia se cierra
  (o se cierra de golpe), la ventana de atajos se cierra también.
- Siempre se abre igual: a la derecha de la pantalla donde está Entia, con su tamaño de
  partida (aunque la última vez se cambiara de tamaño o se pusiera al lado). Sigue el modo
  claro u oscuro de Entia, también si se cambia con ella abierta.
- Por dentro es otra copia de Entia que solo muestra la lista (en el Administrador de tareas
  aparecen dos "Entia").
- **Acerca de**: versión, autor y con qué está hecho Entia (raylib, fuentes Inter y Arimo).
  El botón **Licencias** muestra los textos completos de sus licencias. Se cierra con
  Aceptar, Esc, Enter o haciendo clic fuera.

## Pestañas
- Cada diagrama abierto va en su pestaña, encima del lienzo. Cada una tiene lo suyo: deshacer
  y rehacer, selección, zoom y posición. El portapapeles es común: se puede copiar en una y
  pegar en otra.
- El nombre sale en rojo con `*` si tiene cambios sin guardar y en verde si está guardado.
  Las "Sin título" se numeran ("Sin título 2", 3...) para distinguirlas. Al dejar el ratón
  encima de una pestaña se ve la ruta completa del archivo.
- **Nuevo** (Ctrl+N o el +) abre una pestaña nueva. **Abrir** (Ctrl+O) abre en una pestaña
  nueva; si la activa es una "Sin título" sin tocar, la aprovecha, y si el archivo ya está
  abierto, solo lleva a su pestaña.
- Se cierran con su X, con el botón central del ratón o con Ctrl+W. Si tienen cambios sin
  guardar, primero se muestran y luego se pregunta. Al cerrar la última queda una
  "Sin título" vacía (Entia no se cierra).
- **Como mucho 8 pestañas** abiertas a la vez. Con 8, el + se queda en gris (su ayuda lo
  explica) y Ctrl+N / Ctrl+O avisan abajo de que hay que cerrar alguna.
- Al cerrar Entia se pregunta por cada pestaña con cambios sin guardar, una a una y
  mostrándola antes. "Cancelar" en cualquiera de ellas deja Entia abierto.


## Extensiones
- Entia se puede ampliar con **extensiones**: carpetas que se copian en `extensiones`, junto
  al programa:
  ```
  Entia.exe
  extensiones/
      <nombre>/
          extension.dll   (en Linux, extension.so)
          ...             (lo que necesite la extensión)
  ```
  Al abrir Entia se cargan todas (solo al arrancar: para añadir o quitar una, con Entia
  cerrado). Si la carpeta no existe, Entia la crea vacía con un `LEEME.txt` que explica qué va
  ahí. Sin extensiones, Entia funciona igual (no se ve nada).
- Sus interruptores salen al final de la pestaña **Opciones** (con un icono de pieza de puzle),
  y sus ajustes numéricos como `[−] valor [+]`.
  Las instaladas aparecen en **Ayuda > Acerca de**, para que se sepa que hay algo añadido.
- Si una no se puede cargar (no es una extensión de Entia, es para otra versión...), sale un
  aviso y Entia sigue sin ella.
- Para quitar una extensión basta con borrar su carpeta (con Entia cerrado).
- **Seguridad**: una extensión es código que se ejecuta dentro de Entia, como los mods de los
  juegos. Instala solo las de quien te fíes. Si una extensión falla, puede cerrar Entia.
- Cómo se hace una: `docs/EXTENSIONES.md`.

## Solo el diagrama y copiar como imagen
- **Solo el diagrama** (Archivo, junto a PDF y PNG): con la casilla marcada, el PDF y los PNG
  salen recortados a lo que hay dibujado, con 5 mm de margen, sin la hoja en blanco alrededor.
  En PNG recortado, la medida elegida (HD, Full HD, 2K) es la del lado más largo. Desmarcada
  (por defecto), sale la hoja entera, como siempre. Se recuerda en `entia.cfg`.
- **Copiar imagen** (Archivo, o Ctrl+Mayús+C): copia el diagrama recortado como imagen al
  portapapeles, para pegarlo con Ctrl+V en Word, LibreOffice, los apuntes... Sale a su tamaño
  real (lo que mide en la hoja) y con buena resolución para imprimir (254 ppp). Con el diagrama
  vacío avisa de que no hay nada que copiar. Por ahora solo en Windows.

## Alinear y repartir
- En **Inicio**, el bloque de botones pequeños con rayas (su nombre sale al dejar el ratón
  encima). Actúan sobre los **símbolos** seleccionados (las conexiones se adaptan solas):
  - Fila de arriba: alinear a la **izquierda**, **centrar en horizontal**, alinear a la **derecha**.
  - Fila del medio: alinear **arriba**, **centrar en vertical**, alinear **abajo**.
  - Fila de abajo: **repartir en horizontal** y **en vertical**.
- Si los símbolos están en fila, alinearlos en la otra dirección los apila uno encima de otro
  (es lo que se pide: el mismo borde para todos). Ctrl+Z los devuelve a su sitio.
- Alinear (2 o más símbolos): toman como referencia la caja que engloba a todos. Por ejemplo,
  "a la izquierda" lleva cada uno al borde izquierdo del que está más a la izquierda.
- Repartir (3 o más): deja la misma separación entre cada uno y el siguiente; los de los
  extremos no se mueven.
- Cuenta lo que se ve: un triángulo ES girado se alinea por su caja girada.
- Se puede deshacer (Ctrl+Z). Los dobleces de las conexiones se quedan donde estaban.

## Abrir diagramas
- Además de **Abrir** (Ctrl+O), un `.entia` se abre:
  - **soltándolo sobre la ventana** de Entia (se pueden soltar varios a la vez);
  - **soltándolo sobre el programa** (Entia.exe o su acceso directo), o con "Abrir con" de Windows.
- Cada uno va a su pestaña (o a la "Sin título" vacía, si es la única). Si ya estaba abierto,
  solo se va a su pestaña. Los archivos que no son `.entia` no se abren (sale un aviso).
- **Recientes** (pestaña Archivo, junto a Abrir): los 10 últimos diagramas abiertos o guardados.
  Los que ya no están en su sitio salen en gris: al pulsarlos avisa y se quitan de la lista.
  Abajo, "Vaciar la lista". Se guardan en `recientes.txt`, junto a `entia.cfg`.
- **Una sola copia de Entia:** si Entia ya está abierto y se abre otro diagrama desde fuera
  (soltándolo sobre el programa, doble clic...), se abre en una pestaña del Entia que ya estaba,
  que pasa al frente. Abrir el programa otra vez solo trae al frente el que ya está.
- Que el doble clic en un `.entia` abra Entia: clic derecho en el archivo → Abrir con → Elegir
  otra aplicación → Entia.exe, con "Usar siempre". (El programa no lo hace solo: no toca el
  registro de Windows.)
- Icono propio: el programa, la ventana y la barra de tareas usan el icono de Entia.

## Edición: flechas, restablecer y ajustar a la selección
- **Flechas:** mueven lo seleccionado 1 mm; con **Mayús**, 5 mm (lo que mide la rejilla).
  Manteniendo pulsado se repite, y todo el recorrido se deshace de una vez (Ctrl+Z). No se
  sale de la hoja. Si solo hay conexiones seleccionadas, no hacen nada.
- **Restablecer** (Inicio, junto a Doble/Flecha/Ortogonal, o la tecla **R**): las conexiones
  seleccionadas pierden sus dobleces, y los extremos y la etiqueta vuelven a colocarse solos.
  Se conservan el tipo de línea, la etiqueta y el modo ortogonal.
- **Ctrl+1:** amplía y centra lo seleccionado (como mucho al 200 %). Sin nada seleccionado,
  todo lo dibujado. **Ctrl+0** sigue ajustando la hoja entera. (Ctrl+Mayús+0 no se puede usar:
  Windows lo reserva para cambiar el idioma del teclado y Entia no recibe la Mayús.)
- **Ayuda de los símbolos:** dejando el ratón quieto sobre un símbolo del panel sale qué
  representa en el modelo ER.
- **Pestañas:** se pueden cambiar de sitio arrastrándolas a un lado.
- La barra de estado corta su texto con "..." si no cabe antes del zoom.

## Tamaño de la interfaz
- Entia sigue la **escala de Windows** (Configuración > Pantalla > Escala: 125 %, 150 %...):
  botones, letras y panel se ven del mismo tamaño que en las demás aplicaciones. Las letras se
  preparan a su tamaño real, así que se ven nítidas.
- En **Opciones > Tamaño de la interfaz** se puede elegir otro con **−** y **+** (100 %, 125 %,
  150 %, 175 %, 200 %). **Auto** vuelve a la escala de Windows. Solo se ofrecen los tamaños con
  los que la ventana cabe en la pantalla (en una pantalla de 1920 × 1080, hasta 150 %).
- Si la ventana pasa a otra pantalla con otra escala (en Auto), se ajusta sola.
- **Ventana estrecha:** si los botones de arriba no caben, la barra se desplaza a los lados con
  la **rueda del ratón** encima de ella (o el touchpad), o con las **flechas** que salen en sus
  bordes. Al cambiar de pestaña vuelve al principio. Así la ventana puede ser estrecha (960 píxeles
  como mínimo, algo más con la interfaz al 150 %) aunque la interfaz sea grande.
- Con la ventana estrecha, el panel de símbolos cede ancho para que el lienzo no quede diminuto.
- La ventana de atajos (F1) usa el mismo tamaño y cambia a la vez.
- El zoom del lienzo es aparte: el 100 % del lienzo se ve más grande con la interfaz al 125 %.
- Las preferencias (tema, imán, tamaño...) se guardan en cuanto se cambian, así la ventana de
  atajos cambia de tema al mismo tiempo que Entia.

## Consumo en reposo
- Entia solo dibuja a ritmo normal (60 veces por segundo) mientras se usa y un momento después
  (para que salgan las ayudas al dejar el ratón quieto). Si no se toca nada, espera: una vuelta
  por segundo como mucho (cuatro con extensiones instaladas, que llevan su propio reloj).
- Lo que se mueve solo sigue viéndose bien: el cambio de tema, los avisos al aparecer y al irse,
  y el cursor de texto, que parpadea igual mientras se escribe.
- Minimizada, casi no gasta. La ventana de atajos (F1) también descansa (comprueba el tema
  diez veces por segundo, como antes).

## Versión final (Release)
- En VS Code: abajo, en la barra de CMake, cambiar la variante de **Debug** a **Release**
  (o Ctrl+Mayús+P → "CMake: Select Variant" → Release) y compilar.
- La variante Release sale optimizada, sin la ventana negra de consola y sin información de
  depuración (el .exe pesa mucho menos). Junto al .exe se copia `LICENCIAS.md`.
- Debug sigue igual que siempre (con consola, para ver los mensajes al probar).
- Para repartir Entia basta con `Entia.exe` y `LICENCIAS.md` (y, si se quiere, una carpeta
  `extensiones` con las que se quieran incluir).

## Licencia y publicación
- Entia es software libre bajo la **licencia MIT** (archivo `LICENSE` en la raíz). Se ve en
  Acerca de y su texto completo en Licencias (la primera). `LICENCIAS.md`, que va junto al .exe,
  incluye la de Entia y las de raylib, Inter y Arimo.
- Cada archivo de código lleva su cabecera: autor y `SPDX-License-Identifier: MIT`.
- raylib se compila con sus opciones de siempre, pero sin mostrar sus avisos (son de su código,
  no del de Entia).
- `README.md` (raíz): la presentación del proyecto en GitHub.
