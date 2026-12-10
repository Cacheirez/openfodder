# Censo privado CD32 M1P1 — 8 de diciembre de 2026

`CD32.M1P1.PILOT.CENSUS`: censo real acotado y control clásico comprobados.
No es una partida ganada ni cualificación HD o aceptación visual.

Se conserva HEAD inicial `7dd45232`, PR #1 abierta/borrador/sin fusionar y el ZIP
sin seguimiento. La publicación Git se comprobó sin publicar cambios de prueba.
No cambian Source, arte, originales, candidatos anteriores ni referencias H3.

La copia privada contiene los 277 archivos de `Data/Amiga_CD`, los recursos
comunes Plus, Scripts y la campaña original. No se copian otras ediciones retail
ni configuraciones/partidas originales. USERPROFILE apunta a un perfil privado
vacío para evitar que la búsqueda de datos encuentre otra instalación.
Campaña Cannon Fodder, misión 1/fase 1, `mapm1`, «IT'S A JUNGLE OUT THERE».

| Observación | Estados comparados | Metadatos nativos | Resultado lógico |
|---|---:|---:|---|
| Entradas neutras, 600 ticks de entrada | 699 | 14 | Clásico = diagnóstico |
| Movimiento y disparo, 1.800 ticks de entrada | 1.899 | 32 | Clásico = diagnóstico |

Son fixtures nuevos de entradas de ratón, no replays prestados de demos. Se fijan
las semillas de reproducción y los límites originales de 45 sprites/10 enemigos;
no se parchea estado, reglas, armas, RNG ni simulación. El guard normal de
agotamiento aborta ambos casos sin victoria; el ejecutable devuelve `-1`
(`4294967295` en Windows). **La prueba de misión no pasa**. Lo comprobado es
la equivalencia de estados y los contratos de los comandos realmente emitidos.
La revisión pública de tests fijada por el proyecto no incluye la campaña retail;
el antiguo directorio privado de replays tampoco está disponible en su ruta.

Los dos bancos capturados coinciden con la auditoría previa: Army 53.760 bytes,
320×336; Copt 53.920 bytes, 320×337. Se comprueban hashes, cotas y contratos de
fuente de los 32 comandos observados, sin recorrer de nuevo todos los slots.
Hay diez poses protagonistas, cuatro enemigas y dieciocho comandos asociados.
No se observaron sombras independientes, agua ni estados aéreos: **PENDIENTE**.
El censo deduplica por contrato; no cuenta todas las presentaciones ni todas las
variantes posibles de una partida.

La ruta diagnóstica usa el candidato antiguo solo para activar la captura antes
del rechazo. Los bancos CD32 continúan rechazados por ese catálogo. No hay HD
CD32 cualificado. **Corrección tras seguir la ruta activa:** el límite de 256 filas de
`OrderedSoldierRegistry::canKeepNativeAmiga8` pertenece a la ruta legacy. El
piloto actual resuelve a través de `NativePlayerCatalog`, cuya validación usa
la altura real, las cotas completas y las identidades de banco/pose. No hace
falta modificar Source por ese límite. La admisión acotada de bancos y firmas
CD32 y sus pruebas siguen pendientes.

## Recuperación y reproducción

Raíz privada:
`C:/Users/migue/.codex/visualizations/2026/12/08/01a25345-c821-7bd3-a8be-554a9d8c5a2d`.
Subdirectorios `cd32-m1p1-census-v1` y `cd32-m1p1-active-census-v1`: datos,
fixtures, manifest privado de copia, ejecutables, logs, trazas y capturas.
No incorporar esos archivos comerciales a Git.

`prepare_cd32_census.py --out <nuevo> prepare --source <original-solo-lectura>
--prior <W> --profile idle|sweep` prepara una carpeta nueva. Después, `--out
<carpeta> run --mode classic` y `run --mode census --candidate <anterior/12x>`.
`audit_cd32_census.py` recibe `--snapshots`, `--candidate`, `--out` y
`--details` privados. No sobrescribe candidatos ni admite firmas automáticamente.

[Evidencia compacta y hashes](evidence/cd32-m1p1-census-v1.json).
Siguiente única: `CD32.M1P1.PILOT.CONTRACT`, dentro del piloto autorizado.
Después: cualificación técnica focalizada, lanzador independiente, revisión
jugable de Miguel y, tras su puerta visual, fragmento mínimo de terreno HD.

## Bloqueo de continuación

El entorno cualificado `openfodder-d3-crops` ya no está en la ruta del relevo.
`OpenFodderD3` está registrado, pero no arranca por ausencia de su disco
`linux-wsl/ext4.vhdx`. Ubuntu arranca sin compilador C++ ni CMake. La carpeta
Windows `win23` tampoco existe; el clang 19.1.5 de Visual Studio no acredita
el runtime ASan23 anterior. Dos vías existentes comprobadas, sin repetirlas
ni instalar infraestructura. El candidato queda sin preparar; detener para
localizar/restaurar el entorno. [Evidencia y recuperación](evidence/cd32-m1p1-environment-block-v1.json).

### Actualización del 10 de diciembre

Miguel no encuentra copia recuperable del entorno anterior. La asociación de
WSL en el registro identifica el disco de 3.353.346.048 bytes de AppData como
**Ubuntu**; OpenFodderD3 conserva una ruta distinta cuyo disco sigue ausente.
No se ha montado el VHDX, arrancado distribuciones, reasignado registros ni
instalado herramientas durante esta comprobación.

La propuesta es preparar un entorno mínimo sustituto en Ubuntu y reutilizar las
herramientas Windows disponibles, con pruebas y sanitizadores cualificados.
Recuperar exactamente LLVM23 o los antiguos nombres de carpetas no es una
garantía del juego: sí lo son las pruebas exigidas y la evidencia de sus límites.
Las herramientas y sus recetas deben residir en una raíz local permanente
elegida con Miguel, fuera del checkout, visualizaciones y temporales; rutas y
configuración de máquina permanecen privadas.
Esta preparación de infraestructura requiere decisión de Miguel conforme al
bloqueo registrado; el alcance del piloto ya está autorizado.
[Identificación y propuesta](evidence/cd32-wsl-disk-identification-v1.json).
