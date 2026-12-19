# Relevo — SCR60 autorizado, arranque por SCR60.1

16-12-2026. H4 mínimo cerrado y aprobado; SCR60.1–4 autorizados. Este prompt no sustituye al control operativo del plan. La implementación todavía no ha empezado. [Autorización](evidence/scr60-authorization-20261216.json), [alcance aprobado](PROPUESTA_SCROLL_VISUAL_60HZ.md).

## Copiar al nuevo hilo

```text
Continúa OpenFodder en C:\Users\migue\Projects\openfodder.
Repositorio: Cacheirez/openfodder. Rama: modernization/windows-foundation.
Trabaja en español de España. PR #1 abierta, en borrador y SIN fusionar; nunca modificar master. Sin subagentes ni cambio de modelo sin permiso.

AUTORIZACIÓN VIGENTE
Miguel cerró y aprobó H4 mínimo el 16-12-2026 y después autorizó expresamente SCR60.1–4: «autorizo SCR60.1–4, prepara el prompt para continuarlo en un nuevo hilo».
La autorización ya está registrada: no vuelvas a solicitarla para empezar o para pasar rutinariamente de bloque. Ejecuta una sola tarea activa cada vez. Tras cada microbloque válido, publica commit/evidencia y actualiza plan/continuidad; continúa con el siguiente del mismo hito si cumple sus dependencias. Detente para la valoración jugable de Miguel tras SCR60.4, o antes ante los límites/bloqueos reales de AGENTS.md.

ARRANQUE LIGERO
1. Lee AGENTS.md. Comprueba git status --short, HEAD/ramas y PR; conserva cambios locales. Solo consulta CI reciente si afecta a la tarea.
2. Lee primero la entrada vigente de «Control operativo — siguiente paso» en docs/modernization/PLAN_TRABAJO.md y «Arranque rápido» en docs/modernization/CONTINUIDAD.md. El plan es la única autoridad sobre la siguiente tarea; la continuidad documenta lo comprobado.
3. Lee docs/modernization/PROPUESTA_SCROLL_VISUAL_60HZ.md, ahora AUTORIZADA. Amplía por fichero y fragmento técnico; no recargues informes históricos ni imágenes completos.

PRIMERA TAREA ÚNICA: SCR60.1 — CONTRATO Y FIXTURE
Audita relojes/hilos y propiedad SDL; distingue tick lógico, interrupción, intervalo y presentación. Fija identidad temporal/escena/slot/generación y linaje; documenta coordenadas/fracciones, espacios mundo/HUD, entrada y correspondencia del actor mostrado con la selección lógica.
Identifica los datos/operaciones y la banda de borde necesarios antes del recorte, incluidas sombras independientes y Save/Restore. Selecciona y documenta una única fase o fixture CD32 con recorrido horizontal y vertical suficiente, recursos verificados, identidad/hashes y control reproducible. No fuerces la pequeña M1P1 como prueba de cámara. La casilla HD actual tiene contrato de mapm1: no la traslades a otro mapa quitando su hash; el recorrido puede usar terreno clásico válido.
Salida de SCR60.1: contrato temporal/entrada/cobertura, inventario de operaciones y recursos, fase/fixture y control nativo fijados, evidencia y relevo publicados. No saltes a 60 Hz antes de cerrar esa puerta. Si requiere recursos/familias no cubiertos, cambio de reglas/garantías o una decisión nueva, detén esa ampliación y consulta.

SECUENCIA AUTORIZADA DESPUÉS
SCR60.2: datos y bordes retenidos, composición pura y extremos exactos, sin activar aún 60 Hz en juego.
SCR60.3: presentación reversible hasta 60 Hz, cámara y traslaciones compatibles, entrada coherente; OFF retorna al piloto nativo y se conserva el clásico independiente.
SCR60.4: pausa/transiciones/fallos, coste/latencia/cadencia, controles pertinentes y copia independiente; revisión de Miguel después del PASS técnico.
Usa los criterios y puertas detallados de la propuesta; esta lista no los rebaja.

GARANTÍAS
No alterar reglas, RNG, colisiones, reloj lógico, mWasDrawn, visibilidad lógica clásica ni dirección/frame elegidos por el motor. No cambiar mSleepDelta ni el scheduler lógico para conseguir 60 FPS. Las presentaciones extra no repiten eventos, órdenes o sonidos. No extrapolar ni mezclar poses para ocultar latencia.
Mantén captura nativa de actores/propietarios en su punto correcto, orden de operaciones, paletas, ceros, oclusiones, recortes y Save/Restore. No superpongas HD sobre una captura clásica final. No desactives MissionFrameCurrent ni reetiquetes entradas antiguas como actuales; define el contrato temporal seguro. Ausencia de pareja temporal no equivale a recurso corrupto; los fallos reales conservan rechazo y recuperación clásica completa.
No ampliar a 16:9, H4 global, B, arte nuevo o nuevas familias. El cambio de modelo y los subagentes no están autorizados. No instalar/reconstruir herramientas ni cambiar configuración global sin consultar. Máximo un reintento idéntico con razón transitoria; ante dos hipótesis sin progreso en el mismo bloqueo, relevo y decisión humana, según AGENTS.md.

ESTADO RECUPERABLE
H4 mínimo: COMPLETADO, aceptados ventana/ratón/continuidad/pausa, música/FX y celebración sin retorno al clásico. Source cualificado b072bab14318f46ccb286ad5f443a2bb64de6e10; árbol Source a212c48a00dc08b989a2079b423d6c74c7121d91; ejecutable d3947663a0e9b0a0e493dc509dfc3031e4a3037ed18202d8ffcb4d733e45e033. Propuesta preparada en81410dea; usa el HEAD posterior con la autorización registrada, no retrocedas al commit de propuesta para empezar.
Evidencias breves: evidence/h4-min-acceptance-20261216.json y evidence/scr60-authorization-20261216.json, bajo docs/modernization. H3 Windows/Linux 11 fases/11.361 estados, sanitizadores pertinentes y CI5/5 del candidato están válidos para su identidad/alcance; no repetirlos por este relevo documental. Cualquier implementación/configuración nueva necesita las pruebas de sus diferencias, incluyendo 0/1/N presentaciones y entradas/transiciones.
Reutiliza el entorno persistente: OPENFODDER_DEV_ROOT y su environment/local-config.json; receta en DESARROLLO.md, «Entorno local persistente y recuperación». Compiladores/SDK/datos privados ya disponibles; no recuperar versiones históricas exactas sin motivo técnico. Conserva el piloto y las copias de recuperación; datos comerciales/configuraciones personales fuera de GitHub. No reintentes desde herramientas el lanzador Windows PowerShell cuyo contexto fue rechazado por AuthorizationManager ni cambies políticas para sortearlo. La ejecución normal de escritorio ya fue autorizada y funciona.
Hay un ZIP previo no seguido, OpenFodder_recuperacion_10a2d6c_20261106.zip: no añadirlo ni borrarlo. No publiques binarios, Base64, manifiestos o logs completos en el chat. Usa archivos y resúmenes pequeños, hashes/contadores y fragmentos.

Empieza por las lecturas ligeras y SCR60.1. No pidas «continúa» al cerrar cada microbloque autorizado. Al detenerte, informa de hito/estado, resultado y SHA, pruebas/limitaciones, trabajo pendiente, siguiente tarea única y 3–5 pasos con autorización; no declares aceptación jugable por pruebas automáticas.
```
