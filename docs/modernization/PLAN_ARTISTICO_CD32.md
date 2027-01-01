# Preparación artística de la campaña CD32

28-12-2026 · H6–H8 · Base de análisis [57eefd91](https://github.com/Cacheirez/openfodder/tree/57eefd91608f872132feb6cae828d4685589293c). La autorización operativa sigue en [PLAN_TRABAJO](PLAN_TRABAJO.md). Este documento organiza la producción futura. No acredita integración ni aceptación de las 72 fases.

## Qué queremos ver primero

Una escena completa y legible a escala de juego. Mantener el estilo C01 de pintado moderado. En el modo original panorámico (400×225), reservar 48 columnas al HUD y mantener legible todo el mundo interactivo de 352 columnas. Solo el piloto .3 limita los laterales a observación. En M1 conservar la vista compacta centrada, sin arte ni interacción en las bandas negras. Los protagonistas y la infantería enemiga tipo 5 aceptados en M2P1 fijan la escala, el contraste y la cantidad de detalle. Conservar su presentación y sus sombras. No extrapolar su aceptación a otras fases.

**Primera revisión propuesta · M2P1, selva.** Componer una vista real que reúna suelo, vegetación baja y alta, un arbusto y un árbol, con tropas delante y detrás cuando la escena lo permita. El censo registra tres arbustos, cinco árboles y un ave de tipo 67 en el mapa. Buscar el encuadre en los datos privados sin mover objetos. Si hace falta, usar dos vistas de la misma fase. Comparar encuadre original y propuesta con cámara idéntica, una vista del juego completo y un recorte al tamaño de lectura. Comprobar también en movimiento. Miguel decide si se distinguen aliados, rivales, obstáculos y destinos sin esfuerzo.

1. Revisar el [antecedente de hierba de M1P1](evidence/cd32-terrain-user-review-20261214.json). El acabado liso funciona en claros. Alternar suelo expuesto, hierba baja y vegetación más densa según el lugar. Identificar bordes y esquinas reales antes de fijar cuántas piezas hacen falta. Evitar el efecto de alfombra y la repetición de manchas durante el scroll.
2. Trabajar una familia cada vez. Primero el suelo continuo y sus uniones contra los actores actuales. Después el arbusto 13 y el árbol 14 por separado. Verificar bases, copas, ocultación, daño, restos y sombra únicamente en estados constatados. No aplanar un objeto interactivo en el fondo ni dar aspecto de barrera a terreno transitable.
3. En M2P2 comprobar qué se reutiliza sin cambios. Revisar por separado tejado 15 y puerta 20, caja 37, cuerpo flotante 27 y aves 66/67. Seguir un edificio antes y después de su destrucción, incluidos cambios del suelo y efectos que se observen. No presuponer que puerta y tejado forman un solo sprite.
4. Si el lenguaje visual funciona, comparar una escena representativa de cada entorno antes de encargar series. Un recurso nuevo necesita una diferencia visible justificada. Una nueva fase, por sí sola, no exige repintar.

## Dirección por entorno

Propuestas de color y textura pendientes de ver sobre el terreno original. Mantener las diferencias de paleta entre mapas y el reconocimiento de amenazas y objetos recogibles. Los motivos de terreno deben localizarse en los mapas antes de producirse.

| Entorno | Lectura a distancia | Muestra y riesgo a revisar |
|---|---|---|
| Selva | Claros cálidos entre masas verdes más oscuras, copas con volumen y orillas diferenciadas | M2P1–2. Separar botas y sombras del suelo. Probar agua y densidad variable sin ocultar al soldado |
| Ártico | Nieve mate, hielo frío y sombras azuladas con detalle en blancos | M12P4 para muñeco y tanque, M12P6 para plataforma. Distinguir hielo, nieve y áreas de acceso, evitar destellos al desplazar |
| Desierto | Arena ocre, roca seca y siluetas de vegetación escasa | M6P2 para las dos variantes de arbusto, edificio y munición. Preservar el contraste de cajas, civiles y borde de simas donde existan |
| Páramos | Hierba apagada, piedra y caminos con bordes irregulares | M20P1 y M23P3. Separar suelo, trampas, vehículos y fauna. Revisar cruces, casas y puentes en las fases donde aparezcan |
| Base subterránea | Suelos industriales sobrios, juntas discretas, luces reservadas a señales útiles | M18P3 para rescate y M24P4–6 para ordenadores 108–110. Revisar puertas, oclusión, cambios de estado y legibilidad de objetivos |

## Inventario y orden de revisión

Fuente [censo de campaña](evidence/cd32-sprite-census.json) y [diccionario de ID](CD32_CENSO_SPRITES.md). 24 misiones, 72 fases, 1.951 registros iniciales, 167 reservas Null excluidas. Los 1.784 registros restantes contienen 71 tipos y 201 combinaciones de tipo y entorno. Un tipo puede tener varios aspectos, compartir imágenes o no dibujar nada. El recuento de imágenes necesarias sigue abierto.

| Entorno | Fases | Tipos iniciales sin Null | Fases de la primera selección |
|---|---:|---:|---|
| Selva (jun) | 14 | 37 | M2P1, M2P2, M4P3, M8P3, M11P2 |
| Ártico (ice) | 15 | 43 | M12P4, M12P6 |
| Desierto (des) | 14 | 41 | M6P2, M22P2, M22P3 |
| Páramos (mor) | 14 | 38 | M20P1, M23P3 |
| Base subterránea (int) | 15 | 42 | M18P3, M19P1, M24P4, M24P5, M24P6 |

- **A · 17 fases.** Primera búsqueda de ejemplos de los 71 tipos. Incluye la pareja M2P1–2. No exige jugar las 17 antes de enseñar la primera muestra.
- **B · 32 adicionales.** Completar las 201 combinaciones de tipo y entorno. Comparar el mismo tipo entre paletas, vehículos, edificios y figuras. Registrar reutilización cuando corresponda.
- **C · 23 restantes.** Revisar composiciones, uniones, geometrías, excepciones de paleta y eventos propios. Cualquiera puede aportar terreno o animaciones inéditas. Las 72 requieren comprobación final.

Selección por cobertura de conjuntos sobre las claves de `phases[].counts` salvo 4, con M2P1 y M2P2 fijas. Se minimizó primero el número de mapas para los tipos y después para los pares con `base_tileset`, conservando A. Los grupos indican prioridad de inspección, sin alterar el orden jugable ni permitir saltos artificiales en aceptación.

## Familias y estados a localizar

| Familia | ID iniciales | Decisión visual o secuencia a contrastar |
|---|---|---|
| Soldados | 0, 5, 36, 106 | Reutilizar pilotos donde coincidan. Distinguir armamento, jefe, dirección, marcha, disparo, agua, caída, vuelo, daño y muerte |
| Entorno y fauna | 13, 14, 16–18, 24, 27, 60, 66–68 | Separar decoración, cobertura, animación de ambiente, restos y peligros. Revisar bucles, agua y pivotes |
| Edificios y objetivos | 15, 20, 25, 73–76, 88, 90, 100, 108–110 | Acceso, ocupación, aparición de actores, integridad, destrucción, ruina y suelo revelado |
| Civiles y rescate | 61, 62, 70, 72, 83 | Espera, liberación, seguimiento, entrega y bajas. Verificar si 83 produce dibujo antes de pedir arte |
| Suministros, trampas y mejoras | 37, 38, 54–56, 91–96, 98 | Apariencia normal, oculta, activa, recogida o destruida según corresponda. Conservar visibilidad de trampas y distinción de mejoras doradas |
| Vehículos de superficie y torretas | 63–65, 69, 78–82, 84, 85, 105 | Vacío, ocupado, movimiento, orientación, arma, impacto y pérdida. Confirmar variante real de 82 y diferencias por entorno |
| Helicópteros y señalización | 40–44, 49–52, 99, 102–104, 107 | Plataforma, llamada, giro de rotor, altura, sombra, aterrizaje, desembarco, derribo y luces de identificación |

**Fuera del inventario inicial.** Los 37 tipos declarados sin entrada inicial se investigan por evento, sin dar por hecho que todos aparezcan. Revisar proyectiles y armas (2, 6, 33, 45, 46, 77, 97), sombras e insignia (3, 21, 22, 35), efectos y restos (12, 23, 39, 47, 48, 53, 57, 86, 87, 89), mensajes (28–30, 34, 58, 59), otros actores y variantes (19, 71, 101, 111–117). Incluir también los estados creados en ejecución de tipos ya censados. Consultar las [capacidades de vehículos](CD32_CAPACIDADES_VEHICULOS.md).

**Capas sin ID de entidad.** Inventariar en local las teselas realmente usadas y sus cambios tras destrucción, agua, bordes y animaciones de paleta. Revisar puntero, mira, entrada, salida, aterrizaje, selección, emblemas, insignias, cifras, mapa, pausa y mensajes. En pantallas separadas incluir título, Boot Hill, reclutas, briefing, servicio, guardado, carga, resultados y fin de partida. Respetar composición y zonas activas. No asumir que todas usan el visor de mundo.

## Criterio para pasar de una muestra a un lote

- Identificar en los datos autorizados fase, familia, estado, recurso, paleta, dirección, fotograma, ancla, orden y sombra. Para suelo incluir vecinos y estados antes y después. Distinguir original de consulta, maestro propio, derivado vigente y descarte. Reutilizar [registros vigentes](../../assets/modernization/README.md) y procedencia. No publicar datos privados.
- Mantener tamaño lógico y cadencia. Comparar a la densidad del piloto y a las demás soportadas antes de extender. Comprobar coste real de memoria y tiempo de presentación, carga al cambiar de mapa, uniones, recortes y ausencia de parpadeos o sustituciones intermitentes. No cargar toda la campaña a la vez.
- Registrar en la evidencia existente por fase y familia qué se observó, qué se reutilizó y qué queda pendiente. Distinguir revisión visual, integración técnica y aceptación jugando. Aplicar [manual CD32](ACEPTACION_MANUAL_ORIGINAL.md), especialmente IN03, UI01–04, AR01–04, TE01–07, VE01–08, EN01–03, BO01–05 y OB01–07 según el caso. Mantener simulación, colisiones y retorno clásico completos.
- Si la escena pierde legibilidad, cobertura o estabilidad, corregir la muestra antes de multiplicar variantes. Ninguna ausencia estática acredita que un objeto sea prescindible.

## Índice de las 72 fases

Mapa es el sufijo de `mapm`. Leer primero A, después B y C, por número de mapa dentro de cada grupo. «Primer ejemplo» indica el primer registro del tipo en ese orden de revisión. «Otro entorno» indica ID conocidos que aparecen por primera vez en ese entorno dentro de la selección. Los guiones indican que no se añade cobertura inicial en esa columna.

| Fase | Mapa | Entorno | Grupo | ID iniciales sin Null | Primer ejemplo | Otro entorno |
|---|---:|---|---|---|---|---|
| M1P1 | 1 | jun | C | 0 5 13 14 66 | — | — |
| M2P1 | 2 | jun | A | 0 5 13 14 67 | Player, Enemy, Shrub, Tree, Bird_Right | — |
| M2P2 | 3 | jun | A | 0 5 14 15 20 27 37 66 67 | BuildingRoof, BuildingDoor, Floating_Dead_Soldier, GrenadeBox, Bird_Left | — |
| M3P1 | 4 | ice | B | 0 5 15 20 37 66 67 | — | 5 15 37 66 67 |
| M4P1 | 5 | jun | C | 0 5 14 15 20 27 37 66 67 | — | — |
| M4P2 | 6 | jun | C | 0 5 15 20 66 | — | — |
| M4P3 | 7 | jun | A | 0 5 14 15 20 24 25 27 37 60 61 66 | GroundHole, BuildingDoor2, BoilingPot, Civilian | — |
| M4P4 | 8 | jun | C | 0 5 13 14 20 37 38 55 | — | — |
| M5P1 | 9 | ice | C | 0 5 15 16 20 36 37 38 66 | — | — |
| M5P2 | 10 | ice | C | 0 5 15 20 24 36 38 66 | — | — |
| M5P3 | 11 | ice | B | 0 5 15 20 36 38 63 | — | 38 63 |
| M6P1 | 12 | des | C | 0 5 15 20 36 37 38 | — | — |
| M6P2 | 13 | des | A | 0 5 13 14 15 17 20 25 36 37 38 61 62 75 | Shrub2, Enemy_Rocket, RocketBox, Civilian2, Door2_Civilian | 0 5 13 14 15 20 25 37 61 |
| M7P1 | 14 | ice | B | 0 14 20 24 27 36 37 | — | 14 24 27 |
| M7P2 | 15 | ice | B | 0 5 13 15 20 24 25 36 61 62 66 68 75 | — | 13 25 61 62 68 75 |
| M7P3 | 16 | ice | B | 0 5 13 15 20 25 36 41 64 68 70 | — | 64 70 |
| M8P1 | 17 | jun | C | 0 5 13 14 15 20 36 37 38 55 56 62 | — | — |
| M8P2 | 18 | jun | C | 0 5 14 36 78 88 | — | — |
| M8P3 | 19 | jun | A | 0 5 13 14 20 36 55 56 62 70 93 94 | Mine2, Spike, Civilian_Spear, Bonus_RankToGeneral, Bonus_Rockets | 36 62 |
| M8P4 | 20 | jun | B | 0 15 20 24 36 41 63 75 76 78 80 88 | — | 63 75 76 78 80 |
| M9P1 | 21 | ice | C | 0 5 13 15 16 20 24 36 37 41 64 74 81 84 | — | — |
| M9P2 | 22 | ice | C | 0 24 37 38 41 68 78 84 88 | — | — |
| M10P1 | 23 | des | B | 0 5 14 15 17 20 36 37 38 41 42 66 | — | 42 |
| M10P2 | 24 | des | B | 0 20 36 38 41 56 60 76 85 | — | 60 85 |
| M10P3 | 25 | des | B | 0 5 20 24 37 41 61 64 69 76 79 85 | — | 24 69 |
| M10P4 | 26 | des | C | 0 5 14 15 20 24 36 41 54 69 79 88 | — | — |
| M10P5 | 27 | des | B | 0 5 15 20 41 65 85 | — | 65 |
| M11P1 | 28 | jun | B | 0 5 14 15 18 20 25 36 41 42 60 75 84 | — | 18 42 |
| M11P2 | 29 | jun | A | 0 5 24 40 41 56 65 69 70 84 88 90 | Helicopter_Grenade_Enemy, Flashing_Light, Tank_Human, Tank_Enemy, Turret_Missile_Enemy, BuildingDoor3, Door_Civilian_Rescue | — |
| M11P3 | 30 | jun | B | 0 38 40 41 50 56 60 62 84 | — | 38 50 |
| M12P1 | 31 | ice | B | 0 13 16 24 36 40 41 65 66 68 74 78 81 84 88 91 | — | 74 78 81 91 |
| M12P2 | 32 | ice | C | 0 13 15 16 20 24 36 41 65 69 74 84 88 91 | — | — |
| M12P3 | 33 | ice | B | 0 20 36 41 50 54 64 65 78 84 88 92 | — | 54 92 |
| M12P4 | 34 | ice | A | 0 16 20 36 41 50 65 84 88 95 | Snowman, Helicopter_Unarmed_Human, Bonus_Armour | 0 20 36 41 65 84 88 |
| M12P5 | 35 | ice | B | 0 5 20 41 50 69 72 73 78 84 | — | 69 72 73 |
| M12P6 | 36 | ice | A | 0 40 41 79 85 88 99 100 102 | Turret_Missile2_Human, Turret_Missile2_Enemy, Helicopter_CallPad, BuildingDoor_Reinforced, Helicopter_Unarmed_Human_Called | 40 |
| M13P1 | 37 | mor | C | 0 5 20 24 25 36 41 68 78 81 84 | — | — |
| M14P1 | 38 | des | C | 0 36 41 52 54 75 79 85 88 | — | — |
| M14P2 | 39 | des | C | 0 15 20 41 43 54 64 79 85 | — | — |
| M14P3 | 40 | des | B | 0 5 14 15 20 41 50 72 73 85 | — | 50 72 73 |
| M15P1 | 41 | mor | C | 0 24 41 50 56 65 68 70 75 84 88 | — | — |
| M15P2 | 42 | mor | B | 0 20 36 37 41 49 54 68 78 84 88 91 | — | 37 54 |
| M15P3 | 43 | mor | B | 0 20 24 41 50 69 70 76 78 81 84 88 | — | 24 50 69 70 76 81 |
| M16P1 | 44 | int | B | 0 5 20 36 37 38 54 | — | 20 37 |
| M16P2 | 45 | int | B | 0 5 16 18 20 36 79 88 93 | — | 16 79 93 |
| M17P1 | 46 | mor | B | 0 5 20 25 36 41 56 65 68 72 73 84 | — | 5 25 72 73 |
| M18P1 | 47 | int | C | 0 5 36 38 41 54 72 73 78 84 88 | — | — |
| M18P2 | 48 | int | B | 0 20 61 64 76 78 88 | — | 61 64 |
| M18P3 | 49 | int | A | 0 5 36 38 41 51 72 73 80 81 84 88 | Helicopter_Missile_Human, Hostage, Hostage_Rescue_Tent, VehicleNoGun_Enemy, VehicleGun_Enemy | 0 5 36 38 41 84 88 |
| M18P4 | 50 | int | C | 0 5 18 20 41 64 72 73 78 84 88 | — | — |
| M18P5 | 51 | int | B | 0 41 51 64 69 88 | — | 69 |
| M19P1 | 52 | int | A | 0 40 41 54 81 84 88 99 103 | Mine, Helicopter_Missile_Human_Called | 40 99 |
| M20P1 | 53 | mor | A | 0 20 36 41 56 65 84 88 96 | Bonus_RankHomingInvin_SquadLeader | 0 20 36 41 56 65 84 88 |
| M20P2 | 54 | mor | B | 0 20 25 36 41 65 69 74 84 | — | 74 |
| M20P3 | 55 | mor | B | 0 20 36 41 43 49 65 69 70 84 88 90 | — | 43 90 |
| M20P4 | 56 | mor | B | 0 36 41 52 63 75 78 84 88 | — | 52 63 75 |
| M21P1 | 57 | int | C | 0 5 54 79 88 | — | — |
| M22P1 | 58 | des | B | 0 5 41 43 51 72 73 85 | — | 51 |
| M22P2 | 59 | des | A | 0 20 25 36 37 41 43 54 56 70 74 75 76 79 98 105 | Helicopter_Missile_Enemy, Door_Civilian, Door_Civilian_Spear, Bonus_RankHomingInvin_Squad, Turret_HomingMissile_Enemy | 41 54 56 70 79 |
| M22P3 | 60 | des | A | 0 41 61 64 66 74 79 82 83 | VehicleGun_Human, Vehicle_Unk_Enemy, Civilian_Invisible | 66 |
| M22P4 | 61 | des | B | 0 20 36 41 43 52 69 80 85 88 | — | 52 80 88 |
| M23P1 | 62 | mor | B | 0 41 50 61 62 65 68 69 78 88 91 | — | 61 62 |
| M23P2 | 63 | mor | B | 0 5 36 41 42 51 78 84 88 | — | 51 |
| M23P3 | 64 | mor | A | 0 41 42 44 49 66 67 68 78 91 | Helicopter_Unarmed_Enemy, Helicopter_Homing_Enemy, Helicopter_Grenade_Human, Seal, Turret_Missile_Human, Seal_Mine | 66 67 |
| M23P4 | 65 | mor | C | 0 36 41 49 50 52 76 84 88 | — | — |
| M23P5 | 66 | mor | C | 0 41 43 44 52 54 56 84 | — | — |
| M24P1 | 67 | int | B | 0 18 41 65 70 76 84 | — | 70 |
| M24P2 | 68 | int | B | 0 5 36 49 50 52 88 | — | 49 50 |
| M24P3 | 69 | int | C | 0 18 20 36 50 92 | — | — |
| M24P4 | 70 | int | A | 0 41 43 52 78 88 105 108 | Helicopter_Homing_Human, Computer_1 | 43 78 105 |
| M24P5 | 71 | int | A | 0 41 52 63 65 73 84 88 105 106 109 | VehicleNoGun_Human, Enemy_Leader, Computer_2 | 65 |
| M24P6 | 72 | int | A | 0 18 38 41 54 76 78 84 88 92 99 104 107 110 | Waterfall, Spider_Mine, Helicopter_Homing_Human_Called, Helicopter_Homing_Enemy2, Computer_3 | 76 |
