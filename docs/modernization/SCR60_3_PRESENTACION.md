# SCR60.3 — presentación reversible (en curso)

17-12-2026. SCR60.1–4 autorizados. Este avance prepara componentes puros; **no activa 60 Hz en juego ni cierra SCR60.3**. El piloto aceptado sigue disponible. [Alcance](PROPUESTA_SCROLL_VISUAL_60HZ.md), [datos retenidos](SCR60_2_DATOS_RETENIDOS.md).

## Cronología y límites de vida

`MissionVisualTimeline.hpp` conserva dos extremos **lógicos**, no dos interrupciones: la misión nativa observada avanza aproximadamente cada 60 ms y la cámara cada 20 ms. Hasta cuatro muestras pequeñas de cámara describen el intervalo entre extremos. Las capturas intermedias no quedan retenidas: el consumidor debe liberar su entrada transitoria y sus planes antes de permitir una nueva captura. El límite global sigue siendo tres identidades incluyendo consumidores en vuelo.

La presentación consulta un tiempo retrasado un periodo lógico observado y acotado a ambos extremos conocidos. La cámara sigue sus muestras de interrupción; `alpha` lógico se conserva aparte para futuras traslaciones. No se extrapola ni se inventan pasos por repetir publicaciones. Escena, destino, dimensiones, paleta, discontinuidades temporales y cambios de mundo dentro del mismo paso reinician la pareja. La comparación incluye layout, segmento, identidad/altura del propietario de sombra, elecciones por nacimiento y desplazamiento relativo de la cámara: ocho perturbaciones comprobadas, sin comparar padding de estructuras. Reutilizar un productor con otra entrada/destino es error real; falta de captura es indisponibilidad legítima, y fallo de asignación sigue siendo error real.

`MissionVisualDeadline` calcula plazos racionales de 60 Hz en tiempo monótono. Un retraso omite plazos; no produce ráfagas ni avanza la simulación. Todavía no se llama desde el bucle del juego.

## Cámara fraccionaria y espacio de pantalla

`MissionVisualSpace.hpp` recompone primero las órdenes de mundo a la parte entera de la cámara usando los datos anteriores al recorte. Después permite muestrear ese mundo y sus celdas HD con la fracción de cámara. El panel y cursor se retienen como **órdenes explícitas**, a coordenadas fijas: sobrescritura, cero, mismo color y OR, incluido OR 0. No se infiere transparencia comparando imágenes ni se desplaza la captura clásica final.

La composición ordenada permite devolver opcionalmente los índices modernos ya calculados, sin copiarlos: sirven para aplicar OR de pantalla sobre el índice correspondiente al mundo mostrado. La ruta existente no solicita esta salida y mantiene su comportamiento. Las escrituras de pantalla borran las celdas HD en su turno, igual que el compositor existente.

El subconjunto verificado exige terreno Amiga (que borra el cursor temprano), órdenes de mundo y un sufijo de panel/cursor. UI intercalada antes de completar el mundo, controles Save/Restore posteriores al sufijo y varios destinos retornan a la ruta nativa mediante `TemporalUnavailable`; no se reordenan para forzar una imagen. Las operaciones de mundo Save/Restore previas al sufijo mantienen su secuencia. Los límites de cámara comprueban también la fracción. No se ha conectado este resultado a SDL ni a la entrada física.

## Evidencia local y pendientes

[Evidencia reproducible](evidence/scr60-3-pure-components-20261217.json). Windows MSVC ASan y Linux Clang 21 ASan/UBSan/LSan: cronología PASS; espacios: 22 extremos exactos, 99.792 muestras fraccionarias, 425.784 muestras del raster optimizado y once rechazos, con datos generados y fixture privado CD32. Windows Clang UBSan del control público también PASS. Regresión del compositor existente: 156 escenarios PASS en Windows ASan y Linux ASan/UBSan/LSan. 104 pruebas Python PASS. Los recursos comerciales permanecen privados.

El preflight CPU sintético a 1280×900 y 1.000 celdas HD diagnósticas detectó que consultar mapas por cada píxel no basta: media escalar 31,8014 ms. `RasterizeMissionVisualImage` prepara consultas densas acotadas dentro de la llamada, sin copiar celdas ni dejar punteros prestados después de ella; misma salida/checksum, media 2,24066 ms y preparación de imagen 2,61044 ms (Clang 21 `-O2`, cinco rasterizaciones por ruta/diez preparaciones). El objetivo CMake `openfodder_visual_benchmark`, excluido de la compilación habitual y de CTest, reproduce el ensayo sin datos comerciales. El preflight de carga artística permanece intacto. Los buffers de salida/consulta tienen un límite propio de payload de 64 MiB y rechazan antes de asignar si lo exceden; no representan una medición de pico RAM/VRAM. No se atribuyen a este ensayo 60 Hz reales, p95/p99 o latencia SDL. Un recurso sin resolver se rechaza; no permite publicar HD parcial.

**Pendiente:** publicación SDL con contrato vigente/linaje y recuperación completa, programación en el hilo de vídeo sin alterar sus reconocimientos ni eventos, transformación inversa de la imagen realmente publicada, selección de actores comprobada antes de activar sus traslaciones, controles lógicos OFF/ON N=0/1/5/irregular y cualificación SCR60.4. No hay PASS de misión, cadencia real de 60 Hz ni aceptación visual/jugable nueva. No reutilizar la CI de SCR60.2 como validación de estas diferencias.
