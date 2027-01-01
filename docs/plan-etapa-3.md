# Etapa 3: tabla de verdad, diagrama de tiempos y paso a paso

Objetivo: que se vea por qué un circuito hace lo que hace, sin agregar ejercicios ni desafíos.

## Qué se agregó

| Parte | Archivos |
|---|---|
| Nombres y niveles de las señales | `src/gui/explicar/senales.*` |
| Historia de las señales | `src/gui/explicar/registro.*` |
| Diagrama de tiempos | `src/gui/explicar/cronograma.*` |
| Cálculo de las tablas | `src/gui/explicar/tablas.*` |
| Panel del componente elegido | `src/gui/explicar/panelelegido.*` |
| Ventana con la tabla de todo el circuito | `src/gui/explicar/ventanatabla.*` |
| Avance hasta el flanco y corrida inmediata | `src/simulator/simulator.*` |
| Prueba automática | `pruebas/explicar.py`, `src/gui/testing/explicartest.*` |

## Decisiones

- El registro solo lee: no agrega eventos ni cambia los resultados de la simulación.
- La tabla de una compuerta sale de la misma función que usa la simulación. La de un flip-flop sale de sus entradas, y la prueba compara lo que anuncia con lo que pasa en el flanco siguiente.
- La tabla de todo el circuito se calcula en una corrida aparte, sin tocar las llaves. Si había una simulación en marcha, se reinicia.
- Si el circuito tiene memoria o no se queda quieto, no se inventa una tabla: se explica el motivo.
- Un paso termina un poco después del flanco (un octavo de período, como mucho un cuarto de segundo) para que el cambio se vea en el diagrama.
- Si una señal cambia más de 400 veces entre dos cuadros, el tramo se dibuja como un bloque lleno.

## Cómo se prueba

`pruebas/correr.sh` corre los 24 circuitos de antes y 11 pruebas nuevas: tablas contra valores calculados aparte, circuitos con memoria, osciladores, contadores de 1 Hz a 1 MHz y pasos sin reloj.
