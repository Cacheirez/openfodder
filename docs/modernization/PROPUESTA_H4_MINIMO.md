# Propuesta H4 mínimo — entrada de presentación cerrada

16-12-2026. **H4 mínimo COMPLETADO y aprobado explícitamente por Miguel.** [Cierre y alcance de aceptación](evidence/h4-min-acceptance-20261216.json). La propuesta y sus puertas siguientes se conservan como antecedentes; el control operativo del plan fija ahora la decisión sobre la propuesta de scroll visual reversible a 60 Hz.

14-12-2026. **Autorizado por Miguel tras presentar esta propuesta: H4.MIN.1–3 hasta revisión visual/jugable.** El texto siguiente conserva la delimitación sometida a autorización; el estado vigente lo fija el control operativo del plan. Preparación solicitada por Miguel tras completar el piloto CD32 y la casilla de terreno. Plan 2.74 vigente; no cierra H4 global ni autoriza scroll, 16:9, arte, escenarios nuevos o fase B.

## Objetivo y alcance que se somete a autorización

Poder componer y repetir una presentación de misión desde una entrada retenida, sin volver a consultar el estado mutable del juego. Mantener el momento de producción, la imagen y la cadencia actuales. El beneficio inmediato es arquitectónico: hacer comprobable la frontera que necesitará un futuro scroll visual; este hito no aporta todavía movimiento más fluido ni más campo visible.

Base examinada: commit `146a93941d5a524a7643a3daaffc085154c2f27e`, árbol Source `5fb52c2f6fe3069c4480928b150c919c6430f071`. PR #1 comprobada abierta, borrador y sin fusionar. La rama remota coincide con HEAD. No hay cambios posteriores en esa rama al realizar la consulta.

## Qué existe y qué falta

| Frontera | Existe en HEAD | Falta para este hito |
|---|---|---|
| Producción clásica | `Interrupt_Redraw` conserva productores y efectos; `Sprite_PrepareLegacyFrame` decide `mWasDrawn` y registros en su punto original | Ningún traslado de productores ni cambio de visibilidad |
| Órdenes retenidas | `MissionLayers.hpp`: destinos distintos, orden global, índices, recursos propios, Save/Restore y escrituras OR/cero/igual color | Sellar una entrada completa para una llamada de publicación, separada del registro que sigue recibiendo producción |
| Identidad de actores | `SoldierSemantic.hpp`: escena/slot/generación/intervalo, tick, cámara, fracciones, geometría, dirección/frame y emisiones | Explicitar que intervalo no equivale a tick lógico; no usar estos datos como reloj nuevo |
| Contrato nativo | `Surface.hpp::RecordMissionSoldier` captura `nativeAmiga8`; `WindowHD.cpp::CaptureNativeAmiga8Frame` consulta actor/propietario en esa captura | Conservar ese momento de captura, incluidos propietarios destruidos después; no moverlo a publicación por el nombre del fichero |
| Publicación clásica | `VerifyMissionAudit` copia órdenes, recoge paleta tardía y contrasta con superficies actuales; `PresentRecordedMission` valida destino y publica | Separar verificación/sellado de consumo: el consumidor no debe requerir superficies fuente vivas |
| Publicación HD | `TryRenderMissionHD` conserva composición ordenada y recuperación; consulta otra vez auditoría, superficie, escena, versión/campaña/mapa y transición de paleta | Retener contexto y paleta efectiva una vez, y pasarlos al compositor; dejar las comprobaciones del destino SDL en el sink |
| Omisión/repetición | `Video_SurfaceRender` programa 0/1/5 en pruebas, con productores/eventos fuera del bucle | Una misma entrada sellada para N consumos; con N=0 también contrastar y gestionar vida de la entrada |

Fuentes focalizadas: `Source/Fodder.cpp` (`Interrupt_Redraw`, `Video_SurfaceRender` y sus llamadores con `mSurfaceMtx`), `Source/Surface.hpp` (registro/verificación/publicación), `Source/WindowHD.cpp`, `Source/Utils/MissionLayers.hpp`, `Source/Utils/SoldierSemantic.hpp` y `Source/Sprites/Sprite_Core.cpp` (preparación/captura). Los informes H4.1/H4.6 explican antecedentes; sus pendientes históricos no sustituyen la comprobación de HEAD.

## Contrato propuesto

1. **Producción intacta.** Reglas, RNG, entrada, colisiones, reloj, fades, visibilidad lógica clásica, `mWasDrawn`, selección de dirección/frame, Save/Restore y orden mantienen sus lugares. No ejecutar productores desde el consumidor ni agrupar las dos cadencias originales en un tick inventado.
2. **Sellado tardío y síncrono.** En la ruta elegible actual de `Video_SurfaceRender`, antes del bucle N, verificar y cerrar una entrada bajo la serialización existente. Recoger la paleta efectiva en el punto actual de conversión, después de las escrituras y fades tardíos. No adelantar captura a `Interrupt_Redraw`. Los metadatos de actor/propietario ya capturados siguen siendo los de su comando.
3. **Contenido propio e inmutable.** Retener secuencia y destinos, recursos compartidos constantes, paleta/backing efectivos, identidad de escena/intervalo/destino y contexto de presentación necesario: opciones evaluadas, versión/alcance del mapa cualificado y transferencia de paleta. Reutilizar estructuras existentes; no copiar la simulación entera. El tipo concreto y reparto de ficheros se fijan en el primer microbloque. Ningún puntero a `cFodder`, `sSprite`, mapa mutable o superficie viva forma parte de la entrada.
4. **Consumo separado.** La composición recibe la entrada y recursos artísticos cualificados; no consulta `g_Fodder`, no recaptura paletas ni decide de nuevo el estado del actor. La carga/preflight y la resolución dependiente de configuración quedan en un adaptador previo al consumo. CPU produce resultado privado; SDL comprueba estado y compatibilidad del destino antes de publicar. Una comprobación de vigencia puede rechazar una entrada antigua, nunca reinterpretarla con entidades actuales.
5. **Orden y recuperación.** Mantener cuerpos, sombras independientes, terreno, HUD y cursor en sus operaciones originales; sin composición sobre una captura final clásica. Mantener OR/cero/igual color, recortes y Save/Restore. Falta de HD con clásico válido conserva el clásico de ese comando; corrupción/geometría/recurso desconocido/fallo SDL o memoria mantienen rechazo y recuperación completa pertinente. Los desacuerdos con el oráculo siguen siendo errores, no ausencia de HD.
6. **Vida acotada.** Una entrada sellada por llamada elegible, sustituida/liberada al terminar su uso; sin cola, hilo ni retención ilimitada con N=0. Las pruebas pueden retener una entrada antigua para demostrar independencia. Escena, destino o recursos sustituidos invalidan su publicación; la composición privada sigue siendo reproducible. Pausa, overview, callbacks y demás rutas conservan sus caminos existentes; comprobar entrada/salida de pausa y la ruta HD de pausa ya existente como regresión.
7. **Sin interpolación aún.** Posiciones, cámara, frame y geometría siguen siendo los nativos. No emparejar estados anterior/actual, no extrapolar actores y no ampliar culling. Las órdenes visibles ya recortadas no demuestran cobertura de lo que revelaría una cámara desplazada: ese contrato de bordes/terreno y el emparejamiento temporal pertenecen a la propuesta posterior de scroll.

## Primer cambio reversible y secuencia propuesta

**H4.MIN.1 — sellado clásico (REQUIERE APROBACIÓN).** Introducir la entrada y extraer verificación/sellado del consumo clásico, una vez por llamada elegible, antes de 0/1/5. Conservar camino clásico independiente y configuración opt-in actual. El consumidor usa la entrada sellada sin invocar de nuevo el oráculo; el oráculo se ejecuta al sellar, también con cero. No modificar simultáneamente el compositor HD. Criterio: igualdad exacta de imagen/índices/fondos guardados y estado observado frente a la ruta anterior; una entrada retenida se recompone tras sustituir sus fuentes, y el sink rechaza publicarla sobre otro destino. Commit, evidencia y relevo antes del siguiente microbloque.

**H4.MIN.2 — consumo HD del mismo contrato (REQUIERE APROBACIÓN).** Extender el sellado con contexto y paletas que hoy lee `TryRenderMissionHD`, conservando el momento de captura nativa de actores/propietarios. Eliminar esas lecturas del consumidor de misión activa. Mantener cuerpos/efectos y la única casilla cualificada 8×/12×, clásico independiente y pausa vigente. Criterio: mismo resultado y decisiones por comando a igual estado, retención independiente y recuperación sin escritura parcial. No ampliar bancos ni arte. Depende de MIN.1 publicado y válido.

**H4.MIN.3 — cualificación y coste (REQUIERE APROBACIÓN).** Cerrar la matriz aplicable, medir bytes de entrada/recursos compartidos sin doble cómputo, pico/transitorios, tiempo de sellado/composición y p95/p99 con protocolo y entorno identificados. N=0 debe liberar sin acumular; N=5 reutiliza una entrada. Mantener preflight actual de 64 MiB, sin subir constantes ni reservar presupuestos futuros. Si hay coste incompatible, corregir dentro del contrato o detener con evidencia; no aprobar por promedio aislado. Depende de MIN.2; cierre técnico y revisión jugable de Miguel antes de proponer scroll.

La autorización solicitada comprende estos tres microbloques de **H4 mínimo**, uno activo cada vez, con continuación autónoma solo tras cumplir sus criterios y publicar el relevo. No comprende H4 global ni los hitos posteriores.

## Validación proporcionada y salida del hito

- Fixtures focalizadas: adaptar `check_mission_recording.py` y las pruebas de composición/recuperación existentes, con mismo estado y 0/1/5 consumos. Incluir escrituras/paletas tardías, destrucción y sustitución de fuentes/destinos de igual tamaño, orden/recortes/sombras, Save/Restore y fallo real inyectado. Comparar todos los bytes pertinentes, no solo una captura final. Retener una entrada, avanzar/mutar el origen y exigir resultado privado idéntico; publicación obsoleta rechazada. Asegurar que un consumidor no llama a productores ni escribe `mWasDrawn`.
- Guardas de visibilidad y replays deterministas Windows/Linux: H3 original 11 fases/11.361 estados, sin cambiar referencias; control CD32 existente con 0/1/5, mismo estado/entrada y cobertura observada de cuerpos/efectos/casilla 8×/12×. Ampliar la observación solo si la nueva frontera expone una diferencia; 1899 estados previos sin victoria no acreditan misión ganada.
- ASan Windows MSVC, UBSan Windows Clang y ASan/UBSan/LSan Linux ya preparados, focalizados en cambios de propiedad/retención, composición y rechazo. Mantener checks CI aplicables y cobertura de concurrencia existente si se toca sincronización; este diseño no añade un hilo. No reconstruir herramientas ni reabrir la limitación conocida de Clang ASan Windows.
- Antes de entregar ejecutable: CI Windows/Linux pertinente verde, H3 y cualificación del candidato; después Miguel comprueba piloto, casilla, continuidad, pausa/reanudación y recuperación observable cuando proceda. Una igualdad automática no constituye aceptación visual/jugable.

Los PASS previos siguen cualificando el Source actual, no una futura implementación. No repetir builds/H3/sanitizadores/CI por esta propuesta documental. Las comprobaciones de MIN.1 y MIN.2 se conservan si identidad y alcance permiten reutilizarlas en MIN.3; no repetir la matriz completa al cerrar cada documento.

**Salida:** entrada independiente y consumidor de misión activa sin lecturas del mundo, equivalencia 0/1/N demostrada, vida/coste medidos, fallback vigente y revisión jugable registrada con sus límites. Si una dependencia exige cambiar cadencia, garantías o alcance, detener y someterla a decisión. No declarar H4 completo ni que 60 Hz/16:9 ya sean viables solo por superar esta puerta.

## Estado al entregar la propuesta y continuación

Preparación documental completada; Source, arte, ejecutables, lanzadores, datos privados y referencias intactos. Implementación H4 mínimo: **PENDIENTE DE APROBACIÓN**. Ninguna prueba de código nuevo ejecutada ni aceptación nueva atribuida a Miguel.

Siguiente acción única recomendada: autorizar o ajustar **H4.MIN.1–3** con el alcance anterior; el primer trabajo sería MIN.1. Después, proponer un prototipo reversible de scroll a 60 Hz con fixture/fase de recorrido suficiente, identidad temporal, cobertura de bordes, entrada y métricas; requiere aprobación separada. 16:9 depende de esa evidencia y de separar campo visual de visibilidad lógica, también con aprobación propia. Evitar entretanto lotes artísticos y un rediseño general del motor: no resuelven esta dependencia.
