# Formato de archivo `.entia` (versión 1)

Texto UTF-8 con saltos de línea LF. Una línea por elemento; la primera palabra dice qué es y
después van pares `clave=valor`. Los textos van entre comillas, con `\"`, `\\` y `\n`
para comillas, barras y saltos de línea.

```
ENTIA 1
hoja A4
siguiente_id 6
simbolo id=1 tipo=entidad x=130 y=170 ancho=140 alto=60 giro=0 letra=14 subrayado=no texto="Cliente"
conexion id=4 desde=1 hasta=2 doble=1 flecha=0 ortogonal=0 letra_etiqueta=13 etiqueta="0..N"
```

| Línea | Claves |
|---|---|
| `ENTIA` | versión del formato |
| `hoja` | `A5`, `A4` o `A3` |
| `siguiente_id` | identificador para el próximo elemento |
| `origen` | solo en las copias de recuperación: `ruta="..."` del archivo original |
| `simbolo` | `id`, `tipo`, `x`, `y`, `ancho`, `alto`, `giro`, `letra`, `subrayado`, `texto` |
| `conexion` | `id`, `desde`, `hasta`, `doble`, `flecha`, `ortogonal`, `extremo_desde`, `extremo_hasta`, `dobleces`, `letra_etiqueta`, `posicion_etiqueta`, `etiqueta` |

- `tipo`: `entidad`, `entidad_debil`, `relacion`, `relacion_identificadora`, `atributo`,
  `atributo_multivalorado`, `atributo_derivado`, `especializacion`.
- `subrayado`: `no`, `continuo` (clave primaria), `discontinuo` (discriminador).
- `extremo_desde` / `extremo_hasta`: `u,v` en coordenadas propias del símbolo (−1..1). Si no
  aparecen, el extremo es automático.
- `dobleces`: `"x,y;x,y;..."`.
- `posicion_etiqueta`: `t,dx,dy` (fracción del recorrido y desplazamiento). Si no aparece, la
  etiqueta va en su sitio automático.
- Coordenadas en unidades de la hoja (96 por pulgada: A4 apaisado = 1123 × 794).

Reglas al leer: las claves y líneas desconocidas se ignoran, las que faltan toman su valor por
defecto, los elementos dañados se omiten y las conexiones sin sus dos símbolos se quitan.
