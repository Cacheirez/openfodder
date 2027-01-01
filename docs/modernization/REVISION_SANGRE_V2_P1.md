# Sangrado exagerado V2 — revisión jugable

Miguel aprueba F0 como referencia («sí, está mejor»). Se completan cuatro frames: chorro ramificado conectado en F0/F1, fragmentos en F2 y restos en F3. Se conserva el maestro aprobado; un recorte compartido evita normalizar por separado el tamaño de cada frame. La pintura ocupa como máximo12×6unidades dentro del comando nativo16×6. No cambia emisión, ancla del comando, altura, orden, reloj ni simulación.

**PASS técnico; valoración jugable final pendiente.** Se moderniza solo el sangrado independiente tipo23/hoja96. Los impactos de bala tipo6/96 siguen clásicos y pendientes de alcance. V1 y todos los lanzadores anteriores permanecen intactos.

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\PROBAR_SANGRE_V2_P1.cmd'
```

Solo comprobación de hashes y censos:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\Probar-P1-SangreV2.ps1' -Comprobar
```

Comparación clásica: mismo script con `-Modo clasico`. Comparación V1: conservar `PROBAR_SANGRE_P1.cmd`. El nuevo registro queda en `%TEMP%\OpenFodder-P1-SangreV2-*.log`, con referencias privadas en `sangre-v2-snapshots-*` junto al lanzador.

Revisar intensidad cómica, continuidad y tamaño del chorro junto al soldado herido, desaparición tras los cuatro frames y oclusiones. El mismo efecto23 también se usa en algunas caídas/muertes: no se ha creado una nueva selección de estado o dirección. La aceptación de F0 no implica aceptación de la animación en movimiento.

## Comprobaciones y recuperación

- 477activos por densidad,26.751.488bytes a8× y60.190.848a12×, dentro de64MiB. Los descriptores de protagonistas, enemigos y todos los activos ajenos a sangre permanecen idénticos.
- WindowsASan/UBSan y LinuxASan/UBSan/LSan: ocho contratos de sangre y56composiciones por densidad/sistema, con altura, recortes y dos efectos; regresión de679contratos enemigos PASS.
- M1P2 actual con V2 en ambos sistemas:1546estados lógicos de referencia,4635publicacionesHD completas,1791de sangre, sin sangre clásica/missing/recuperación de escena. Totales de publicación por actor/estado idénticos aV1.
- Source y CMake siguen idénticos a60680918: se reutilizan sus cinco checks completos Windows/Linux/H6 y el H3 de11fases/11361estados del mismo ejecutable; no se repiten por cambiar solo el arte. [Evidencia actual](evidence/blood-v2-integration-v1.json).

El candidato privado nuevo está en `blood-v2-review-v1/candidate`; el ejecutable conserva SHA256 `67af7df83c42a2f9355bf69f5e17f0d75a9facd2dedbb91f786a14e77c6d3c99`. Manifiesto12×: `ba75ca8b7d766c28a653774ea308a3d76d40914379fa136deb584ae2525e22dd`. Para recuperar V1 basta usar su lanzador anterior; no se han sobrescrito sus recursos. Los datos comerciales y referencias nativas permanecen fuera de GitHub.

Persisten los límites documentados de campaña completa y el CD32 comercial no ejercitado: esta revisión acredita la escena M1P2, no modernización continua de todos los escenarios. No se amplía a nuevas familias, sombras inventadas ni faseB.

Reproducción: `export_blood_v2_animation.py` crea cuatro exportaciones con recorte compartido; `prepare_blood_v2_candidate.py` sustituye solo los cuatro activos23; los validadores ya cualificados comprueban composición y regresión; `check_blood_replay.py --first-phase` contrasta el replay real; `prepare_blood_review.py --version 2` crea un lanzador nuevo sin sobrescribir anteriores.
