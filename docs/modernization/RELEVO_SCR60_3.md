# Relevo operativo — continuar SCR60.3

> **Revisión posterior de Miguel, 19-12:** se reabrieron las correcciones por tirones, autofire perdido y duda de mapa. El estado vigente está en PLAN_TRABAJO/CONTINUIDAD y [corrector/registros](SCR60_INPUT_HOLD_Y_LOGS.md): motor42b0f264/procedenciac618c3fd, Sourcedeaf07e3…95b0f1, CI pertinente PASS y v2 habilitada; única siguiente es la captura LOG de Miguel indicada en el plan. LinuxPR duplicada aún en curso, Windowspush cancelado cubierto por PR del mismoSHA; no afirmar5/5. No volver a5493 ni reiniciar este relevo histórico; seguir la única tarea vigente y conservar todas las garantías.

> **Actualización 19-12-2026:** este relevo de implementación es histórico. SCR60.3–4 están completados técnicamente en`5493f8f7`/Source`12b0f415…8f316`, con CI pertinente y controles PASS. **No reiniciar estas tareas ni otro hito:** la única siguiente tarea del plan es la valoración de Miguel. Copia independiente habilitada; [guía](REVISION_SCR60_CD32.md) e [informe](SCR60_4_CUALIFICACION.md). La consulta final confirmó CI5/5PASS también en el Linux push antes pendiente. Las instrucciones anteriores de este documento se conservan como historia.


SCR60.1–2 completados técnicamente. SCR60.3 **EN CURSO**, no cerrado; SCR60.4 autorizado tras su puerta. La autorización SCR60.1–4 del 16-12 sigue vigente. No pedirla de nuevo. Español de España, rama `modernization/windows-foundation`, PR1 abierta/borrador/sin fusionar, master intacta, sin subagentes ni cambio de modelo.

Usar HEAD actual del relevo, no retroceder a `01fd712f`: ese commit es la base previa al protocolo nativo. Leer primero AGENTS y las entradas superiores de PLAN_TRABAJO/CONTINUIDAD. [Avance](SCR60_3_PRESENTACION.md), [evidencia nativa](evidence/scr60-3-native-scope-20261217.json). Un ZIP previo sin seguimiento se conserva.

CI de `01d530d7` comprobada 18-12: **5/5 PASS**, [evidencia](evidence/scr60-3-ci-01d530d7-20261218.json). [Prompt completo para el nuevo hilo](PROMPT_SCR60_3_NUEVO_HILO.md). Confirmar estado/CI al reanudar; SCR60.3 sigue abierto.

## Comprobación vigente para el siguiente hilo

Desde `27670bf0` o documental posterior, aplicar [prompt actualizado](PROMPT_SCR60_3_NUEVO_HILO.md). CI de `f55c6b2f` reconsultada el18-12: Windows PR, Linux push/PR y H6 PASS; Windows push cancelada. [Evidencia](evidence/scr60-3-ci-f55c6b2f-rechecked-20261218.json). No afirmar5/5 ni sustituir cancelación por fallo; comprobar cobertura pertinente al arrancar, sin reejecuciones por rutina. Los estados «pendiente» que siguen son historia del relevo anterior. SCR60.3 continúa abierto; SCR60.4 ya autorizado tras su puerta; detener al final para Miguel.

## Avance vigente 18-12

Base publicada `f55c6b2f969f3b73fa580bbbc8f4ce0bc9765861`, Source `9faea6fd7fbc5130b62a6f7124a5180482ab4703`; conservar cualquier HEAD documental posterior. CI exacta: cinco controles en curso al relevar, [estado registrado](evidence/scr60-3-ci-f55c6b2f-20261218.json). Nuevo hilo recomendado por contexto acumulado; no es bloqueo técnico ni falta de autorización.

Estado: entrada física ligada a token/época/escena de imagen confirmada, sin consultas de geometría SDL desde el trabajador en opt-in. Inversa de cámara pura: 144 casos, todavía sin aplicar al mundo/selección. Consumidor SDL transaccional aislado con 1.152.000 píxeles/40 rechazos-recuperaciones y permisos de paleta; UI desprendida sin retener captura. PASS sanitizados y dos controles CD32 de 1.899 estados, sin nueva aceptación ni 60 Hz. Ver las tres evidencias `scr60-3-input-token-20261218.json`, `scr60-3-sdl-suffix-20261218.json` y `scr60-3-palette-permit-20261218.json`.

La primera CI de `60ebc03b` falló en el adaptador estático del ratón: corrección exacta y métodos reales OFF/ON + HUD/cursor PASS local en `bcb31e7d`; `bcb31e7d` superó HUD pero falló la guardia RGB por las cinco copias del token en Fodder. Se ha corregido su normalización exacta y probado eventProcess real/clásico (40 casos), RGB (27.648) y arnés192/384 con el digest original, sanitizados PASS locales. CI del candidato posterior pendiente. No cerrar SCR60.3. La única tarea continúa siendo integrar el consumidor SDL fuera del mutex y aplicar la inversa/selección; después traslaciones y matriz completa antes de SCR60.4. No repetir pruebas válidas por relevo documental.

Las copias diagnósticas WindowHD.cpp siguen idénticas a Source: ese fichero no ha cambiado. Tras cambiar layout de MissionVisualScope se han recompilado motores Windows/Linux. Logs de este avance en build/scr60/input-token-*, visual-sdl-*, screen-suffix-* y palette-*. Un log antiguo de compilación space-build.log se sobrescribió por error; sus evidencias de ejecución previas se conservan y los controles actuales llevan nombres separados.

## Hecho y límites

- Cronología: dos extremos lógicos, cuatro muestras pequeñas de cámara, tres capturas incluyendo consumo, plazos racionales 60 Hz sin extrapolación/ráfagas. Solo el destino principal determina continuidad; el auxiliar tiene dibujos tardíos del siguiente paso.
- Composición privada mundo/pantalla: conserva cero/OR/Save/Restore y recursos propios; 39 extremos y controles fraccionarios/raster sanitizados PASS. Vista nativa CD32 272×225, panel48/ventana320, superficie352×364. Región conservadora288 previa preservada; borde nativo X448 añadido. Cámara lógica y dibujada con desfase variable reinician la pareja.
- Permiso separado con escena/destino/época/caducidad y un IRQ en vuelo. Surface publica al acabar el productor e invalida al perder elegibilidad/destruirse; `MissionFrameCurrent` intacto. `OPENFODDER_SCR60_VISUAL=1` todavía es captura/protocolo, **no 60 Hz**.
- Control real M2P1: 119/158 scopes válidos, 157 extremos exactos, 140 capturas con pareja. Un Save inicial posterior a UI retorna al nativo. Windows/Linux compilados; dos controles M1P1 N1 con protocolo: 1.899 estados exactos. M1P1 es regresión, M2P1 el recorrido. Diagnósticos sin mixer, sin nueva aceptación visual/audio.
- WSL ampliado expresamente autorizado; usar Ubuntu/herramientas persistentes sin instalaciones ni políticas globales. Datos y configuración privados mediante OPENFODDER_DEV_ROOT; no publicarlos.

## Única tarea siguiente

Continuar **SCR60.3: publicación SDL e inversa de entrada de la cámara**, comprobando la CI pertinente del relevo. Después resolver traslaciones compatibles, controles 0/1/5/irregular y puerta técnica; solo entonces SCR60.4. No declarar listo un ejecutable ni aceptación jugable. La CI completa del Source previo no sustituye los controles de estas diferencias.

Puntos de implementación que deben conservarse:

1. Observar el frame y liberar la captura transitoria **antes de desbloquear al siguiente productor**: el handshake permite empezar inmediatamente. Conservar dos extremos; extraer solo UI/metadatos/imagen nativa propios para consumo posterior. Componer/subir fuera del mutex de simulación, SDL en el hilo principal, sin Cycle/eventos/órdenes/sonidos/ack extras.
2. Entrada ligada al token de la imagen confirmada y a su época. La ruta nueva debe consultar el transform capturado; el MapMissionMouse actual llama SDL desde el trabajador, que no debe coincidir con presentación extra. Mantener intacta la ruta OFF. Replay entrega intención lógica; no cambiar su formato.
3. Mantener GUI/cámara/cursor en espacio de pantalla; reproyectar temporalmente solo la ruta de mundo tras GUI. Selección aliada: orden de `mSoldiers_Allocated`, escena/slot/generación y reglas nativas; hotspot inclusivo X+4..+10, Y-altura-13..Y-altura. `Mouse_Button_Left_Toggled` consume la transición: no llamarlo dos veces. Rechazar ambigüedad a imagen nativa antes de admitir otra entrada, sin convertir el clic en suelo ni hacer autoaim con el botón derecho.
4. Cámara efectiva para esa inversa: entero lógico del extremo realmente dibujado + (mapa visual − origen dibujado de ese extremo). No suponer que cámara y mapDraw son intercambiables. Respetar dominio clásico y GUI, sin clamp.
5. Arte nuevo no autorizado. Resolver los actores revelados con recursos/contratos cualificados en preparación; consumir arte propio sin volver a registros/mundo vivo. El terreno HD M1 conserva hash/fase; M2 terreno clásico. Traslaciones por comando, con índices/oclusiones/Save/Restore y sombras independientes; no mover HD sobre el cuerpo clásico final.

Los builds auxiliares `build/h4-min/engine-{win,linux}` reutilizan proyectos existentes. Sus WindowHD.cpp son copias diagnósticas del Source anterior, actualmente igual porque ese fichero no ha cambiado: sincronizarlas con revisión al modificarlo. Recompilar dependencias tras cambios de layout; no mezclar objetos viejos con cabeceras nuevas. Evidencias/logs originales en `build/scr60/`, sin sobrescribir ejecuciones previas. Nota interna ampliada: `build/scr60/INTEGRATION_CHECKPOINT.txt` (no seguida, orientativa, no autoridad de planificación).
