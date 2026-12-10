# Impactos de bala — revisión jugable

E3.IMPACT autorizado06-12 y F0 aprobada por Miguel («sí, me encaja»). Cuatro maestros de una sola secuencia nativa: F0contacto, F1expansión, F2fragmentos y F3gotas finales. Recorte compartido(481,111,1424,717), sin normalizar cada frame por separado; maestroF0 intacto.

**PASS técnico y CI5/5. Valoración jugable de Miguel pendiente.** Solo se moderniza el comando tipo6/hoja0x96 F0..3. El propio sprite de bala entra en esa animación; se mantienen su posición, altura, OnTop y reloj de un frame por actualización lógica. No se crea un efecto nuevo, no se reancla al objetivo y no se cambia física, colisiones, RNG ni comportamiento de disparos. Otras hojas del tipo6 permanecen clásicas; sangre23 conserva ambos sentidos.

Ejecutar desde PowerShell:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\PROBAR_IMPACTOS_P1.cmd'
```

Comprobar sin abrir el juego:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\Probar-P1-Impactos.ps1' -Comprobar
```

Comparación clásica: mismo script con `-Modo clasico`. El piloto anterior `PROBAR_SANGRE_DIRECCIONES_P1.cmd` conserva impactos clásicos y sangrado moderno. Ninguno se sobrescribe. Registros nuevos: `%TEMP%\OpenFodder-P1-Impactos-*.log`; exportaciones nativas privadas: `impactos-snapshots-*` junto al lanzador.

Revisar el golpe breve al alcanzar al enemigo, tamaño/intensidad cómica, posición y desaparición; comprobar también varios disparos, bordes y oclusión. La variante izquierda/derecha del sangrado prolongado no se aplica al impacto: se conserva su secuencia nativa única. No existe una sombra propia de este efecto en la ruta auditada y no se inventa una nueva.

## Evidencia y recuperación

CI completa0488194d: dos Windows, dos Linux y H6, todos finalizados en verde. Source/CMake del motor no cambian en este relevo; no se repite CI del mismo código. [Ejecuciones y correspondencia de fuentes](evidence/bullet-impact-ci-v1.json).

- 485activos,26.948.096bytes a8× y60.633.216a12×, dentro de64MiB;8slots nuevos PC/Amiga. Los481activos previos y sus catálogos permanecen idénticos.
- WindowsASan/UBSan y LinuxASan/UBSan/LSan:218casos del catálogo y56composiciones de activos reales por densidad/sistema, con altura6/11, recortes y dos efectos. Regresión de sangre210/1240casos, enemigos18284/679 y compositor156 PASS.104testsPython e inventario protagonista PASS.
- Replay M1P2 en ambos sistemas:1546estados lógicos,4635publicaciones completas y300presentaciones de impactosHD sin impacto clásico/missing/fallback. Opción apagada:300impactos clásicos; sangre1791presentaciones en ambos casos y85nacimientos47derecha/38izquierda idénticos.
- H3 completo del nuevo motor:11fases/11.361estados contra referencia clásica, dos pasadas por campaña/sistema y detección de mutaciones. Source0488194d solo añade catálogo y dispatch de presentación; handlers nativos intactos. [Integración](evidence/bullet-impact-integration-v1.json), [contrato](evidence/bullet-impact-contract-v1.json).

Candidato privado: `bullet-impact-review-v1/candidate`. EjecutableSHA256 `96c73cea00fe2d425bb4898278e077aa27b15027d9af1b72f76a62f173cbfe55`; manifiesto12× `cff5e1e16cd416bbc502cbe500e5ae7836ba10ef3eeccd7283e62f9d6ffd6bed`. Recuperación: abrir el piloto anterior de sangre. Los datos comerciales y los recursos nativos permanecen fuera de GitHub.

Persisten los límites de continuidad HD de campaña completa y el CD32 comercial no ejercitado: la cualificación gráfica real es M1P2. CI verde no acredita aceptación jugable ni autoriza nuevas familias/B/scroll/16:9.

Reproducción: `export_blood_v2_animation.py --effect-kind impact`, `prepare_impact_candidate.py`, `validate_impact_candidate.cpp`, `check_blood_replay.py --directions --impacts --first-phase` y `prepare_impact_review.py`. La opción de producción es `OPENFODDER_IMPACT_CATALOG=1`, junto al catálogo de protagonistas y compositor híbrido; apagada conserva la clasificación nativa.
