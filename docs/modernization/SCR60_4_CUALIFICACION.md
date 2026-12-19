# SCR60.4 — cualificación técnica y revisión CD32

**Estado 19-12-2026: SCR60.4 COMPLETADO TÉCNICO; copia habilitada y valoración de Miguel PENDIENTE.** [CI pertinente](evidence/scr60-4-ci-5493f8f7-20261219.json): Windows push/PR, Linux PR y H6 PASS; el push Linux duplicado sigue en curso, sin PASS atribuido ni cancelación. Mismo Source/configuración/pruebas Linux, sin cobertura obligatoria nueva en el duplicado; solo el mantenimiento de master es específico de evento y no se ejecuta en esta rama. Source `12b0f415…8f316`. SCR60.3 cerró en `480e336f` con CI5/5 PASS; SCR60.4 encontró y corrigió el ciclo de recuperaciones del ratón inactivo. [Corrección](evidence/scr60-4-idle-input-20261219.json), [medidas y controles](evidence/scr60-4-local-20261219.json).

## Qué cambia en el juego

Modo opt-in de presentación hasta 60 Hz para el recorrido CD32 M2P1/mapm2. La cámara y las traslaciones terrestres compatibles usan datos propios de dos extremos; el mundo lógico, reloj, RNG, dirección/frame, colisiones y visibilidad clásica siguen nativos. Panel y cursor mantienen su espacio. La selección usa la identidad del actor mostrado y valida su acción nativa; ante ambigüedad se solicita imagen nativa y la pulsación rechazada exige soltar antes de reintentar. El reposo del ratón ya no destruye repetidamente la pareja temporal. Una pulsación mantenida cuyo token caduque puede requerir soltar y reintentar; su comodidad/continuidad jugable queda pendiente de Miguel, manteniendo el rechazo seguro de entradas antiguas.

El terreno del recorrido sigue clásico. La casilla HD de mapm1, arte, bancos, firmas, referencias H3 y piloto anterior se conservan. F11 ajusta la imagen a la ventana; no amplía el viewport lógico ni activa16:9 nativo. No es cobertura global de H4/H7/H8 ni aceptación visual.

## Medidas proporcionadas

Observadores privados del mismo Source, relojes normales y audio Amiga activo con dispositivo dummy. Windows usa D3D11 real; Linux WSL usa SDL dummy/software. Se mantienen los tres IRQ por paso lógico y los contadores quedan congelados durante pausa. Las medidas incluyen el coste del observador y no acreditan latencia física de monitor/sonido.

| Entorno | Densidad | Publicaciones | Cámara distinta | Consumidor p95/p99 ms | RAM pico MiB |
|---|---:|---:|---:|---:|---:|
| windows-display | 8× | 274 | 143 | 8.97 / 10.62 | 134.5 |
| windows-display | 12× | 274 | 145 | 9.83 / 11.48 | 170.2 |
| linux | 8× | 271 | 146 | 5.32 / 6.25 | 69.7 |
| linux | 12× | 271 | 147 | 7.66 / 8.04 | 102.0 |

Windows: ventana1920×1350; dos cambios F11 hasta3840×2160 y regreso, tres épocas confirmadas y publicación recuperada. La prueba12× registra253publicaciones tras pausa, edad visual p95≈74ms y evento físico→manejador nativo≈3ms. Los intervalos activos tienen p95≈20ms/p99≈21ms, con transitorios mayores al reconstruir la pareja. **No se declara60Hz constantes.** Los CSV completos conservan pausas/transitorios; no se usa un promedio de FPS como puerta. Alpha intermedio no significa imagen distinta: se cuentan aparte las muestras con cámara fraccionaria o desplazamiento HD cuantizado y las posiciones de cámara diferentes.

La carga fría se informa aparte; no se oculta dentro de percentiles estables. El mayor pico observado del proceso con consulta GPU es≈236,5MiB de RAM residente y≈374MiB de compromiso. DXGI registra≈167,8MiB locales y≈74,6MiB no locales del proceso, hasta4K; la suma de los dos segmentos GPU queda por debajo de512MiB en este control. El payload de las dos texturas vivas llega a≈25,8MiB. No se suma RAM y memoria GPU compartida como si fueran disjuntas. Son observaciones de esta máquina/recorrido, no una prueba física del equipo mínimo ni una reserva de memoria disponible. El inventario CIM no estuvo disponible; no se cambiaron herramientas ni permisos globales.

La consulta de memoria usa el dispositivo D3D11 propio publicado por [SDL](https://wiki.libsdl.org/SDL3/SDL_GetRendererProperties) y su contabilidad de proceso mediante [DXGI](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/nf-dxgi1_4-idxgiadapter3-queryvideomemoryinfo). No se invoca una reserva de memoria. Los límites de carga y rechazo siguen activos.

## Recuperación, equivalencia y sanitizadores

Manifiesto corrupto y fallo de subida SDL: cuatro controles reales Windows/Linux, cada uno con1.899estados exactos y audio activo. El recurso inválido se rechaza; la subida fallida produce una recuperación clásica completa, una única incidencia y liberación de los extremos. Se reutilizan solo porque productor, consumidor, SDL, Surface y configuración afectados no cambiaron en la corrección del ratón; el replay omite el adaptador de entrada física. El emisor público de observadores exige una salida nueva fuera de Source.

SDL:1.152.000píxeles/40rechazos-recuperaciones, sin texturas vivas; permiso/cronología: máximo tres capturas y liberación comprobada. Entrada real actualizada:27.500casos de selección,64observaciones inactivas y16retenidas sin recuperaciones repetidas,544.000coordenadas y864casos comunes GUI/ventana/F11. Windows ASan/UBSan y Linux ASan/UBSan/LSan pertinentes PASS;104Python PASS. No se recompilaron runtimes ni se relajaron referencias o rechazos.

La copia canónica sin observadores conserva1.899estados por modo:scroll12×,scroll8×,H4nativo y clásico independiente. Se usa el mismo SDK y audio Amiga; no se entrega soporte nuevo del mixer PC. El final de estos replays es agotamiento de entrada, **no victoria**. H3 del Source corregido:11fases/11.361estados por sistema, dos pasadas y rechazo de mutaciones; comparación con base fijada PASS. Linux: motor completo ASan/UBSan, publicación activa y pausa con ASan/UBSan/LSan PASS. [CI exacta y cobertura reutilizada](evidence/scr60-4-ci-5493f8f7-20261219.json). No se repiten controles válidos por el cierre documental/herramientas sin cambio de Source.

## Revisión y recuperación

La guía de uso estará en [REVISION_SCR60_CD32.md](REVISION_SCR60_CD32.md). Copia privada independiente, perfiles/sesiones separados y recursos originales cotejados; no contiene cambios en partidas anteriores. El piloto H4 mínimo anterior conserva su SHA`d3947663…e033` y su lanzador. Los preflights de scroll12×/8×, nativo y clásico PASS. El ejecutable nuevo SHA`00886441…c7f5` está habilitado después de superar la cobertura pertinente y los preflights. La aceptación visual/jugable/audible sigue pendiente.

**Única siguiente tarea autorizada:** valoración visual/jugable/audible de Miguel. La ejecución técnica se detiene aquí. No iniciar otro hito, B, arte, 16:9 o H4 global.
