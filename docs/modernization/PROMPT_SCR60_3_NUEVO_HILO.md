# Prompt — continuar SCR60.3 desde 01d530d7

18-12-2026. Relevo documental; no activa presentación ni cierra SCR60.3. CI de `01d530d70606a1b8daf46285e67bb2ec6f00b189` comprobada **5/5 PASS**: Windows/Linux push+PR y H6. [Evidencia](evidence/scr60-3-ci-01d530d7-20261218.json). Comprobarla de nuevo al arrancar; no extrapolarla a cambios posteriores de Source/configuración.

## Copiar al nuevo hilo

```text
Continúa OpenFodder en C:\Users\migue\Projects\openfodder.
Repositorio Cacheirez/openfodder, rama modernization/windows-foundation.
Base de implementación: 01d530d70606a1b8daf46285e67bb2ec6f00b189; Source 070521f545bdffc1494cc0c74facb908c8e57d62.
Trabaja en español de España. PR #1 abierta, en borrador y SIN fusionar. Nunca modificar master. No usar subagentes ni cambiar de modelo sin permiso.

AUTORIZACIÓN Y AUTONOMÍA
H4 mínimo está completado y aprobado. Miguel autorizó expresamente SCR60.1–4 el 16-12-2026. SCR60.1–2 están completados técnicamente; SCR60.3 sigue EN CURSO y es la única tarea activa. No vuelvas a solicitar esa autorización rutinariamente.
Tras cada microbloque válido, publica commit/evidencia y actualiza plan/continuidad. Continúa automáticamente dentro del hito autorizado al superar sus puertas. No confundas cierre de microbloque con fin de sesión. Detente tras SCR60.4 para valoración de Miguel, o antes ante bloqueos reales/decisiones fuera del alcance, conforme a AGENTS.md.

ARRANQUE LIGERO — PRIMERO ESTADO Y CI
1. Revisa git status --short, HEAD/ramas y PR antes de tocar nada. Conserva cambios locales y el ZIP previo no seguido. No hagas reset/checkout destructivo para volver a 01d530d7: puede haber commits documentales posteriores. Si difiere Source, identifica esas diferencias antes de reutilizar evidencia.
2. Lee AGENTS.md y solo las entradas vigentes superiores de «Control operativo — siguiente paso» en docs/modernization/PLAN_TRABAJO.md y «Arranque rápido» en CONTINUIDAD.md. El plan es autoridad de la siguiente tarea; continuidad registra lo comprobado. No recargues informes históricos completos.
3. Comprueba PR #1 y la CI exacta de 01d530d7, eventos push y pull_request. El 18-12 se observó 5/5 PASS: Windows push 50198166373, Linux push 50198166363, Windows PR 50198180434, Linux PR 50198180457 y H6 50198180779. Consulta evidence/scr60-3-ci-01d530d7-20261218.json. Si existe un fallo relevante, investígalo de forma focalizada antes de avanzar; no relances controles válidos ni canceles ejecuciones vigentes por rutina.
4. Lee docs/modernization/RELEVO_SCR60_3.md y los fragmentos necesarios de SCR60_3_PRESENTACION.md. Aplica el alcance y las puertas de PROPUESTA_SCROLL_VISUAL_60HZ.md y los contratos CONTRATO_SCR60_1.md / SCR60_2_DATOS_RETENIDOS.md según la necesidad técnica. La CI verde de la base permite continuar, no cierra SCR60.3.

ESTADO REAL DE LA BASE
- Cronología pura: dos extremos lógicos, cuatro muestras pequeñas de cámara, máximo tres capturas contando consumidores; plazos racionales hasta 60 Hz sin extrapolación ni ráfagas. Los dibujos tardíos del destino auxiliar no crean pasos del mundo principal. Los cambios del desfase cámara lógica/mapDraw reinician la pareja.
- Composición privada mundo/pantalla: recursos propios, orden, cero/OR, Save/Restore y destinos independientes. Permiso separado de escena/destino/época/caducidad, con un IRQ en vuelo; invalidación en superficie. MissionFrameCurrent permanece intacto.
- CD32 nativo: cámara272×225, panel48/ventana320, superficie352×364, pitch352. El fixture conservador288 se conserva y se añaden bordes nativos hasta X448. M2P1 es el recorrido; M1P1 solo regresión. No se ha cambiado el campo lógico.
- PASS locales: 39 extremos, 99.792 muestras fraccionarias, 425.784 del raster y once rechazos; permisos con 14 rechazos y liberación de capturas; sanitizadores pertinentes Windows/Linux. Control M2P1 real: 119 scopes cotejados, 157/158 extremos exactos y 140 capturas con pareja. El productor4 contiene un Save inicial posterior a UI y usa explícitamente el nativo; no es un PASS de composición admitida. Dos controles Windows/Linux con protocolo N1 conservan 1.899 estados exactos. Arnés clásico: 192 escenarios/384 transiciones, digest15155017350506417091; 104 Python PASS.
- OPENFODDER_SCR60_VISUAL=1 todavía activa captura/protocolo: NO hay 60 Hz en juego, inversa física ni traslaciones compatibles integradas. Los builds diagnósticos sin mixer no cualifican audio. No hay nueva aceptación visual/jugable. Evidencias: scr60-3-native-scope-20261217.json y scr60-3-pure-components-20261217.json, bajo docs/modernization/evidence.

ÚNICA TAREA ACTIVA: COMPLETAR SCR60.3
Tras verificar CI, integrar publicación SDL e inversa de entrada de la cámara; después las traslaciones compatibles y controles OFF/ON N=0/1/5/irregular. Cámara primero; actores solo cuando sus clics estén resueltos y comprobados. No iniciar SCR60.4 antes de la puerta completa de3.

CONDICIONES DE IMPLEMENTACIÓN
- Mantener reglas, RNG, colisiones, reloj lógico, mWasDrawn, visibilidad clásica, dirección/frame elegidos por el motor. No cambiar mSleepDelta ni el scheduler/handshake para obtener FPS. Presentaciones extra sin Cycle/eventsProcess, órdenes, ticks ni sonidos repetidos.
- Liberar la captura transitoria antes de desbloquear al siguiente productor: puede capturar inmediatamente. No retenerla indirectamente en MissionHDInput/cachés. Nueva composición/subida fuera del mutex de simulación y SDL en el hilo principal.
- Conservar identidades de ambos extremos y autorización temporal vigente; no debilitar MissionFrameCurrent ni reetiquetar entradas antiguas como actuales. Separar ausencia legítima de pareja de geometría/recursos/memoria/SDL inválidos. Fallos reales mantienen rechazo y recuperación clásica completa; opción OFF vuelve al H4 nativo y se conserva el clásico independiente.
- GUI, HUD y cursor permanecen en pantalla. La entrada usa el token/época de la imagen confirmada. La ruta nueva debe evitar SDL desde el trabajador mientras hay presentación extra: MapMissionMouse actual consulta geometría SDL. Mantener intacta la ruta OFF. Replay entrega intención lógica y conserva formato.
- Reproyectar temporalmente la ruta de mundo tras GUI, conservando coordenadas de pantalla para cámara/cursor. Selección aliada por orden de mSoldiers_Allocated, escena/slot/generación y reglas nativas; hotspot inclusivo X+4..+10, Y-altura-13..Y-altura. Mouse_Button_Left_Toggled consume la transición: no llamarlo dos veces. Comprobar identidad y acción nativas; ante ambigüedad, imagen nativa antes de admitir entrada, sin convertir clic en suelo, clamp ni autoaim con el botón derecho.
- Inversa: entero lógico del extremo realmente dibujado + (mapa visual − mapDraw de ese extremo). No intercambiar cámara lógica y origen dibujado. Respetar dominio/GUI/prioridad clásicos.
- Conservar orden, ceros, oclusiones, paletas, recortes y Save/Restore, cuerpos y sombras independientes. Traslaciones por comando; no mover HD sobre el cuerpo clásico final. Preparar recursos/arte cualificados para la banda revelada; consumidor sin registros ni mundo vivo. No interpolar poses/direcciones/altura ni inventar sombras.
- El terreno HD M1 conserva hash/fase; M2 puede usar terreno clásico válido. No ampliar a 16:9, H4 global, B, arte o familias nuevas. No alterar H3 (11 fases/11.361 estados) ni la referencia clásica 5e6a4f3834a0a491468ea659f45f8e5f4fb785a8.

ENTORNO Y VALIDACIÓN PROPORCIONADA
Reutiliza OPENFODDER_DEV_ROOT y environment/local-config.json, con la receta persistente de DESARROLLO.md. WSL Ubuntu fue comprobado y usado con permisos ampliados expresamente autorizados por Miguel; reutiliza el acceso para las validaciones del hito sujeto a los permisos de la herramienta, sin políticas/configuración global. No instalar/reconstruir herramientas sin consultar. Una denegación de seguridad no se sortea.
Los proyectos auxiliares build/h4-min/engine-win y engine-linux usan WindowHD.cpp diagnósticos copiados, todavía iguales al Source porque ese fichero no ha cambiado. Sincronizarlos con revisión al modificarlo; recompilar dependencias tras cambios de layout, sin mezclar objetos viejos con cabeceras nuevas. No sobrescribir ejecuciones/logs previos ni el piloto aceptado. Datos comerciales y configuración personal fuera de GitHub. La nota local build/scr60/INTEGRATION_CHECKPOINT.txt es orientativa, no autoridad ni requisito si falta.
Pruebas focalizadas, sanitizadores pertinentes y CI del candidato integrado. Reutilizar PASS para su identidad/configuración/alcance; no repetir builds/H3 completos por documentación. No entregar ejecutable ni dar aceptación jugable por pruebas automáticas. Mantener presupuesto de recursos y medir costes/latencia/cadencia; un preflight CPU sintético no acredita 60 Hz reales.
Máximo un reintento idéntico con razón transitoria; ante dos hipótesis sin progreso en el mismo bloqueo, conservar evidencia/estado y detener esa investigación según AGENTS.md. No cambiar de modelo ni usar subagentes por tu cuenta.

CONTINUACIÓN AUTORIZADA
SCR60.3 debe cerrar identidad lógica OFF/ON 0/1/5/irregular, imágenes intermedias sin huecos/restos y eventos/órdenes/audio no duplicados. Después ejecutar SCR60.4: pausa/transiciones/fallos/ciclo de vida, coste/p95/p99/latencia/cadencia, H3/CI/sanitizadores pertinentes y copia independiente con recuperación. Detenerse entonces para revisión jugable de Miguel.
Al cerrar/relevar, informar de estado, commits, PASS/FAIL/PENDIENTE y limitaciones, trabajo no publicado y 3–5 pasos derivados del plan, con una única siguiente acción y su autorización. No pedir «continúa» por rutina. Empieza ahora por comprobar el estado y la CI, sin reabrir la autorización de SCR60.
```
