# Arte de soldados para integración

Los directorios incluyen fuentes e intermediarios. No seleccionar imágenes por nombre, fecha o búsqueda recursiva.

- Para cuerpos con contacto usar [pintura de suelo](ground-shadow-paint/README.md) y sus registros `placements.json`, `player-special-placements.json` y `enemy-v2-placements.json`. La sombra se vincula en el manifiesto final. Conservar las sombras independientes y las excepciones de agua, vuelo y daño.
- Enemigos con [uniforme azul](enemy-blue-pose-art.json) y ambos bandos con [escala de natación aprobada](swimming-scale-art.json). Los registros de origen sirven para reconstrucción y verificación, no para elegir versiones finales.
- Descartados para juego y para nuevas entregas: paquetes sin los vínculos obligatorios, pruebas de sombra V1/V2 y proyección sin contacto, primeros encuadres de natación aliado D3/D5 y enemigo D0/D6. Los derivados retirados se recuperan solo para consulta en el [historial](https://github.com/Cacheirez/openfodder/tree/a0e14c79c9ccd0265eba7e863d85d926d7fdd250/assets/modernization/). No reutilizar candidatos anteriores ni sus copias locales como paquetes finales.
