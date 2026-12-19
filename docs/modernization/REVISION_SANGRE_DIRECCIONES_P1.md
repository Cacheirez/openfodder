# Sangrado en dos direcciones — revisión jugable

[Revisión real05-12](evidence/blood-direction-review-20261205-v1.json):4317presentacionesHD, ambos sentidos y ninguna alternancia dentro de los205efectos dibujados;10414composiciones completas sin fallback. No acredita aceptación global ni campaña completa.

Prototipo autorizado E3.BLOOD.DIR. La animación derecha V2 se conserva y se añade una izquierda con cuatro frames propios. Cada emisión elige una dirección al nacer y la mantiene durante toda su animación. Ambas parten del mismo origen del cuerpo; el desplazamiento del dibujo HD permite igual tamaño sin cambiar coordenadas, altura, físicas, RNG ni reloj lógico.

**PASS técnico y CI5/5. Miguel lo ha comprobado jugando y valora: «ahora queda mejor» (05-12-2026). Hito autorizado completado en este alcance.** Solo afecta al sangrado tipo23/hoja96, usado en soldados malheridos y algunas caídas/muertes. Los impactos de bala tipo6/96 siguen clásicos, fuera de este alcance.

Ejecutar desde PowerShell:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\PROBAR_SANGRE_DIRECCIONES_P1.cmd'
```

Solo comprobación de hashes y censos:

```powershell
& 'C:\Users\migue\.codex\visualizations\2026\11\19\01a1f3ca-14cf-76a1-a9ab-bf2ff6bf17c3\Probar-P1-SangreDirecciones.ps1' -Comprobar
```

Comparación clásica: mismo script con `-Modo clasico`. El lanzador anterior `PROBAR_SANGRE_V2_P1.cmd` conserva la sangre derecha V2 y su ejecutable. El nuevo registro queda en `%TEMP%\OpenFodder-P1-SangreDirecciones-*.log`, con referencias privadas en `sangre-direcciones-snapshots-*` junto al lanzador.

Revisar que los chorros salgan del cuerpo hacia ambos lados, mantengan tamaño e intensidad cómica, no cambien de sentido entre frames y respeten oclusiones y bordes. No se pretende orientar la sangre según el disparo o la dirección del soldado: son dos variantes visuales por emisión, sin nuevas trayectorias físicas.

## Evidencia técnica y recuperación

CI completa del commit5034db4e: dos Windows, dos Linux y H6, todos finalizados en verde. Source/CMake idénticos al motor056d280e usado para los replays locales. Linux incluye ASan/UBSan/LSan/TSan. [Cinco ejecuciones y correspondencia de fuentes](evidence/blood-direction-ci-v1.json). El commit de este relevo solo cambia documentación/evidencias; no requiere repetir la CI del mismo código.

- 481activos y16slots direccionales;26.849.792bytes a8× y60.412.032a12×, dentro de64MiB. Los demás cuerpos y sombras conservan sus activos anteriores.
- WindowsASan/UBSan y LinuxASan/UBSan/LSan:1240comprobaciones de integración por sistema;112composiciones de activos reales por densidad/sistema, incluidos ancla común, recortes con signo, altura, oclusión de cero/igual color, Save/Restore y dos efectos. Regresión de catálogos y679contratos enemigos PASS.
- Replay M1P2 en ambos sistemas:1546estados de referencia,4635publicaciones completas y1791presentaciones de sangre, sin fallback.85emisiones (47derecha/38izquierda) idénticas con cadencia normal/0/1/5; cada efecto mantiene su variante. Cadencia0 prueba nacimiento y lógica, sin dibujar.
- H3 completo con el nuevo motor:11fases/11.361estados canónicos, dos pasadas y detección de mutaciones por sistema. Referencias clásicas intactas. [Evidencia de integración](evidence/blood-direction-integration-v1.json).
- La CI inicial detectó hashes de fuente desactualizados en la evidencia estática de vehículos. Se revisaron las cuatro fuentes modificadas: rutinas de vehículos y campos nativos idénticos; solo metadatos de presentación añadidos. Se preserva la barrera estricta. [Revisión explícita](evidence/vehicle-blood-source-review-v1.json).

Candidato privado: `blood-direction-review-v1/candidate`. Ejecutable SHA256 `43148ebdde4ed0eb36f0c697ec5a4d34b7e0222819bcfaad00f84fd8f30c6ddc`; manifiesto12× `4c9bb6650f8916a57b4879bba57e2445871133b8f62e3625bc62df9c9e6f2bc9`. Se recupera V2 con su lanzador anterior. Los datos comerciales y referencias nativas permanecen fuera de GitHub.

Persisten los límites de continuidad HD de campaña completa y el CD32 comercial no ejercitado: esta revisión acredita gráficamente M1P2. No autoriza nuevas familias, impactos, faseB, scroll ni16:9.

Reproducción: `export_blood_v2_animation.py --direction left`, `prepare_blood_direction_candidate.py`, validadores focalizados, `check_blood_replay.py --directions --first-phase` (opcional `--presentations 0/1/5`) y `prepare_blood_review.py --version 3`. Los recursos izquierdos se generan desde maestros propios, sin reflejar los derechos.
