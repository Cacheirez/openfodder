# OpenFodder · instrucciones permanentes v1.2

Español de España. Solo `modernization/windows-foundation`, PR #1 en borrador. No fusionar, tocar master, datos privados/comerciales, partidas ni referencias fijadas. Sin subagentes ni cambio de modelo sin permiso.

## Arranque
- Comprueba rama, HEAD/remoto, PR y, si hay checkout, `git status --short`. Conserva trabajo ajeno. Lee una vez este fichero y [PLAN](docs/modernization/PLAN_TRABAJO.md), única fuente de tarea y autorización. Si no hay tarea autorizada, para. Consulta solo símbolos, casos o fragmentos necesarios. No cargues históricos, censos ni el diff de la PR por rutina.
- Miguel decide producto, imagen, jugabilidad, alcance y presupuesto. Dirección técnica prioriza dentro de lo aprobado. Codex ejecuta una tarea hasta aceptación o bloqueo real, sin confirmaciones rutinarias. No ampliar alcance, publicar versiones, borrar recursos relevantes, alterar políticas ni realizar acciones destructivas sin autorización expresa.

## Ejecución y coste
- Primer resultado útil → comprobación → decisión. Preferir cambio mínimo y A/B real. Reutiliza entorno, build y cachés. Sin reinstalar SDK, LLVM o WSL sin permiso. Filtra registros al resumen o primer error (1–2 KiB, máximo habitual 8 KiB). Evita volcados, capas y validadores redundantes.
- Presupuesto acumulado entre hilos, incluida investigación. Repetir idéntico solo ante fallo transitorio demostrado. Tras dos hipótesis sin avance o al agotar presupuesto, detener esa vía, resumir evidencia y escalar. No investigar por especulación.
- Build incremental + prueba focal. Candidato temprano → A/B y una integración relacionada. Estable → CI pertinente una vez, sanitizadores por riesgo y H3/0/1/N si se cruza la frontera lógica. Mantener controles finales y aserciones. Reutilizar PASS compatibles indicando SHA. Repetir solo lo invalidado. Sin CI por documentación ni duplicar matrices. Esperar al proceso sin sondeo continuo. Omitido o cancelado no acredita PASS.

## Garantías al modificar el juego
- [Manual CD32](docs/modernization/ACEPTACION_MANUAL_ORIGINAL.md) prioritario. Verificar ID afectados y cobertura real. Elevar discrepancias a Miguel. Preservar reglas, RNG, reloj, colisiones, selección, visibilidad, mWasDrawn, audio, dirección y ciclo de marcha 8×3. Separar cámara y presentación de simulación. H3 fijo `5e6a4f3834a0a491468ea659f45f8e5f4fb785a8`.
- Clásico independiente y recuperación íntegra ante fallo. Sustituir en orden, conservando identidad, paleta, cero/OR, transparencia, oclusión, Save/Restore y recorte. Clásico válido sin HD permitido. Evitar alternancia del mismo actor y superposición sobre imagen final.
- [Arte vigente](assets/modernization/README.md) C01, una familia autorizada cada vez. Nunca recuperar descartes. Antes de entregar soldados HD comprobar `require_cd32_ground_shadows` en manifiesto efectivo, marcha de ambos bandos, ancla, contacto, orden, vuelo y explosión por estado. Preservar maestros y recuperación. Sin subir material privado ni binarios comerciales. Si falla push PNG, conservar commit local y parar. Nunca Base64 al conector.
- GPU persistente, carga por escena, evitar copias por fotograma. Objetivo 8 GB RAM/2 GB VRAM. Medir pico y latencia. 64 MiB históricos de preflight. [Presupuestos y detalle previo](https://github.com/Cacheirez/openfodder/blob/2ef69d20543ac6ce23e75222a79dd2ddd39f5334/AGENTS.md) solo si afecta al cambio.

## Cierre
Un commit por candidato verificable con PLAN actualizado cuando proceda. Sustituye estado, sin diarios, duplicados ni commits por prueba. Conservar inputs, manifiestos y referencias. Responder en 5–10 líneas con SHA, entorno, PASS/FAIL/PENDIENTE, límites y siguiente paso. No declarar pruebas no ejecutadas ni aceptación humana sin Miguel.
