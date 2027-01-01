# OpenFodder · plan operativo · 01-01-2027

## Única tarea activa · SESION.CD32.1
**Cierre técnico de CI resuelto. Pendiente el recorrido real del tramo inicial.** Codex puede revisar la evidencia local del candidato y registrar únicamente resultados nuevos. Miguel juega. No abrir ventanas automáticamente, recompilar, cambiar código ni repetir CI para este paso.

1. Buscar primero una sesión posterior a `sesion-20261230-104454` del candidato `ac969d86` en `build/cd32-original-fade/sesion-*`. Leer solo resumen, transiciones, errores y salida. Contrastar con lo comunicado por Miguel. Si faltan pruebas, indicar en una respuesta qué acción falta y esperar. Sin nueva evidencia, no editar ni crear informes.
2. **Primer resultado:** con `PROBAR_CD32_ORIGINAL.cmd`, arranque original → M1P1 → M2P1 → M2P2, recuperar control sin relanzar. Verificar interfaz entre fases, HUD, foco, audio y órdenes. Sin saltos ni victorias artificiales. El visor se limita a estas tres fases.
3. **Cierre del tramo:** pausa y reanudación (P), rendición (Esc) con supervivientes y derrota con reintento por separado. Comprobar salida normal de motor y visor, sin pérdida del modo moderno. [Manual](ACEPTACION_MANUAL_ORIGINAL.md) CA02, SE05 y SE06 solo en el alcance observado. Separar registro técnico de aceptación de Miguel.
4. Si falla, conservar sesión, fase, acción y primer error. Elevar el defecto reproducible antes de modificar el candidato. Incidencia previa al dividir grupos aún abierta. No perseguirla sin reproducción.

## Referencia mínima
- `ac969d86` fundido aceptado, 29.303 dibujos y 0 fallos en la sesión citada. [Linux PASS](https://github.com/Cacheirez/openfodder/actions/runs/52750660397) en `2ef69d20` tras corregir el control de Intro. [Windows](https://github.com/Cacheirez/openfodder/actions/runs/52734551391) y [H6](https://github.com/Cacheirez/openfodder/actions/runs/52734551378) PASS reutilizados de `20fb15c2`. Sin nueva ejecución Windows en `2ef69d20`.
- Modo original: M1 compacta centrada, bandas negras sin entrada. En mapas amplios, mundo 352×225 interactivo con `--wide-input`, HUD 48 prioritario. El piloto .3 conserva laterales de observación. [Histórico, incidencias y recuperación](https://github.com/Cacheirez/openfodder/blob/2ef69d20543ac6ce23e75222a79dd2ddd39f5334/docs/modernization/PLAN_TRABAJO.md) solo bajo demanda. SCR60 congelado.

## Después del recorrido · sin ejecución automática
- Revisar con dirección técnica la extensión controlada a más fases y entornos antes de retirar el límite. Sin cierre global de campaña.
- Hilo artístico independiente: ART.01 y preparación conceptual de ART.02 en lectura sobre el [plan artístico](PLAN_ARTISTICO_CD32.md). Primera propuesta de suelo M2P1, después vegetación y objetos. Sin generación por lotes, integración ni cambios de motor en este encargo.
