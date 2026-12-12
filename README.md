# Entia

**Editor de diagramas entidad-relación** para Windows, ligero y libre, pensado para la asignatura
de Bases de Datos. Usa la notación de Silberschatz (*Fundamentos de bases de datos*): entidades,
entidades débiles, relaciones, relaciones identificadoras, atributos (simples, multivalorados,
derivados, clave y discriminante), especialización (ES), líneas simples y dobles y flechas.

Un solo `.exe` de unos 2 MB, sin instalación: se descomprime y se usa.

## Qué se puede hacer

- **Dibujar** arrastrando símbolos desde el panel, conectarlos, escribir en ellos y en las
  conexiones (cardinalidades, roles...), doblar las líneas, girar el triángulo ES...
- **Ordenar**: imán con guías de alineación, rejilla, alinear y repartir, mover con las flechas,
  igualar tamaños, conexiones ortogonales.
- **Varios diagramas a la vez**, en pestañas. Deshacer y rehacer, copiar y pegar, recuperación
  automática si el programa se cierra de golpe.
- **Exportar** a PDF (vectorial) o PNG, a la hoja entera o solo lo dibujado, y **copiar como
  imagen** para pegar en Word o en los apuntes.
- **A tu gusto**: hojas A5, A4 y A3; modo claro y oscuro; tamaño de la interfaz según la escala
  de Windows.
- **Cómodo**: recientes, abrir arrastrando archivos `.entia` y atajos de teclado (F1 los muestra
  todos).
- **Extensiones** opcionales (ver más abajo).

## Descargar y usar

1. Descarga el `.zip` de la última versión en [Releases](https://github.com/Moonlight-Flr/Entia/releases).
2. Descomprímelo donde quieras y abre `Entia.exe`.

Entia no necesita instalación: se puede llevar en un pendrive y usar en cualquier Windows. Guarda
sus preferencias, recientes y copias de recuperación en la misma carpeta que el `.exe`. Si en esa
carpeta no se puede escribir (por ejemplo, en `Archivos de programa`), las guarda en
`%LOCALAPPDATA%\Entia`, y todo funciona igual. Los diagramas se guardan en
archivos `.entia`, que son de texto: se pueden abrir con el Bloc de notas. Cómo están hechos por
dentro: [docs/FORMATO_ENTIA.md](docs/FORMATO_ENTIA.md).

## Extensiones

Entia puede cargar extensiones (bibliotecas `.dll` en una carpeta `extensiones` junto al `.exe`).
Son proyectos aparte y no hacen falta para nada:

- [Entia-Agitar](https://github.com/Moonlight-Flr/Entia-Agitar): un GIF al agitar la ventana.
- [Entia-Suspension](https://github.com/Moonlight-Flr/Entia-Suspension): un GIF tras un rato
  sin usar Entia, y una opción para que el ordenador no se suspenda.

Sus botones salen en la pestaña **Extensiones**, un grupo por cada una (la pestaña solo aparece
si hay alguna instalada).

Para crear las tuyas: [docs/EXTENSIONES.md](docs/EXTENSIONES.md) y `src/entia_extension.h`.

## Compilar

Hace falta [MSYS2](https://www.msys2.org/) con el entorno UCRT64:

```
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

Después, desde la terminal UCRT64 y en la carpeta del proyecto:

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

El programa queda en `build/Entia.exe` (con `LICENCIAS.md` al lado). raylib se descarga y se
compila sola la primera vez. Con VS Code y la extensión CMake Tools basta con elegir la variante
(Debug o Release) y compilar.

El mapa del código está en [docs/CODIGO.md](docs/CODIGO.md).

## Licencia

Entia es software libre bajo la [licencia MIT](LICENSE): se puede usar, copiar, modificar y
repartir, también con cambios, manteniendo el aviso de copyright.

© 2026 Moonlight

Entia usa [raylib](https://www.raylib.com/) (licencia zlib) y las fuentes
[Inter](https://github.com/rsms/inter) y [Arimo](https://github.com/googlefonts/arimo)
(SIL Open Font License 1.1). Sus licencias están en [docs/LICENCIAS.md](docs/LICENCIAS.md) y en
la app (Ayuda > Acerca de > Licencias).
