# Hierba 0 — muestra visual pendiente de revisión

Una textura nueva estilo C — Pintado moderado, para un tile Amiga de16×16lógicos. `source.png` es el maestro ImageGen inalterado; solo se utilizó C01 como referencia de estilo, sin introducir imágenes comerciales en la generación. El prompt exacto está en `prompt.txt`. Los originales nativos de la auditoría permanecen privados.

Derivados opacos:128×128/8× y192×192/12×, RGBA sin premultiplicar y PNG exactos. Mismo origen(0,0), sin recortes, corrección de bordes, espejado ni sombras nuevas. Exportación C++ por promedio de cajas enteras del maestro completo; `manifest.json` registra hashes, dimensiones, métricas descriptivas y referencias de contraste.

![Contraste estático con soldados aprobados](contrast-12x.png)

Izquierda:3×3 repeticiones a12×. Derecha:la misma base con C01, enemigo azul y sus sombras aprobadas, a12× exacto. **Diagrama estático, no captura del juego**: no valida el orden/oclusión real ni la continuidad de todos los actores. El error medio RGB en las uniones está próximo al de vecinos internos; no prueba que la repetición resulte invisible o agradable.

**Estado actualizado 14-12-2026:** valoración favorable de Miguel de una casilla integrada en CD32 M1P1 como hierba baja/lisa, válida siempre que el terreno futuro tenga variedad de frondosidad y altura aparente fiel al original. No aceptación de toda la repetición estática, de un mapa completo ni autorización de nuevas variantes. [Revisión acotada](../../../docs/modernization/evidence/cd32-terrain-user-review-20261214.json). Maestro y derivados intactos.

Reproducir: generar/configurar el proyecto con `build_terrain_native_probe.py` (receta en `docs/modernization/PILOTO_TERRENO_M1P2.md`) y compilar el target `terrain_export`. Ejecutar `tools/modernization/export_terrain_sample.py --out assets/modernization/terrain-grass-000-v1 --exe <terrain_export> --candidate <candidato12x cualificado> --asset-builder <exportador RGBA existente>`. Necesita Python/Pillow y los headers ya disponibles; no descarga herramientas. Rechaza sobrescribir un artefacto diferente y comprueba los hashes de los soldados/sombras reutilizados.
