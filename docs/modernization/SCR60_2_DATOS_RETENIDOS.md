# SCR60.2 — datos y bordes retenidos

16-12-2026. Hito SCR60 autorizado; depende de SCR60.1 publicado en `cc5c2980`.
Este bloque no activa 60 Hz ni modifica el piloto aceptado. Estado/evidencia de
salida: **COMPLETADO TÉCNICO**, CI corregida 5/5 PASS comprobada el 17-12.
[Evidencia local](evidence/scr60-2-local-20261216.json), [M2P1 nativa](evidence/scr60-2-mapm2-native-20261216.json).

## Captura y propiedad

`OPENFODDER_SCR60_RETAIN=1`, junto al registro ordenado existente, retiene:

- Escena, serial propio del paso lógico y del productor, contadores nativos
  observados y reloj monótono. El serial lógico avanza solo al avanzar la misión;
  el del productor no se deduce de presentaciones ni del contador corto.
- Cámara lógica y origen realmente dibujado, dimensiones de cámara, mapa completo
  acotado y versión propia de sus bytes, origen/offset/fracciones y atlas nativos
  constantes. Se conservan las pausas de inversión de dirección nativas.
- Cada intento nativo de dibujar un sprite, con geometría anterior al recorte,
  recurso propio, identidad, ancla/altura y posición en la secuencia global. Se
  incluyen intentos que la geometría nativa declara invisibles, sin cambiar esa
  decisión ni `mWasDrawn`. Los productores no vuelven a ejecutarse para un borde.
- Metadatos de catálogo/propietario en el punto original cuando está habilitado
  ese contrato. Una relación no cualificada no se inventa; no habilita por sí
  misma traslación interpolada de actores/sombras.

La captura ocurre en el trabajador, bajo la serialización original, después de
la entrada/cámara y junto a los productores de terreno/sprites. El sellado tardío
transfiere una sola vez el alias mutable a una entrada constante; sellados del
mismo intervalo comparten esa identidad. No se conserva un puntero al mundo ni
una fuente prestada en la geometría retenida. Los bytes grandes son propietarios
constantes compartidos. El consumidor puro no llama SDL ni consulta `g_Fodder`.

El registro adicional está apagado por defecto. No cambia el scheduler,
`mSleepDelta`, ticks, RNG, colisiones, sonidos, decisiones de frame/dirección ni
la visibilidad lógica. El dibujo clásico y el piloto H4 siguen sus rutas previas.

## Región, orden y composición

`MissionTemporal.hpp` recompone una secuencia privada a un origen entero válido
del mapa. Obtiene las casillas necesarias del mapa retenido, vuelve a preparar
el recorte de cada descriptor nativo y conserva su turno. Nunca desplaza una
captura final ni superpone cuerpos HD sobre ella.

Los intentos invisibles se insertan en su turno antes de la capa nativa siguiente;
un intento visible sustituye exactamente a su comando original, comprobando
destino, escena/slot/generación y recurso. Terreno Amiga conserva concatenación
base+sub, paso de planos y sus escrituras originales; Clear/Save/Restore se
reproducen sobre los buffers privados, sin restos de actores anteriores. Sidebar
y cursor conservan sus coordenadas/operaciones de pantalla, incluso ceros, OR e
igual color. No se cambia el orden para colocar el cursor al final.

La región no es una banda supuesta de 16 píxeles: el mapa/atlas completos del
fixture permiten preparar la ventana necesaria en cada origen. Hay cotas de
mapa, asignación, geometría y lecturas/escrituras antes de invocar kernels
nativos. No se amplía culling ni se añaden blancos por disponer de esos píxeles.
Los controles recorren extremos del mapa y cruzan casillas, con desplazamientos
locales horizontales/verticales/diagonales y oclusión de varios actores y sombra
independiente; un productor de píxeles de mundo sin contrato impide la pareja.

Se distinguen falta legítima de captura/pareja/formato temporal y errores reales.
Geometría/linaje/recurso inválidos lanzan rechazo de datos; asignación fallida
conserva su clase de memoria, aunque no se haya podido crear la captura. No se
convierten en «falta de HD». El adaptador de publicación de SCR60.3 deberá mantener
la recuperación clásica completa de esos errores y las guardas SDL existentes.

## Vida, repetición y presupuesto

Tres permisos débiles de captura como máximo, contando entradas en consumo.
Sin plaza, se omite la captura adicional y no se espera al consumidor. La historia
pura conserva dos extremos; repetir una publicación del mismo productor no crea
otro estado ni reemplaza su entrada. Reutilizar sus identificadores para una
entrada diferente es un error de linaje. Escena/destino sustituido, salto de
productor, tiempo no creciente o salto de serial lógico reinician la pareja.

Se rechazan nuevos mapas fuera del límite diagnóstico de 1 MiB y más de 4.096
descriptores por captura sin aumentar el presupuesto de activos del cargador.
Las métricas de H4 cuentan también mapa, descriptores y recursos de esta entrada,
deduplicando recursos ya contados. Esto mide datos propios/compartidos del bloque,
no sustituye la medida de RSS/VRAM/picos del ejecutable final en SCR60.4.

## Validación reproducible y puerta restante

`validate_scr60_temporal.cpp <CD32 verificada>` usa el mapa/atlas originales de
`mapm2` con actores y sombra controlados, sin nuevas firmas artísticas. Contrasta
extremos con su salida nativa y cámaras desplazadas con una producción nativa
independiente en el mismo estado. Comprueba recursos/destinos/linaje, operaciones
no clasificadas, presión de tres capturas, consumidores en vuelo y liberación.

`check_scr60_runtime.py --exe ... --data ... --reference ... --out <nuevo>
--presentations 0|1|5 [--off]` contrasta todos los estados del replay CD32 acotado
ya fijado. `OPENFODDER_SCR60_VALIDATE=1` recompone cada extremo retenido antes de
consumirlo y exige igualdad con el oráculo nativo. Este control M1P1 es regresión;
el fixture de cámara sigue siendo `mapm2`.

`measure_scr60_clocks.py ... --retained` verifica adicionalmente el sellado real
en M2P1 nativa, con pausa/reanudación y salida acotada por eventos SDL, en una
copia diagnóstica separada. No modifica Source ni el piloto, no instala herramientas
y no acredita una misión ganada ni aceptación humana.

La puerta exige esos controles, sanitizadores pertinentes y compilación Windows/
Linux. La publicación temporal aún no se entrega: `MissionFrameCurrent` no se
ha debilitado ni se reetiquetan intervalos antiguos. SCR60.3 deberá añadir una
capacidad de publicación temporal ligada a época/escena/destino y linaje, el
planificador visual, fracciones, inversa de entrada y sus pruebas. No dar por
implementados 60 Hz, interpolación de actores, entrada reproyectada, HD a cámara
intermedia, cadencia/latencia de pantalla ni revisión de Miguel por este bloque.

Los catálogos de estados actualizan únicamente SHA de código y números de línea
(player: 11 campos; enemy: 5); poses, firmas, recursos y arte permanecen iguales.
Sus dos checks y 19 pruebas focalizadas pasan. El target CTest
`mission_temporal_retained` usa datos generados y no requiere CD32 en CI.

CI inicial de `d20e7658`: cuatro fallos de validadores (huella estática de
vehículos y fixture aislado de recursos), H6 PASS. Corregida la dependencia tras
comprobar idénticas las cinco funciones revisadas; escenarios de vehículos siguen
pendientes. El aislamiento clásico registra cuatro envolturas exactas nuevas,
conserva la comparación completa de los productores originales y pasa 10.944
casos de recursos y 192 escenarios/384 transiciones con huella anterior idéntica.
104 Python PASS. Source del motor sigue `be6faf5f…6184`, por lo que se reutilizan
sus controles y compilaciones válidos; CI corregida aún pendiente.

## Cierre comprobado — 17-12-2026

`837d8f8f`, Source `be6faf5f…6184`: [CI 5/5 PASS](evidence/scr60-2-ci-20261217.json),
incluidos Windows/Linux push y PR y H6. Se conservan las evidencias locales por
identidad de Source/configuración/arte/datos; no se repiten por este relevo.
SCR60.2 COMPLETADO TÉCNICO. Siguiente única AUTORIZADA: SCR60.3, presentación
visual reversible hasta 60 Hz e inversa de entrada; sigue sin aceptación humana
ni implementación de 60 Hz por este cierre.
