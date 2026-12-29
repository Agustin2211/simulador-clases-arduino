# Etapa 2: interfaz nueva

Las piezas conservan el tamaño y la posición de sus patas, así los circuitos de la etapa 1 abren igual. Se ven grandes porque la vista arranca ampliada.

- [x] Colores y tipografía de la maqueta, en tema claro y oscuro (`src/gui/thememanager.cpp`)
- [x] Cables encendidos con 0 y 1 encima. Se apagan con el botón «0/1» y con «Más → Cables que se encienden»
- [x] Compuertas, flip-flops, llaves, pulsadores y luces con dibujo nuevo
- [x] Panel por familias: clic para agregar o arrastrar (`src/gui/componentlist/paleta.cpp`). El resto, en «Más componentes»
- [x] Barra superior con palabras. El editor y los detalles quedan en «Más»
- [x] Diálogos en español

## Decisiones

- El número sobre un cable sale de su tensión: más de 2,5 V es 1, menos de 1,5 V es 0 y en el medio se ve «?».
- Desde el panel, el flip-flop RS tiene entradas directas, y los JK, D y T salen sin S ni R. En SimulIDE esas entradas vienen negadas: sueltas, dejan Q y Q̄ en 1. Se activan en las propiedades.
- Un flip-flop arranca en 0 o 1 al azar, como en la realidad. Es el comportamiento original de SimulIDE.
