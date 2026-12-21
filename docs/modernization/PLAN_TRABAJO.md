# Plan operativo — OpenFodder 3.1
**21-12-2026 · Miguel acepta visualmente SCROLL.NUEVO.1 y autoriza SCROLL.NUEVO.2: conectar la cámara original sin modificar la simulación.** Rama `modernization/windows-foundation` · PR #1 borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance H0–H10](ALCANCE_H0_H10.md).

## Control operativo — siguiente paso
**Hito activo: SCROLL.NUEVO. Única tarea: SCROLL.NUEVO.2, candidato entregado; PENDIENTE de valoración visual de Miguel.**
- Fase 1 aceptada: `023d2c93`, fluida en H/V/D según Miguel. Exe original `1340ceb3…4565` y `PROBAR_SCROLL_NUEVO.cmd` preservados.
- Fase 2: observador opt-in de cámara 16.16 en el punto de interrupción existente; visor SDL en otro proceso, terreno sintético residente y presentación independiente. No cambia hilos, reglas, reloj, entrada ni render clásico del motor. No conecta terreno/actores/HUD del juego al visor.
- H4 mínimo aceptado: `b072bab1`, exe `d3947663…e033`, conservar. **SCR60 anterior congelado, NO aceptado**; shader `ab8a7875`, CPU `161ccc0e`, referencias, lanzadores y datos intactos. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No optimizar ni reutilizar esa arquitectura.
- Siguiente acción: probar `PROBAR_CAMARA_ORIGINAL.cmd`, mover la cámara desde la ventana clásica de M2P1 y valorar el visor. No declarar fase 2 aceptada ni comenzar SCROLL.NUEVO.3 por aceptación técnica.

## Arquitectura objetivo y garantías
- **Presentación:** un bucle SDL por visor, renderer en su hilo principal, reloj monótono y un present por frame. A 60 Hz comprobar VSync; sin doble regulador, espera de IRQ clásica ni presents dentro de `Video_Sleep_Visual`. Sin VSync, un único pacing independiente. Retornos SDL no son scanout.
- **Cámara:** conservar coordenadas 16.16 y timestamps de muestras (~50 Hz), separadas de lógica (~16,7 Hz). Interpolar sin redondeo prematuro, extrapolación ni retraso de un paso lógico entero; cortar en saltos, reinicios, pausas, límites/cambios de escena y muestras ausentes. Evitar congelaciones y retornos entre pares. El candidato usa un buffer de cámara de 25 ms y cuatro muestras, no un paso lógico.
- **Terreno/composición:** texturas/atlas/bloques residentes, región visible con destino fraccionario y actualizaciones localizadas. Sin rasterizar ni transferir toda la salida por frame ni ocultar tirones con desenfoque. Conservar orden de actores/sombras, HUD/cursor en pantalla, paleta/cero/OR/Save/Restore y oclusión mediante equivalencia mínima. Comprobar contratos/extremos nativos, no imponer igualdad de píxeles interpolados contraria a la suavidad.
- **Simulación:** ticks, reglas, RNG, visibilidad clásica, `mWasDrawn`, colisiones, audio y selección intactos. Intercambio visual coherente, breve y acotado; ningún bloqueo del productor durante dibujado/VSync ni copias ilimitadas. No cambiar arbitrariamente threading lógico; demostrar equivalencia. Entrada futura ligada a la imagen/cámara efectivamente presentada y a contratos nativos, reutilizando INPUT.HOLD `edf40376` donde proceda. Sin SDK/motores nuevos; clásico independiente y fallback íntegro.

## Secuencia y puertas
| Paso | Estado y salida |
|---|---|
| SCROLL.NUEVO.1 | ACEPTADO visualmente por Miguel: GPU persistente, cámara autónoma, H/V/D en 1080p/4K. |
| SCROLL.NUEVO.2 | ACTIVO: cámara original, pacing independiente y estado visual mínimo. Movimiento/velocidad correctos, equivalencia lógica y valoración visual. |
| SCROLL.NUEVO.3 | CONDICIONADO: terreno mutable, actores/objetos/sombras, orden/oclusiones; límites/transiciones/cambios representativos, sin arte nuevo. |
| SCROLL.NUEVO.4 | CONDICIONADO: HUD/cursor, selección, autofire, pausa, F11, audio y recuperación. A/B clásico/nuevo y prueba de Miguel. |
| SCROLL.NUEVO.5 | CONDICIONADO a beneficio jugable: CI Windows/Linux pertinente, H3/0/1/N y sanitizadores aplicables; aceptación humana. Decidir retirada SCR60 tras comprobar dependencias, conservando recuperación/historia. |

## Criterios y presupuesto
Regularidad perceptible a 60 Hz, sin tirones sostenidos, pasos visibles ni artefactos/bordes. Medir p50/p95/p99, huecos >33/50 ms, desplazamiento, CPU/GPU/memoria y edad visual; separar arranque/resize/pausa. Objetivo 16,67 ms; un promedio o PASS técnico no acredita aceptación. Equipo de Miguel Ryzen 9800X3D/RTX 5070 Ti; objetivo 8 GB RAM/2 GB VRAM, sin exigir hardware no disponible.
Método eficiente de AGENTS: SDK existentes, build focal, evidencias mínimas y pruebas por riesgo. Prototipo aislado sin matrices exhaustivas repetidas; integración con controles de identidad/equivalencia y cualificación estable posterior. Sin dependencias nuevas, subagentes ni validadores duplicados. **Fuera de alcance activo:** 16:9 nativo, B, arte/campaña nuevos y H4 global.

## Evidencia y recuperación (único registro del candidato)
- Candidato: commit que contiene esta entrada. Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11. Motor local `build/scroll-camera/engine/native_probe.exe` SHA-256 `86a0cb91d045c2e9f750215e02b606d8d6b5adaccfdf3330c92c05e2b7e626b9`; visor `build/scroll-nuevo/Release/scroll_camera.exe` `80910250…5cad`.
- Canal Windows de 240 bytes/cuatro muestras, mutex con espera cero; consumo fuera de draw/VSync, productor continúa si ocupado. Sin lectores/flags conserva camino clásico. Terreno sintético 16 MiB/una transferencia; viewport toma dimensiones originales, sin 16:9 ni clamp de cámara al recurso sintético.
- PASS focal: 159 controles Windows (precisión, extremos, cortes sin regreso a pares viejos, pausa, límites, estancamiento, contención/abandono); ASan/UBSan GCC en Ubuntu existente, 140 controles aritméticos. Registro WSL OpenFodderD3 apunta a VHD ausente: no reparado ni reinstalado; no atribuirle el PASS de Ubuntu.
- PASS equivalencia CD32 M1P1: 1.899 estados idénticos al motor de control, observador off y 0/1/N lecturas (0/1/261), con comparador existente. Replay acotado termina con Phase Failed/input agotado, NO victoria. Logs/trazas en `build/scroll-camera/equivalence-video`; la cámara de ese replay es fija y no acredita desplazamiento.
- M2P1 final/30 s, salida 1920×1080 en pantalla 4K/60 Hz: visor recibe 1.420 publicaciones y 472 pasos lógicos. Periodo cámara p50/p95 20,191/21,182 ms; edad de última muestra p95 19,267 ms más buffer visual 25 ms. Ambos ejes se desplazan; 1.712 evaluaciones interpoladas de 1.722 activas.
- Intervalos SDL móviles H/V/D p50 ≈16,667 ms, p99 17,378/17,438/23,640; un hueco >33,33 ms, ninguno >50. Muestras H/V/D 133/529/486: prueba corta, no cualificación estable. CPU previa a present p95 ≤0,024 ms; pico working set visor 78,18 MiB, sin medir GPU/scanout. Logs `build/scroll-camera/sesion-*/visor.log`, `motor-error.log`; ensayo previo de 60 s detectó un hueco >50 ms, no ocultado ni atribuido sin causalidad.
- Probar: `PROBAR_CAMARA_ORIGINAL.cmd` abre clásico M2P1 y visor en ventana. Jugar/mover cámara en clásico; observar terreno sintético en visor. Espacio pausa SOLO visor, F11 su pantalla completa, Esc cierra ambos. Audio, entrada/HUD/actores/terreno originales en el visor quedan para fases posteriores; cierre aislado del candidato, pilotos/datos/ZIP intactos.
- PENDIENTE: aceptación visual fase 2, transitorios/pausa/reinicio en juego y cualificación global H3/CI de fase 5. No iniciar fase 3 automáticamente; siguiente acción única: valoración de Miguel.
