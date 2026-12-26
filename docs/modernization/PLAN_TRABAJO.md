# Plan operativo — OpenFodder 3.1
**24-12-2026 · Dirección técnica delegada por Miguel · Estándar v1.2.** Rama `modernization/windows-foundation` · PR #1 en borrador, sin fusionar. Única autoridad operativa. [Reglas](../../AGENTS.md) · [Alcance](ALCANCE_H0_H10.md).

## Tarea única autorizada para Codex · SESION.CD32.1
**Pendiente de implementación y de aceptación.** Conservar el piloto M2P1 como referencia recuperable. Conseguir que una partida real pase de una fase a la siguiente y permita reintentar tras una derrota sin relanzar el juego ni perder la presentación moderna.

1. Elegir dos fases consecutivas de una misma misión CD32 con datos locales autorizados y geometría compatible. Preferir M2P1 como inicio si procede. Confirmar la pareja con los datos existentes. Mantener el arranque habitual y usar un candidato separado.
2. **Primera demostración:** completar la primera fase por el flujo normal, atravesar las pantallas intermedias y recuperar control efectivo en la siguiente con el mismo visor. Dos arranques independientes o un salto artificial no lo acreditan.
3. Revisar primero la salida por cambio de escena en `tools/modernization/scroll_new/main.cpp` y la gestión de procesos de `tools/modernization/windows/Probar-Camara-Original.ps1`. Al cambiar de escena, descartar muestras y entradas obsoletas, renovar recursos dependientes del mapa y reanudar con cámara, mundo e interfaz coherentes. Evitar mezclar escenas o quitar controles de cobertura.
4. **Cierre jugable:** verificar derrota y reintento por el flujo original, scroll, 16:9, selección, órdenes, disparo, HUD, pausa, mapa, foco y audio tras la transición. Mantener laterales de observación. Comprobar salida normal, recuperación clásica si falla el visor y salida controlada si desaparece el motor. Evitar procesos huérfanos y cierres forzados como vía normal.
5. Conservar métricas estables y contar en la sesión los intervalos largos entre presentaciones, incluidos los que reinician el muestreo. Distinguir pausa, transición y juego activo. Reutilizar contadores y registros existentes, sin crear otra herramienta.

**Presupuesto hasta la primera demostración:** dos iteraciones de cambio y comprobación como referencia para el bloque completo, incluidos desvíos. Si no se alcanza, revisar el obstáculo y la alternativa mínima antes de ampliar esfuerzo. Si falta intervención humana, entregar candidato e instrucciones breves y marcar el recorrido PENDIENTE. No fabricar victorias ni alterar simulación, partidas, referencias o datos privados.

**Validación:** compilación incremental y prueba focal del cambio, después recorrido real. Para el candidato estable aplicar AGENTS según riesgo, incluida equivalencia al tocar la frontera lógica. Registrar versión, pareja de fases, resultado y límites. Miguel acepta jugando. Una recuperación clásica protege la sesión, pero no acredita continuidad moderna.

**Fuera del bloque:** nuevos recursos, interacción lateral, campaña completa, fusión de procesos, sustitución de SDL3, reapertura de SCR60, cambios generales de CI y cierre global H4/H5.10. Después, valorar escenarios representativos y una muestra mínima de terreno y soldado autorizados en este visor antes de producir más arte. Sin autorización automática.

## Incidencia de sombras comunicada el 26-12-2026
Pendiente de reproducir en el ejecutable de Miguel. Identificar lanzador, binario y manifiesto efectivo antes de atribuirla al arte. El lanzador panorámico limpia el entorno HD. Comprobar ambos bandos en movimiento y distinguir la ruta clásica de la HD. [Material vigente y retirado](../../assets/modernization/README.md). No dar por resuelta la imagen por validar un paquete.

## Referencia aceptada · VIEWPORT.16_9.3
Miguel aceptó M2P1 y SCROLL.NUEVO. [Cierre anterior, candidatos y evidencias completas](https://github.com/Cacheirez/openfodder/blob/4e2cd99fa2416a171aefe3698241a1f604b1dfcc/docs/modernization/PLAN_TRABAJO.md). Las pruebas siguientes corresponden al piloto, no a SESION.CD32.1.
- Composición: 400×225 = HUD 48 + escenario 352, sin reserva ni deformación. Cámara visual limitada al mapa, UI nativa sobre el mundo; HUD y área clásica marcada interactivos, laterales solo observación. Cámaras/selección lógicas independientes.
- Captura opcional 576×492, margen vertical adicional 64. Salto de cámara adelantado a escena: usar la cámara de la escena retenida también para la entrada; cobertura íntegra, sin extrapolar. Mapas insuficientes mantienen el canal clásico, no se inventa terreno.
- `PROBAR_JUEGO_16_9_COMPLETO_CD32.cmd` usa motor/visor consolidados, verificada identidad con los binarios locales probados. Original .3 recuperable en `build/viewport-fit/accepted-76315c87`; candidatos A/B/.2 y Source .3 conservados, además de SCR60 congelado y ZIP ajeno intacto.
- Autorización de procedencia aplicada SOLO a dos huellas Sprite_Core.cpp (vehículos y catálogo) y dos líneas del catálogo 2405→2409/944→948. Verificado: ninguna otra diferencia de contenido, H3, censos o aserciones.

## Arquitectura y garantías
- Un bucle SDL por visor, renderer en su hilo principal, VSync confirmado sin segundo limitador; alternativa de pacing único. GPU persistente y cámara visual interpolada sin extrapolación; cortar saltos, pausas y falta de muestras. Las mediciones SDL no son scanout.
- Terreno GPU mutable y operaciones indexadas en orden; paleta/cero/OR/Save/Restore, sombras/anclas/recortes conservados. HUD y cursor nativos. Sin compositor SCR60 ni captura clásica final con HD superpuesto.
- Modo clásico independiente y fallback íntegro. H3 `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`, referencias/censos/aserciones intocables. Marcha nativa 8 direcciones × 3 claves; sprites actuales.
- Objetivo 8 GB RAM/2 GB VRAM; medir, limitar y recuperar ante fallo. Prototipo temprano: build focal, comparación real y prueba de integración; CI/equivalencia adicionales solo al estabilizar cambios que lo requieran. No repetir matrices por documentación o lanzador.

## Evidencia del piloto M2P1
- Candidato Source `5d839a4d0952c7c959bc2dda6488fe98541e87d2`; Windows/VS2022 Release x64, SDL 3.4.0/Direct3D11/60 Hz local. Motor publicado `f2e8d41f…f995`, visor `2b87a542…cf4d`. PASS disponibilidad del lanzador, hashes y controles finales; no se repiten matrices por este cierre documental.
- PASS [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51409022255) en `1dfd1a72`: 64/64 CTest, 29 demos, H3 11 fases/11.361 estados idénticos a referencia `5e6a4f38`; publicación/pausa, C01, HD 8×/12×, seis claves y paquete completo. Primer [Windows](https://github.com/Cacheirez/openfodder/actions/runs/51375016876) CANCELLED al agotar 60 min durante seis claves, NO PASS; presupuesto 90 sin quitar puertas, único nuevo intento Windows.
- PASS [Linux](https://github.com/Cacheirez/openfodder/actions/runs/51375016938) en `5d839a4d`: 63/63 CTest Release y 63/63 ASan, 29 demos, H3 11 fases/11.361 estados idénticos. ASan/UBSan, LSan, TSan y publicación/pausa instrumentadas completados con gates estrictos/sin hallazgos. No se repitió al cambiar solo presupuesto Windows/PLAN.
- Cubiertos desplazamiento rápido y desfase cámara/escena. Se sigue rechazando la captura corrupta.
- Último recorrido M2P1: 1.013 presentaciones cubiertas/0 fallos, 1 resincronización, 5.248.800 píxeles GPU y 845 verificaciones del motor/0 fallos. Ventana/maximizada, p50 ~16,67 ms/p95 hasta 16,88 ms, trabajo p95 hasta 2,17 ms, pico 67,40 MiB; no acredita scanout. Aceptación humana .3 incluida pausa/mapa recibida.
- M1P1 CD32, 1.899 estados idénticos off/0/1/N. Entrada agotada, sin victoria. Linux no cubre íntegramente IPC Win32/GPU.

## Recuperación
- Referencias de recuperación de SCROLL.NUEVO y VIEWPORT en el cierre anterior.
- Source/motor del juego aceptado `09d83368`, motor `c6bbbcda…70b2`, visor A `98e65dd2…57cf`. H4 mínimo aceptado `b072bab1`, exe `d3947663…e033`, conservar. Ejecutables/lanzadores anteriores retenidos para A/B.
- **SCR60 congelado, NO aceptado**: shader `ab8a7875`, CPU `161ccc0e`; rutas, referencias, datos y lanzadores preservados. [Evidencia histórica](https://github.com/Cacheirez/openfodder/blob/ab8a7875e73531ea60946e23ab587007e2dc2058/docs/modernization/PLAN_TRABAJO.md). No retirar ni reutilizar su arquitectura. Fuera del alcance actual: arte/campaña nuevos, producción HD, H4 global y interacción panorámica ampliada sin revisión.
