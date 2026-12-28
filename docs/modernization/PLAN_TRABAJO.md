# Plan operativo — OpenFodder 3.1
**ENEMIGOS.SDL3.M2P1 cerrado/PASS; SESION.CD32.1 pendiente de producto.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. [Reglas](../../AGENTS.md) · [Alcance](ALCANCE_H0_H10.md).

**Aceptación transversal.** [Manual CD32](ACEPTACION_MANUAL_ORIGINAL.md) obligatorio, prevalece sobre disquetes; verificar controles Windows e ID aplicables sin ampliar tarea. SESION.CD32.1 incluirá CA02/SE05–06; no anticipar H9.

## Preparación artística · en espera del flujo retail
[Plan artístico CD32/72 fases](PLAN_ARTISTICO_CD32.md) conservado: suelo M2P1, después vegetación/objetos por familia. Teselas/variantes efectivas pendientes; sin generación/integración autorizada. Prioridad actual: sesión original CD32.

## SESION.CD32.1 · recorte inferior corregido; fallo real pendiente de contraste
Miguel acepta intros negras. Sangre/A-B y caídos sin cierre: fallo en nivel 2 al alternar TAB. Se continúa la corrección autorizada con pruebas ocultas, sin ventanas/arte/referencias nuevos. Primer resultado: caso focal reproducido/corregido. Revisar el caso real antes de estabilizar. M1P1→M2P2; interacción lateral aplazada.
- Incidencia `485b940d`, `sesion-20261228-183913`: cuatro ciclos A→B; `semantic soldier raster bounds`/`soldier_qualification`, M2P1/131073, serial 1561, dos fallos, arte disponible. Visor exit=1 y fallback clásico correcto. No atribuirlo a TAB ni cerrar con un PASS focal: falta identidad/geometría del actor original.
- Nuevo `build/cd32-original-bounds`: motor SHA-256 `317a94b3…f3b32eb`, visor `6013cc6f…64b600f`; lanzador original preparado, sin ejecutar. `485b940d`/`build/cd32-original-blood`, `4a772e32` y demás conservados. Manifiesto `6816c491…97d933` intacto, sin firmas/arte nuevos. Commit local, PR #1 borrador.
- Caso focal: ClipBottom admite fila inclusiva `viewHeight+31`; lienzo 492 solo admite 0..491. Se reproduce el mismo error en fila 492; el productor limita ahora `viewHeight` a `canvasHeight-32`, sin relajar validadores. Diagnóstico del primer fallo ampliado con actor/frame/slot, geometría y extensión del banco. No demuestra aún la causa exacta de la sesión original.
- PASS: build/preflight, 123 Python, 24 capturas con banco CD32/oráculo (ocho de borde nuevos, última fila válida), 72 pares A/B, ambas direcciones/F0..3, 1.536 oclusiones cero/OR, pintura negativa, Save/Restore y nacimiento inválido. Dos fallos inyectados conservan fallback. GPU/99 bordes/mapa estrecho/UI negra y recuperación ante límites inválidos PASS. Inputs `build/cd32-original-bounds`; antes/FAIL en `build/cd32-original-blood/bounds-before.log`.
- PASS compatibles de `485b940d` reutilizados: catálogos/direcciones, entrada, protagonistas/enemigos con sombras, reloj H2.6 y PCM/UBSan. Se mantienen nacimiento/raíz común/altura/cadencia/orden, recortes y A/B/fallback; paquete 1.341.576 bytes, sin cambiar simulación. Evidencia en ese commit e inputs conservados.
- Real previo `sesion-20261228-180812`: ambos exit=0, sangre 357 derecha/357 izquierda (comandos), 8.672 sustituciones/0 fallos, cero rechazos/cobertura/fallback/desconexiones registrados; sin oráculo activo. No probaba TAB entonces; la sesión posterior sí registra ocho alternancias, pero falla.
- Pendiente: contraste manual en M2P1, sangre/anclas/altura/oclusiones/A-B y caídos; reintento sin confirmar. Intros negras aceptadas. CI Windows/Linux al estabilizar. Referencias/H3/recuentos/aserciones y 266/266 datos CD32 intactos; sin cierre global H4/H5/H9. Incidencia antigua del pelotón debajo, conservada por separado.

## Piloto cerrado · enemigos tipo 5 en M2P1
Miguel acepta imagen/A-B y tres grupos de `e40ac745`; cierre técnico `e0e6ec1e`. [Evidencia completa y recuperación](https://github.com/Cacheirez/openfodder/blob/e0e6ec1e/docs/modernization/PLAN_TRABAJO.md). Solo protagonistas + infantería tipo 5; demás actores/terreno clásicos. Clásico/fallback íntegros.
- Manifiesto `build/enemy5-viewport/candidate/12x/candidate-manifest.json`, SHA-256 `6816c4913af023bd5aea8dd3e81ec022df94d48c38e5f0b630ea0f4be197d933`: 24 firmas + dos asociaciones autorizadas, 4B/0 repite 4B/1; DC conserva variante vacía. Original y 471 archivos idénticos; arte/sombras vigentes, referencias/H3/recuentos/aserciones intactos. Resolvedor 211 entradas/209 cuerpos/2 sin escritura PASS.
- CI única `e40ac745` PASS: [Windows](https://github.com/Cacheirez/openfodder/actions/runs/52192214125) 65/65 CTest y 122 Python; [Linux](https://github.com/Cacheirez/openfodder/actions/runs/52192214249) 63/63 Release y 63/63 ASan. H3 11 fases/11.361 estados, 29 demos, ASan/UBSan/LSan/TSan, publicación/pausa, C01, HD8/12 y seis claves PASS. Solo Discord omitido (no gate); arte offline previo reutilizado sin invalidación.
- PASS manual M2P1/Windows ratón alternativo, `sesion-20261228-000032`: tres grupos, motor/visor exit=0, 27.599 sustituciones/0 fallos, 5.625 escenas publicadas; 0 rechazos GPU/cobertura/desconexiones. Sin oráculo en esa partida. GR01 parcial a pie; IN02–03/UI01–03/AR03/EN01/TE02 parciales; no acredita toda campaña ni todas las variantes.
- **Incidencia conservada:** `14fa28b1`, `sesion-20261227-154155`, escena inválida y fallback al dividir; 0 fallos de cualificación. Causa sin determinar, no declarada corregida por ausencia posterior. Diagnóstico preparado y candidatos conservados; no investigar a ciegas ni abrir ventanas.

## Referencias cerradas · protagonistas y VIEWPORT.16_9.3
Protagonistas aceptados en `3691d6c7`/cierre `db968749`; [evidencias](https://github.com/Cacheirez/openfodder/blob/db968749/docs/modernization/PLAN_TRABAJO.md). Acceso `PROBAR_PROTAGONISTAS_16_9_CD32.cmd` y binarios recuperables, sin aperturas automáticas.
- VIEWPORT y SCROLL.NUEVO aceptados: [cierre, candidatos y límites](https://github.com/Cacheirez/openfodder/blob/4e2cd99fa2416a171aefe3698241a1f604b1dfcc/docs/modernization/PLAN_TRABAJO.md). 400×225 = HUD48 + mundo352; laterales solo observación. Captura576×492/margen64, cámara retenida también para entrada; mapas insuficientes conservan clásico. `PROBAR_JUEGO_16_9_COMPLETO_CD32.cmd`; original .3 en `build/viewport-fit/accepted-76315c87`, A/B/.2 conservados.

## Arquitectura y garantías
- Un bucle SDL, renderer en hilo principal, VSync sin segundo limitador; pacing alternativo único. GPU persistente, cámara interpolada sin extrapolar; cortar saltos/pausas/falta de muestras. SDL no es scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites actuales.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Candidato temprano: build focal, A/B e integración; CI/equivalencia al estabilizar. No repetir matrices por documentación/lanzador.

## Recuperación
- Referencias de recuperación de SCROLL.NUEVO y VIEWPORT en el cierre anterior.
- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
