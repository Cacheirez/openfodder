# Impactos con dos ciclos — revisión jugable

Miguel autoriza el prototipo A/B y aprueba B.F0 («sí, está bien»). A conserva sus cuatro recursos; B añade una salpicadura más abierta, seguida de fragmentos y gotas distintos. No se reflejan dibujos ni se crea otra dirección.

**PASS técnico y CI5/5; valoración favorable de Miguel del efecto A/B («está bien»).** La sesión interactiva contiene148composiciones interrumpidas tras otro banco/escena:es un límite heredado de continuidadM1P3, reproducido con el piloto previo. Esta valoración no acredita sesión/campaña completa sin recuperaciones. [Revisión real](evidence/impact-variants-review-20261206-v1.json), [diagnóstico separado](DIAGNOSTICO_CONTINUIDAD_M1P3.md). Cada impacto lógico elige un ciclo completo y lo mantiene F0–F3. La elección usa sus datos lógicos de nacimiento, sin consumir RNG del juego ni depender de frame actual, cámara, densidad, FPS o serial global de presentación. Es variedad A/B; puede repetirse una variante y no se garantiza alternancia visible estricta A-B-A-B.

Ejecutar desde PowerShell:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\PROBAR_IMPACTOS_VARIANTES_P1.cmd'
```

Comprobar sin abrir el juego:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\Probar-P1-ImpactosVariantes.ps1' -Comprobar
```

Comparación clásica: mismo script con `-Modo clasico`. El piloto anterior `PROBAR_IMPACTOS_P1.cmd` conserva solo A; sangre y demás lanzadores permanecen intactos. Registros: `%TEMP%\OpenFodder-P1-ImpactosVariantes-*.log`. Exportaciones nativas privadas: `impactos-variantes-snapshots-*` junto al lanzador.

Revisar variedad entre impactos, continuidad dentro de cada salpicadura, origen, tamaño, intensidad cómica y oclusiones. Se conservan el comando16×6, pinturaHD(3,0,12,6), altura, OnTop y cuatro frames lógicos originales. El efecto sigue siendo pequeño/breve a la escala del juego. No se amplían campo visible, resolución lógica ni viewport y no se inventa una sombra.

## Evidencia y recuperación

CI completa7c492c98: dos Windows, dos Linux y H6, todos finalizados en verde. Source/CMake del motor no cambian en este relevo; no se repite CI del mismo código. [Ejecuciones y correspondencia de fuentes](evidence/impact-variants-ci-v1.json).

- 489activos/16slots de impacto,27.046.400bytes a8× y60.854.400a12× dentro de64MiB. Los485activos previos se conservan; B.F0 mantiene fuente y derivados aprobados.
- WindowsASan/UBSan y LinuxASan/UBSan/LSan:826casos de catálogo,9235del contrato y112composiciones de activos reales por densidad/sistema, con ambos ciclos/formatos/frames, altura, recortes y dos efectos. Regresión de sangre, enemigos y compositor PASS;104testsPython e inventario estático PASS.
- Replay M1P2 en ambos sistemas:1546estados lógicos,4635publicaciones completas y300presentaciones de impactosHD sin clásico/missing/fallback.25nacimientos14A/11B,25efectos dibujados estables, ambos ciclos completos observados. Windows y Linux con0/5presentaciones: mismos25nacimientos14A/11B;0no dibuja,5produce1500presentaciones de impactos/23175publicaciones sin fallback. Opción apagada conserva A y el informe de cobertura entero es idénticoon/off. Sangre1791presentaciones y85nacimientos47derecha/38izquierda intactos.
- H3 completo:11fases/11.361estados contra referencia clásica, dos pasadas por campaña/sistema y detección de mutaciones. Los metadatos de presentación se registran también con cero presentaciones; no alteran campos nativos. [Integración](evidence/impact-variants-integration-v1.json), [contrato](CONTRATO_VARIANTES_IMPACTO.md), [revisión estática explícita](evidence/impact-variant-source-review-v1.json).

Los cuatro recortes de B tienen el mismo tamaño943×606; se registra F1 con una traslación de autoría(-15,+8), compensando la colocación del generador sin normalizar su escala ni mover el origen HD/nativo. Alfa de maestros intacto. A y el sangrado no se reexportan ni sustituyen en el candidato.

Candidato privado: `impact-variants-review-v1/candidate`. EjecutableSHA256 `181614177ad717f463d443d68a8272ec0effd1acfd5de9b993a5f8d3869f9f62`; manifiesto12× `b24034624ae0482286fb31cd60d1f83410c8366ccc7118017760cb6f98490ad1`. Recuperación: abrir el piloto anterior de impactos A. Recursos comerciales/exportaciones nativas permanecen fuera de GitHub.

Persisten los límites de continuidad HD de campaña completa y el CD32 comercial no ejercitado: la cualificación gráfica real es M1P2. CI verde no acredita aceptación jugable ni autoriza nuevas familias/B/scroll/16:9.

Reproducción: `export_impact_b_animation.py`, `prepare_impact_variants_candidate.py`, `validate_impact_candidate.cpp`, `check_blood_replay.py --directions --impacts --impact-variants --first-phase` y `prepare_impact_variants_review.py`. Opciones de producción: `OPENFODDER_IMPACT_CATALOG=1` y `OPENFODDER_IMPACT_VARIANTS=1`, junto al catálogo de protagonistas/híbrido. Variantes apagadas conserva A; el esquema1 del piloto previo sigue compatible. Los diagnósticos `IMPACT_BIRTH`/`IMPACT_VARIANT` permiten comprobar nacimiento lógico y elección retenida sin convertirlos en estado de simulación.
