# Plan operativo — OpenFodder 3.1
**ENEMIGOS.SDL3.M2P1 cerrado; fundido aceptado; Windows PASS/Linux pendiente, SESION parcial.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. [Reglas](../../AGENTS.md) · [Alcance](ALCANCE_H0_H10.md).

**Aceptación transversal.** [Manual CD32](ACEPTACION_MANUAL_ORIGINAL.md) obligatorio, prevalece sobre disquetes; verificar controles Windows e ID aplicables sin ampliar tarea. SESION.CD32.1 incluirá CA02/SE05–06; no anticipar H9.

## Preparación artística · en espera del flujo retail
[Plan artístico CD32](PLAN_ARTISTICO_CD32.md) conservado; suelo M2P1 y luego vegetación/objetos. Sin arte/integración nuevos autorizados; prioridad sesión original.

## SESION.CD32.1 · fundido aceptado; cierre técnico bloqueado por CI
M1/A-B/cursor e intros aceptados. CI anterior `758f32be` PASS; jugar solo autorizado.
- Juego `ac969d86`, `build/cd32-original-fade`: motor `ff1c9004…079dffaf`, visor `9610f0c8…b2487501`. Negro/alfa de cuerpos/sombras conservado al cesar fundido; simulación/servicio/audio intactos. `88cc8ab7`/title, `c0ed737f`/corner y anteriores retenidos. Manifiesto `6816c491…97d933` intacto, sombras PASS; fundido aceptado. Ajuste autorizado solo del control Intro.cpp, sin cambios al juego.
- FAIL manual `sesion-20261229-202923`: M2P1 serial1512, enemigo tipo5/hoja59/frame0/slot19 en x=-2,y=0; cualificación raster bounds y fallback íntegro. Reproducido oculto antes del cambio. Corrección solo de presentación: primera fila acotada + continuación empaquetada; misma fuente, ancla y sombra única, validadores/escrituras intactos.
- Fundido: FAIL reproducido antes, PASS después en SDL dummy y D3D11 ocultos: 16 poses aceptadas, 64 pares A/B, 131.072 píxeles negros; retención, cambio de escena, recuperación y rechazo de transferencia inválida. A/B/sombras/oclusiones aliados/enemigos, sangre 72 pares/24 capturas, esquina222, oráculo clásico7.662.288/99 bordes y límites/fallback PASS. Input10.941/Python124/inventario previos compatibles, sin renovar huellas. Límite previo: oclusión software dummy FAIL/D3D11 PASS, aserción intacta. CI pendiente.
- Partida `ac969d86`/`sesion-20261230-104454` PASS técnico: motor exit=0, 29.303 dibujos/0 fallos, 5.414 escenas; cero rechazos/cobertura/desconexiones/fallback registrados. Una transición y lienzo576×492 al salir. Sin oráculo ni contador del fundido/A-B manual; Miguel confirma desaparición y acepta fundido antes de Heroes in Victory. Incidencia conservada, servicio íntegro, confusión KIA descartada.
- M1: cuerpos/sombras/paleta/fundidos en vista compacta 320; no inventar terreno ni interacción en bandas negras. Mundo amplio 352 interactivo, HUD48 prioritario y cámara retenida; reglas, selección/visibilidad, mWasDrawn y simulación intactos.
- M1 previo PASS `758f32be`; inputs conservados, entrada bilateral no invalidada.
- CI `20fb15c2`: [Windows](https://github.com/Cacheirez/openfodder/actions/runs/52734551391) terminado PASS, todos los pasos, ninguno omitido; reutilizable. [Linux](https://github.com/Cacheirez/openfodder/actions/runs/52734551389) FAIL H4.1 RGB por Intro.cpp contra c6af094c: incidencia conservada y gates posteriores omitidos, NO PASS.
- Equivalencia: solo preámbulo CD32 exacto; assert final/base c6af094c intactos. Oculto PASS: 129 Python con negativos + 27.648 superficies Ubuntu/GCC15.2/ASan/UBSan; WSL histórico ausente, sin instalaciones. Solo Linux autorizado: `[skip ci]` + workflow_dispatch, Windows no duplicado. Sin referencias/aserciones rebajadas.
- Incidencias: CI `e8274273` FAIL por catálogo/procedencia, con gates posteriores omitidos entonces. Renovación autorizada `758f32be`: solo SHA textual de Fodder y cinco líneas +3, censo/aserciones intactos. `485b940d`/`sesion-20261228-183913`: M2P1 serial1561, raster bounds/fallback; fila inferior corregida sin reconstruir actor original. Contraste `23c31089`/`sesion-20261228-220631`: siete ciclos A/B sin fallo. Incidencia antigua del pelotón debajo separada, sin declararla resuelta.
- Pendiente: completar Linux; Windows PASS compatible de20fb15c2, no nueva ejecución sobre ajuste. Fundido aceptado (CA02/CA03 parcial); M2P1/arranque/caídos/reintento (SE05–06) parciales. Sin ventanas, versión/fusión ni repetir PASS compatibles.

## Piloto cerrado · enemigos tipo 5 en M2P1
Miguel acepta imagen/A-B y tres grupos de `e40ac745`; cierre técnico `e0e6ec1e`. [Evidencia completa y recuperación](https://github.com/Cacheirez/openfodder/blob/e0e6ec1e/docs/modernization/PLAN_TRABAJO.md). Solo protagonistas + infantería tipo 5; demás actores/terreno clásicos. Clásico/fallback íntegros.
- Manifiesto `build/enemy5-viewport/candidate/12x/candidate-manifest.json`, SHA-256 `6816c4913af023bd5aea8dd3e81ec022df94d48c38e5f0b630ea0f4be197d933`: 24 firmas + dos asociaciones autorizadas, 4B/0 repite 4B/1; DC conserva variante vacía. Original y 471 archivos idénticos; arte/sombras vigentes, referencias/H3/recuentos/aserciones intactos. Resolvedor 211 entradas/209 cuerpos/2 sin escritura PASS.
- CI `e40ac745` PASS: [Windows](https://github.com/Cacheirez/openfodder/actions/runs/52192214125) y [Linux](https://github.com/Cacheirez/openfodder/actions/runs/52192214249); gates/límites en el cierre enlazado.
- Manual M2P1 `sesion-20261228-000032` PASS: tres grupos, 27.599 sustituciones/0 fallos, ambos exit=0; sin oráculo. Cobertura parcial de controles/actores, no toda campaña ni variantes; detalle en cierre.
- **Incidencia conservada:** `14fa28b1`, `sesion-20261227-154155`, escena inválida y fallback al dividir; 0 fallos de cualificación. Causa sin determinar, no declarada corregida por ausencia posterior. Diagnóstico preparado y candidatos conservados; no investigar a ciegas ni abrir ventanas.

## Referencias cerradas · protagonistas y VIEWPORT.16_9.3
Protagonistas aceptados en `3691d6c7`/cierre `db968749`; [evidencias](https://github.com/Cacheirez/openfodder/blob/db968749/docs/modernization/PLAN_TRABAJO.md). Acceso `PROBAR_PROTAGONISTAS_16_9_CD32.cmd` y binarios recuperables, sin aperturas automáticas.
- VIEWPORT y SCROLL.NUEVO aceptados: [cierre, candidatos y límites](https://github.com/Cacheirez/openfodder/blob/4e2cd99fa2416a171aefe3698241a1f604b1dfcc/docs/modernization/PLAN_TRABAJO.md). 400×225 = HUD48 + mundo352; laterales solo observación. Captura576×492/margen64, cámara retenida también para entrada; mapas insuficientes conservan clásico. `PROBAR_JUEGO_16_9_COMPLETO_CD32.cmd`; original .3 en `build/viewport-fit/accepted-76315c87`, A/B/.2 conservados.

## Arquitectura y garantías
- Un bucle SDL, renderer en hilo principal, VSync sin segundo limitador; pacing alternativo único. GPU persistente, cámara interpolada sin extrapolar; cortar saltos/pausas/falta de muestras. SDL no es scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites actuales.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar. Build focal/A-B/integración; CI/equivalencia al estabilizar, sin matrices por documentación.

## Recuperación
- Referencias de recuperación de SCROLL.NUEVO y VIEWPORT en el cierre anterior.
- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
