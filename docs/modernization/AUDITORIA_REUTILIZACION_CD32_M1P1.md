# Reutilización acotada — referencia CD32 M1P1

**Autorización posterior07-12:**Miguel aprueba todos los tres pasos propuestos (piloto limitadoM1P1sin arte nuevo/terreno clásico, revisión jugable y fragmento mínimo de terrenoHD después de esa revisión) y pide continuar en hilo nuevo. El piloto pasa a **AUTORIZADO, NO INICIADO**; no se presume aceptación visual. Las etiquetas «propuesto» del cuerpo son el estado histórico de esta auditoría previa a la aprobación. Control operativo actualizado y [prompt de relevo](RELEVO_CD32_M1P1.txt).

**CD32.REUSE.AUD completado07-12: PASS de auditoría, no de sustituciónHD ni de aceptación visual.** Se usa la primera de las dos copiasCD32 verificadas de Miguel, solo lectura. Referencia:campaña originalCannon Fodder, misión1/fase1, «IT'S A JUNGLE OUT THERE», `mapm1`,19×15tiles/304×240lógicos. Source, datos originales, arte, candidatos y lanzadores permanecen intactos.

## Qué coincide y qué requiere cualificación

Se han extraído los cuerpos reales de `DecodeIFF`, `fileDeRNC` y `rnc_crc`, enlazando el decodificadorRNC acotado del proyecto en una herramienta privada. Ocho recursos de selvaCD32/TheOne (Army,Copt,Base,Sub0) se decodifican con ASan/UBSan/LSan sin fallos. El control reproduce exactamente los dos bancos de sprites y el atlas de terreno retenidos antes por el motor sobre la demo. No se implementa un decodificador alternativo ni se cambia el motor.

| Recurso | CD32 real | Demo TheOne | Consecuencia |
|---|---|---|---|
| Army | 320×336,4planos,53.760bytes | misma geometría, banco distinto | No basta compartir dimensiones para admitirlo. |
| Copt | 320×337,4planos,53.920bytes | 320×256,4planos,40.960bytes | Respetar altura real de cada plano; no copiar layout de demo. |
| Atlas Base+Sub0 | 399tiles16×16,51.072bytes | misma capacidad | Comparar porID y contenido; no confundir archivo diferente con contenido totalmente distinto. |

BancosCD32 decodificados:ArmySHA-256 `a719cea74bca20ceffe0f7eeac16a2bb24b08f97b689f7d157281477e85bf215`, Copt `5def56ebf92634cbc2472d4bce87000f48638e9a50d1261df807ec8f9ebe63bb`. **No se han añadido a ninguna whitelist.**

- **Terreno:**238/399tiles idénticos porID; el mapa elegido usa109IDs distintos y285posiciones.270/285posiciones (94,7%) usan tiles exactamente iguales a los de la demo. Las15restantes corresponden aIDs7,38,46,58,66y86; deben interpretarse desdeCD32, no sustituirse por el dibujo de demo. Esto acredita reutilización concreta del análisis de terreno, no identidad de mapas.
- **Hierba0:**bytes nativos idénticos y archivo de paleta base real idéntico; aparece17veces enCD32M1P1. La muestraHD existente conserva por tanto una referencia nativa realmente compartida conCD32. Su integración, repetición en el mapa y aceptación jugando siguen pendientes; no acredita el resto del escenario.
- **Protagonista:**170slots del catálogo existente examinados,105firmas conocidas/65nuevas, sin salidas de rango. Las24poses de marcha tienen geometría16×14pero firmas nuevas.16máscaras de transparencia son iguales a las de demo;8difieren en1–2píxeles. Es una base acotada para contrastar el arte existente, no permiso automático de reutilización. Cinco posesCC/F0–4tratadas como vacías en la demo contienen dibujos enCD32: no mantener esa suposición como garantía universal.
- **Enemigos/sombras:**340slots examinados,261firmas conocidas/79nuevas, sin salidas de rango. Las24poses de marcha enemiga (8direcciones×3frames) son idénticas a firmas ya cualificadas.56slots cambian su clasificación vacía/no-write, entre ellos guardiaDC y otras variantes: no extender ciegamente sus decisiones de demo aCD32 ni modernizar nuevas familias por esta auditoría.
- **Anclas y sombras:** la comparación parte de las mismas tablas fuente retailAmiga, con columnas/filas/modificadores porpose y firma que incluye dimensiones; los offsets nativos siguen siendo autoridad. Los cambios de dibujo/vacío afectan a la reutilización y deben conservarse por recurso/estado. No fusionar sombras independientes con cuerpos ni inventar sombras para entidades nuevas. Esta auditoría estática no acredita alturas/agua/explosiones u oclusiones en una sesiónCD32.

ElSPT inicial contiene2actores tipo0,3tipo5 y uno de cada tipo13,14y66. No es el censo de todos los actores/estados que puedan crearse durante el juego. Los elementos fuera del arte ya modernizado deben conservarse nativos válidos, sin abrir producción de otras familias.

## Límite encontrado y siguiente bloque concreto

El catálogo actual todavía rechaza los bancosCD32 desconocidos: **no hay pilotoHD CD32 cualificado**. Compartir decodificación, geometría o algunas firmas no sustituye las comprobaciones de origen, recurso, pose y semántica. Los cambios de poses vacías impiden declarar compatible el catálogo completo o toda la campaña.

**Propuesta siguiente: CD32.M1P1.PILOT**, una sola fase y sin arte nuevo ni cambios de simulación. Preparar copia privada de trabajo; conservar ambas carpetas originales. Primero obtener un censo real de esa fase con control clásico, para separar los slots efectivamente usados de variantes no observadas. Después cualificar explícitamente los bancos y poses requeridos con el arte existente, manteniendo el dibujo clásico válido de los elementos ajenos al alcance y el rechazo/fallback ante firmas o datos inválidos. Validar composición, bordes/oclusiones/sombras, errores y equivalencia lógica focalizada Windows/Linux antes de entregar un lanzadorCD32 independiente. La aceptación de proporciones y continuidad corresponderá a Miguel jugando en la referenciaCD32.

No ampliar de entrada el catálogo a todaCD32, rellenarCC/guardia/líderes por conveniencia, subir el presupuesto, generar más terreno ni investigar las peculiaridades de nieveTheOne. El efecto visible buscado es comprobar los personajes ya aprobados **en el destino principal real**; el terreno seguirá clásico en ese primer piloto. Después se podrá concretar la integración de un único fragmento de suelo fiel al original.

## Evidencia y reproducción

[Copias/fase verificadas](evidence/cd32-reference-selection-v1.json), [comparación de recursos/poses/tiles](evidence/cd32-reuse-audit-v1.json). Recursos nativos/derivados y detalle privado en `C:/Users/migue/.codex/visualizations/2026/12/02/01a23701-65bc-7362-8cd6-05889c1e3f47/cd32-resource-audit-v1`; ninguno se incorpora aGitHub.

`verify_cd32_reference.py` comprueba ambas copias. `build_amiga_resource_audit.py --out <privado/nuevo.cpp>` extrae los cuerpos fuente. Compilar con C++14, `-ISource`, `Source/Amiga/dernc_bounded.cpp` y ASan/UBSan; ejecutar con LSan habilitado. El binario recibe `iff|raw <entrada> <salida-nueva>` y rechaza sobreescribir su salida; fuentes originales solo lectura. Se decodifican los cuatro archivos citados de cada edición a la carpeta privada. Conservar su metadata de stdout en `decoded-metadata.json` con edición/nombre/hash. `audit_cd32_reuse.py --decoded <privado> --cd32 <original> --candidate <candidatoHD anterior> --out <resumen> --details <detalle-privado>` reproduce la comparación estática sin modificar catálogos.

El primer enlace aislado omitióCRC; se corrigió añadiendo la función real ya existente. Los avisos de literales multicaracter proceden del cuerpoIFF original, sin fallos de sanitizadores. No se amplió/recompiló toolchain externo. No se repitenH3/CI del motor inalterado; **replayCD32, publicaciónHD y prueba jugable PENDIENTES**.

Próximos: (1) pilotoM1P1 **PROPUESTO**, alcance descrito arriba; (2) revisión visual enCD32 **CONDICIONADA** a su cualificación; (3) fragmento mínimo de terreno **PROPUESTO**, depende de esa revisión y conserva la fidelidad al original. Siguiente acción recomendada: confirmar el alcance del piloto acotado, no producir más arte. Auditoría de referencia/reutilización completada; Source/arte intactos. Escalado:NO. Nuevo hilo:recomendable al iniciar el nuevo piloto, con este relevo publicado, por cierre del bloque autorizado de auditoría.
