# Simulador para clases

Simulador de circuitos en español para enseñar compuertas lógicas, flip-flops y proyectos con Arduino. Está pensado para Linux y para computadoras modestas. No necesita internet para funcionar.

Es una versión modificada de [SimulIDE](https://github.com/Arcachofo/SimulIDE-dev), de Santiago González y colaboradores.

![El simulador con el tema oscuro](docs/capturas/etapa-2-oscuro.png)

![El simulador con el tema claro](docs/capturas/etapa-2-claro.png)

## Estado

| Etapa | Contenido | Estado |
|---|---|---|
| 1 | Instalador, pruebas automáticas y guardado seguro | Hecha; falta probarla en la netbook |
| 2 | Interfaz nueva | Hecha; falta probarla en la netbook |
| 3 | Tabla de verdad, diagrama de tiempos y paso a paso | Pendiente |
| 4 | Placas Arduino Uno, Nano y Mega | Pendiente (el chip del Uno ya funciona) |
| 5 | Sensores y proyectos | Pendiente |
| 6 | Integrados 74xx | Pendiente |

El detalle está en [docs/diseno.md](docs/diseno.md).

## Compilar

En Linux Mint 22 o Ubuntu 24.04, instalá lo necesario:

```bash
sudo apt install build-essential qtbase5-dev qt5-qmake qttools5-dev-tools libqt5svg5-dev qtmultimedia5-dev libqt5serialport5-dev zlib1g-dev gcc-avr avr-libc
```

Compilá el programa:

```bash
cd build_XX && qmake SimulIDE_Build.pro && make -j2 && cd ..
```

Compilá los chips de Arduino:

```bash
JOBS=2 bash plugins/build_plugin.sh avr linux
```

Armá el instalador, que queda en la carpeta `paquete`:

```bash
empaquetar/crear-deb.sh
```

Con el instalador puesto, corré las pruebas:

```bash
pruebas/correr.sh /usr/bin/simulador
```

## Licencia

AGPL-3.0, la misma de SimulIDE: ver [COPYING](COPYING) y [copyright.txt](copyright.txt). Si compartís el programa, compartí también su código fuente. La tipografía Lexend tiene licencia SIL Open Font License 1.1: ver [resources/fonts/Lexend-OFL.txt](resources/fonts/Lexend-OFL.txt).
