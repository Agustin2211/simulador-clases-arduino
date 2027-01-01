# Simulador para clases: diseño

28 de diciembre de 2026. Imagen de referencia: [tema oscuro](maqueta/simulador-v2-oscuro.png) y [tema claro](maqueta/simulador-v2-claro.png).

## Para qué es
Un programa instalado en Windows 8.1 para mostrar en clase compuertas, flip-flops y proyectos electrónicos con Arduino y sensores a alumnos de 14 a 16 años. Reemplaza a Proteus en las netbooks del gobierno. Tiene que ser lindo de ver y no sentirse aburrido.

Los ejercicios los da el docente en papel. El programa solamente simula.

## Qué tiene que hacer
1. Instalarse en Windows 8.1, de 32 o 64 bits, sin clave de administrador. También hay un `.deb` para Linux Mint de 64 bits.
2. Funcionar sin internet.
3. Simular compuertas (AND, OR, NOT, NAND, NOR, XOR, XNOR) y flip-flops RS, JK, D y T, también cuando el latch se arma con compuertas sueltas.
4. Simular Arduino Uno, Mega y Nano, conectados al mismo circuito que las compuertas y los sensores.
   - Se carga un `.hex`, o se abre el `.ino` y se compila desde el programa si Arduino está instalado.
   - Se ve el monitor serie.
5. Simular sensores y actuadores, con controles para cambiar lo que miden mientras corre la simulación.
6. Guardar cada proyecto como archivo en el disco, abrirlo con doble clic y recuperar el trabajo si se corta la luz.
7. Verse como la maqueta, en tema oscuro y claro.
8. Estar en español.

## Qué queda afuera
- Desafíos, niveles, puntajes y pistas.
- Versión web.
- Diseño de PCB (para eso, KiCad).
- Abrir proyectos de Proteus.
- Mejoras al editor de código que ya trae SimulIDE.
- PIC a la vista en el panel. Quedan en "Más componentes".

## Qué lo haría fracasar
- Que se trabe en la netbook durante una clase.
- Que se pierda un proyecto.
- Que la parte visual cambie el resultado de una simulación.

## Caminos considerados
| Camino | A favor | En contra |
|---|---|---|
| **Adaptar SimulIDE (elegido)** | El motor y los micros ya existen | La interfaz tiene límites heredados |
| Hacerlo desde cero | Interfaz totalmente libre | Mucho más trabajo, menos chips, más errores |
| Dos programas separados | La parte lógica queda a medida | No se mezclan compuertas y micros |

## De qué partimos
Código de SimulIDE, revisión `238c167` (versión 2.1.0 en desarrollo). Ya trae:
- tema claro y oscuro;
- cables que cambian de color según 0 o 1;
- copia de respaldo automática;
- tabla de verdad y analizador lógico;
- los chips de las tres placas: ATmega328 (Uno y Nano) y ATmega2560 (Mega);
- sensores y actuadores (detalle en la etapa 5).

**Riesgo principal:** es una versión en desarrollo. El plan anterior era usar la 1.1.0 estable, pero ese repositorio público solo contiene la rama actual. Por eso se fija una revisión, y la etapa 1 decide si sirve. Si falla, se busca el código de la 1.1.0 antes de seguir.

**Faltante:** ese código no incluye las placas Arduino armadas ni la biblioteca de integrados 74xx. Ambas se pueden tomar de SimulIDE Community Edition (GPLv3, compatible), convirtiendo el formato si hace falta.

## Etapas
Cada etapa termina con algo que se puede instalar y probar.

### 1. Base confiable
- Compilar, empaquetar en `.deb` y probarlo en la netbook.
- Circuitos de prueba: cada compuerta con su tabla, cada flip-flop, latch RS con NAND, contador de 4 bits y un ATmega328 que hace parpadear un LED.
- **Se sigue solo si** todos dan el resultado correcto y el programa responde con fluidez en la netbook.

### 2. La cara nueva
- Colores, tipografía y cables encendidos, en los dos temas.
- Compuertas, flip-flops, pulsadores y LEDs redibujados en grande.
- Número 0 o 1 sobre los cables, para no depender solo del color. Se puede apagar.
- Panel de componentes por familias: entradas, compuertas, flip-flops, salidas y micros. El resto queda en "Más componentes".
- Los circuitos de la etapa 1 tienen que seguir dando lo mismo.

### 3. Herramientas para explicar
- Panel derecho con el componente elegido, su estado y su tabla de verdad, con la fila actual marcada.
- Tabla de verdad de todo el circuito.
- Diagrama de tiempos siempre visible abajo.
- Botón "Paso a paso": avanza un flanco de reloj por vez.

### 4. Arduino
- Placas Uno, Nano y Mega dibujadas como las reales, con sus pines nombrados.
- Cargar `.hex`, compilar `.ino` y monitor serie.
- Un proyecto de ejemplo por placa.

### 5. Sensores y proyectos
Cada sensor tiene un control sencillo sobre el componente (por ejemplo, una perilla de distancia) para moverlo durante la clase.

| Grupo | Ya están en SimulIDE | Hay que crearlos |
|---|---|---|
| Sensores | Distancia HC-SR04, temperatura y humedad DHT11 y DHT22, temperatura DS18B20, luz LDR, termistor, joystick, encoder, teclado matricial | Movimiento PIR, temperatura LM35, humedad de suelo, gas MQ-2, infrarrojo de obstáculos, sonido |
| Actuadores y pantallas | Servo, motor CC, motor paso a paso, relé, LCD 16x2, OLED, LED WS2812, matriz MAX72xx | |

- Los que hay que crear entregan una señal digital o analógica simple. Muestran el comportamiento para la clase, no las curvas exactas del fabricante.
- Tres proyectos de ejemplo: sensor de estacionamiento (HC-SR04), riego automático (humedad de suelo y relé) y alarma (PIR y parlante).

### 6. Integrados 74xx
- 7400, 7402, 7404, 7408, 7432, 7474, 7476, 7486, 7490 y 7447.

## Decisiones mías, a corregir si hace falta
- Nombre provisorio: "Simulador".
- Cambio de planes: se usa Windows 8.1 en vez de Linux. La versión de Linux se mantiene.
- Las animaciones se pueden apagar para ahorrar procesador.
- Licencia AGPL, la misma de SimulIDE: si se reparte el programa, hay que ofrecer también el código.
