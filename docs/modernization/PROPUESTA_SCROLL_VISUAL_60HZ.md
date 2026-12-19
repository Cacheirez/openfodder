# Propuesta — scroll visual reversible a 60 Hz

16-12-2026. **SCR60.1–4 AUTORIZADOS explícitamente por Miguel:** «autorizo **SCR60.1–4**, prepara el prompt para continuarlo en un nuevo hilo». [Autorización y relevo](evidence/scr60-authorization-20261216.json), [prompt del nuevo hilo](PROMPT_SCR60_NUEVO_HILO.md). H4 mínimo queda completado con su [aprobación del piloto](evidence/h4-min-acceptance-20261216.json). Plan 2.74 vigente. Alcance aprobado del nuevo hito; implementación todavía NO INICIADA. No cierra H4 global.

## Resultado de producto y alcance

Conseguir un desplazamiento de cámara más continuo en una única fase o fixture CD32 con recorrido horizontal y vertical suficiente. Presentar hasta 60 veces por segundo interpolando estados visuales retenidos, manteniendo las reglas, el RNG, las colisiones, el reloj lógico, los frames/direcciones elegidos por el motor y su visibilidad clásica. La opción estará desactivada por defecto y el piloto H4 aceptado seguirá disponible como control y recuperación.

El alcance incluye cámara y traslación visual de actores compatibles para que el movimiento del mundo resulte coherente. No incluye nuevos frames de animación, mezcla de poses, arte nuevo, producción de terreno, viewport 16:9, ampliación de visibilidad lógica, una misión modernizada integral ni fase B. El audio mantiene sus eventos y reloj actuales: una presentación extra no vuelve a emitir sonidos.

El beneficio buscado es perceptible jugando, no un contador de FPS mayor. La viabilidad de 60 Hz todavía debe medirse; si el coste o la cobertura impiden un prototipo útil, se presentará el límite observado antes de ampliar el motor o la infraestructura.

## Base comprobada y dependencias que faltan

| Base de código actual | Lo que permite reutilizar | Dependencia de SCR60 |
| --- | --- | --- |
| `MissionFrame.hpp`, `Surface.hpp::SealRecordedMission` | Órdenes y salida clásica propias, verificadas en la conversión tardía | El intervalo de publicación no identifica por sí solo un paso lógico; hacen falta identidad temporal y linaje de dos entradas |
| `MissionHDInput.hpp`, `WindowHD.cpp::PrepareMissionHD` y consumidor sellado | Arte, paletas, opciones y contexto retenidos; consumo sin consultar el mundo | Resolver también la región y las coordenadas necesarias para una cámara visual diferente |
| `SoldierSemantic.hpp` y captura nativa en los productores | Escena/slot/generación, tick, cámara, fracciones, geometría y recursos | Probar coordenadas de mundo, unidades/fracciones, identidad y cambios discretos; no reconstruir propietarios desde su estado posterior |
| `Camera.cpp`, bucle de `Fodder.cpp` | Cámara lógica y secuencia nativas | Localizar el punto seguro para presentar a 60 Hz y mantener la propiedad del hilo SDL y la entrada |

En la ruta normal, `Fodder.cpp` espera tres interrupciones para avanzar la misión; `mSleepDelta` tiene un valor inicial de 20 ms y el código distingue la interrupción de vídeo de la lógica. **No se deduce que la simulación avance a 50 o 60 Hz por contar presentaciones.** SCR60.1 documentará las cadencias efectivas, incluidas las diferencias de replay y pausa. No se cambiarán `mSleepDelta`, `mPhase_InterruptTicks`, el scheduler lógico ni el reloj de animación para obtener 60 FPS.

`MissionFrameCurrent` rechaza intervalos antiguos y destinos sustituidos. Un par temporal requerirá un contrato de publicación específico, ligado a la escena/destino vigentes y a su linaje. No se quitará esa protección ni se reetiquetarán entradas antiguas como actuales para reutilizarlas.

## Contrato temporal propuesto

- Sellar en límites reales del paso lógico; conservar por separado su identidad monótona, tiempo lógico observado y momento de captura. Varias publicaciones del mismo paso no crean estados nuevos. Tratar el desbordamiento de contadores cortos y los saltos de tick de forma explícita.
- Interpolar entre dos estados consecutivos compatibles ya conocidos. Propuesta inicial: presentación retrasada aproximadamente un periodo lógico nativo para disponer de ambos extremos, con `alpha = clamp((t_visual - t0)/(t1 - t0), 0, 1)`. La latencia añadida se medirá y Miguel valorará su efecto; no se extrapola para ocultarla ni se retrasa el audio.
- Cámara: interpolar su posición visual sin escribir en `mCameraX/Y`, ni alimentar aceleración, panning o culling lógicos. Reconstruir las coordenadas y fracciones según el formato nativo comprobado; no interpretar a ciegas una fracción almacenada en `int16_t`.
- Actores: emparejar por escena/slot/generación y contrato de recurso/ancla compatible. Interpolar solo traslaciones verificadas; altura y estados especiales conservan inicialmente su valor discreto. Conservar pose, dirección, paleta, operaciones y orden del extremo temporal mostrado, todos elegidos por el motor. Al llegar al extremo siguiente se publica su estado completo. No interpolar índices de frame ni fundir imágenes.
- Soldados, sombras independientes, objetos y efectos mantienen su identidad y su turno. Las sombras no se fusionan con el cuerpo ni se recolocan deduciendo una relación no probada. Altas/bajas, reciclado de slot, cambios de recurso/ancla, teletransporte, fade, cambio de escena y cualquier correspondencia ambigua usan el estado nativo y reinician el emparejamiento pertinente.
- Si altura, salto o agua alteran la relación cuerpo/sombra, el conjunto conserva su estado nativo discreto hasta disponer de un contrato comprobado para ese caso; no se suaviza una parte dejando la otra incoherente.
- Separar una discontinuidad temporal legítima de un error real. La falta de pareja compatible permite presentar la entrada nativa válida; geometría, recursos o SDL inválidos conservan el rechazo y la recuperación clásica completa. La falta de HD conserva únicamente el clásico válido ya comprobado, con sus métricas de continuidad.

## Región visible, operaciones y entrada

Un cambio de cámara puede revelar píxeles que el registro nativo ya había recortado. H4 mínimo no acredita una banda de borde completa ni una recomposición arbitraria del terreno. **No basta con trasladar el framebuffer final ni con mover solo las capas HD sobre una captura clásica.**

SCR60.2 conservará, en los puntos nativos correctos, los descriptores y recursos necesarios antes del recorte, junto con fondo y márgenes comprobados. La banda se calculará por el desplazamiento entre cámaras, extensión de sprites/sombras y márgenes reales; se acotará y medirá. No se ampliará `mWasDrawn`, la detección de enemigos, los blancos o la visibilidad lógica para rellenarla. No se volverá a ejecutar la simulación o un productor con efectos laterales para obtener píxeles adicionales.

La composición privada debe conservar las operaciones originales y su orden: índices y paletas, transparencias, escrituras de cero o igual color, recortes, oclusiones en ambos sentidos, destinos y Save/Restore. También debe demostrar que el fondo inicial y las restauraciones no dejan restos de actores al cambiar la cámara o una posición visual. Si un tipo de operación necesario no admite una transformación verificable, se documenta y se detiene esa ampliación; no se sustituye por una superposición aproximada.

HUD, paneles, menús y cursor se clasifican explícitamente por espacio de coordenadas; el HUD no se desplaza con el mundo. Cada presentación publicada conserva su transformación inversa. Un clic se interpreta respecto a la imagen realmente mostrada, se convierte a intención en coordenadas de mundo y se entrega una sola vez a la ruta lógica original. Se conservan elegibilidad, alcance y restricciones clásicas: una banda meramente visual no concede blancos ni órdenes nuevos. No se aproxima un clic a otro destino para ocultar un error de correspondencia. Captura de ratón, resize y cambios de modo invalidan transformaciones anteriores.

La pausa, overview, callbacks y transiciones usan su ruta nativa. Al entrar/salir se reinicia el historial temporal y se conserva la semántica de la pausa; el tiempo pausado no avanza `alpha`. Debe verificarse la transición visible a la imagen congelada, con sus posibles límites, antes de entregar el prototipo. Las presentaciones extra no repiten eventos, órdenes, ticks ni audio. El bombeo de eventos y su consumo lógico se documentan aparte del planificador visual; no se llama a `eventsProcess()` más veces por dibujar más.

La latencia temporal también puede separar la posición visible de un actor de la que usa la selección lógica. SCR60.1 debe fijar su contrato de hit-test/reproyección: conservar la identidad del actor mostrado, comprobar que su escena/generación y elegibilidad nativas siguen vigentes y mantener las prioridades/reglas originales de selección. La simple conversión del cursor a coordenadas de mundo no acredita este caso. La cámara será el primer resultado visible; la traslación interpolada de actores solo se activará cuando sus clics estén resueltos y comprobados. Si resolverlo exige cambiar reglas o garantías, se detiene y se somete esa decisión a Miguel.

## Fase o fixture y recursos

**Fase/fixture exacto: por seleccionar y documentar en SCR60.1**, antes del trabajo de recomposición. Se buscará una fase CD32 original con margen suficiente en ambos ejes, preferentemente del banco ya cualificado; alternativa: un fixture privado acotado con mapa y recursos originales verificados. Su identidad, hashes, posiciones iniciales y recorrido reproducible quedarán fijados. No se fuerza la pequeña M1P1 como prueba de cámara.

El recorrido debe cruzar límites de casilla, cubrir movimientos horizontales/verticales/diagonales, detención/inversión, bordes y oclusión entre actores y terreno. Usará actores y estados ya cualificados; no presupone una victoria ni una campaña completa. Si exige recursos/familias no cubiertos, no se admiten bancos ni firmas a ciegas: se propone otro fixture válido o se solicita ampliar el alcance.

El terreno del recorrido puede permanecer clásico válido. La casilla HD actual tiene contrato específico de `mapm1`; se conserva como regresión y no se traslada a otro mapa desactivando su hash. No se produce terreno ni arte adicional para esta prueba.

## Microbloques y puertas de salida

Todos están **AUTORIZADOS por Miguel el 16-12-2026**, con una sola tarea activa, commits/evidencias y actualización del relevo por bloque; continuación autónoma solo si se cumple la puerta anterior dentro de este alcance. El arranque del nuevo hilo es únicamente SCR60.1; los demás bloques dependen de sus puertas y no requieren una nueva autorización rutinaria.

| Bloque | Objetivo y resultado verificable | Dependencia / puerta |
| --- | --- | --- |
| **SCR60.1 — contrato y fixture** | Auditar relojes/hilos, identidad temporal, coordenadas, entrada y cobertura; fijar una única fase/fixture y su control nativo reproducible. Inventario de operaciones y recursos necesarios. | H4 mínimo aceptado. Salida: contrato y fixture con identidad/hashes y criterios reproducibles. Si requieren una decisión o alcance nuevos, detener antes de SCR60.2. |
| **SCR60.2 — datos y bordes retenidos** | Preparar el par y su región completa; composición pura a cámara nativa/extremos exactos, con orden, fondo y Save/Restore comprobados. Todavía sin activar 60 Hz en juego. | SCR60.1 publicado. Salida: equivalencia de extremos, bordes/oclusiones y rechazos; consumo sin mundo vivo. Si los datos actuales son insuficientes, resolver solo esta dependencia o elevar el cambio de alcance. |
| **SCR60.3 — presentación reversible** | Activar planificación visual hasta 60 Hz, interpolar cámara y traslaciones compatibles, integrar espacios HUD/mundo e inversa de entrada. Opción OFF vuelve al piloto H4 nativo; clásico independiente conservado. | SCR60.2 válido. Salida: identidad lógica con opción OFF/ON y N=0/1/5/irregular, imágenes intermedias sin huecos/restos y eventos/órdenes/audio no duplicados. |
| **SCR60.4 — cualificación y revisión** | Cerrar pausa/transiciones, fallos y ciclo de vida; medir coste/cadencia/latencia, ejecutar controles pertinentes y preparar copia independiente con recuperación. | SCR60.3 válido. Salida técnica: H3/CI Windows-Linux y sanitizadores pertinentes PASS. Después valoración visual/jugable explícita de Miguel; no iniciar otro hito automáticamente. |

## Validación y presupuesto

1. **Lógica:** mismo replay/entrada lógica, mismo estado clásico con OFF/ON y 0/1/N presentaciones, incluidas irregulares; RNG, `mWasDrawn`, visibilidad, colisiones, reloj, dirección/frame, cambios de estado y entrada. Mantener H3 fijado de 11 fases/11.361 estados por sistema y rechazos/mutaciones pertinentes. Un replay agotado sin victoria no gana una misión.
2. **Imagen y coordenadas:** extremos iguales al compositor nativo en el mismo estado; puntos intermedios con terreno completo, varios actores, sombra independiente, borde, oclusión, escrituras y Save/Restore. Ratón en imagen mostrada, HUD, resize, pausa/reanudación y discontinuidades. Un recurso inválido nunca se transforma en «falta de HD».
3. **Vida y coste:** como presupuesto inicial, dos extremos retenidos y como máximo una entrada transitoria adicional, contando lo que siga en consumo. Sin cola ilimitada ni espera del simulador por el consumidor; si se agota el cupo, omitir captura/presentación y reiniciar la pareja discontinua con seguridad. Medir datos propios/compartidos sin duplicar, picos RAM/VRAM, temporales, retención y liberación al salir/OFF/fallo.
4. **60 Hz:** medir el intervalo de presentación, trabajo de preparación/composición/subida/presentación, bloqueo de mutex, p50/p95/p99, fallos de plazo y oportunidades realmente interpoladas. Objetivo de cadencia: 16,67 ms; documentar máquina, backend, resolución y densidad 8×/12×. No aceptar por FPS promedio ni vender una repetición idéntica como interpolación. No subir el límite actual de activos ni instalar/reconstruir herramientas por rutina para conseguir el objetivo; si el coste medido obliga a ello, detener y justificar la decisión.

Las pruebas se eligen por el cambio y su puerta; se reutilizan evidencias válidas y se ejecutan las matrices completas exigidas antes de entregar el nuevo ejecutable. No se repiten builds o H3 por ajustes documentales. No se exige una campaña completa ni cobertura artística nueva para probar este desplazamiento.

## Autorización registrada y siguiente paso

**Decisión recibida: SCR60.1–4 autorizados con el alcance anterior.** La autorización incluye seleccionar y usar diagnósticamente una única fase/fixture CD32 según estos criterios; no concede permiso para ampliar sus familias/recursos o aceptar otra misión. Primera tarea única del nuevo hilo: **SCR60.1, contrato temporal y elección del fixture**.

Al cerrar SCR60.4 se espera la valoración de Miguel sobre fluidez, latencia, continuidad, entrada, pausa y recuperación. El viewport 16:9 y H4 global se valorarán después, con propuesta y autorización propias. Evitar entretanto lotes artísticos y un rediseño general: el punto de control útil es demostrar que el scroll visual desacoplado funciona dentro de estas garantías.
