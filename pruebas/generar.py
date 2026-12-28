#!/usr/bin/env python3
"""Genera los circuitos de prueba (.sim2) con su tabla de verdad esperada.

Cada circuito usa un "TestUnit" de SimulIDE: aplica todas las combinaciones de
entrada en orden binario (I0 cambia más rápido) y compara las salidas.
Los valores esperados se calculan acá, sin usar el simulador.
"""
import pathlib
import subprocess
import sys

AQUI = pathlib.Path(__file__).resolve().parent
SALIDA = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else AQUI / "circuitos"


class Circuito:
    def __init__(self, nombre, entradas, salidas, esperado, periodo_ns=1000):
        self.nombre, self.items, self.n = nombre, [], 0
        n = len(entradas)
        verdad = ",".join(f"{sum(v << i for i, v in enumerate(esperado(f))):x}" for f in range(2 ** n)) + ","
        pines = {f"out{i}": e for i, e in enumerate(entradas)} | {f"in{i}": s for i, s in enumerate(salidas)}
        self.poner("TestUnit", pines, Inputs=",".join(entradas), Outputs=",".join(salidas),
                   Truth=verdad, Period=f"{periodo_ns} ns")

    def poner(self, tipo, pines, id=None, **props):
        """Agrega un componente; cada pin se une a la red (túnel) con ese nombre."""
        self.n += 1
        uid = f"{id or tipo}-{self.n}"
        x, y = 0, self.n * 160
        p = "".join(f' {k}="{v}"' for k, v in props.items())
        self.items.append(f'<item itemtype="{tipo}" CircId="{uid}" Pos="{x},{y}"{p} />')
        for i, (pin, red) in enumerate(pines.items()):
            self.n += 1
            t = f"Tunnel-{self.n}"
            self.items.append(f'<item itemtype="Tunnel" CircId="{t}" Pos="200,{y + i * 16}" Name="{red}" />')
            self.n += 1
            self.items.append(f'<item itemtype="Connector" uid="Connector-{self.n}" startpinid="{uid}-{pin}" '
                              f'endpinid="{t}-pin" pointList="{x},{y},200,{y + i * 16}" />')

    def guardar(self):
        SALIDA.mkdir(parents=True, exist_ok=True)
        cab = '<circuit version="2.1.0-" rev="261018" stepSize="1000000" stepsPS="1000000" NLsteps="100000" reaStep="1000000" animate="1" >'
        (SALIDA / f"{self.nombre}.sim2").write_text("\n\n".join([cab, *self.items, "</circuit>\n"]), encoding="utf-8")


def bits(f, n):
    return [f >> i & 1 for i in range(n)]


def compuertas():
    funciones = {
        "and": ("And Gate", False, lambda b: all(b)), "nand": ("And Gate", True, lambda b: not all(b)),
        "or": ("Or Gate", False, lambda b: any(b)), "nor": ("Or Gate", True, lambda b: not any(b)),
        "xor": ("Xor Gate", False, lambda b: sum(b) % 2), "xnor": ("Xor Gate", True, lambda b: not sum(b) % 2),
        "not": ("Buffer", True, lambda b: not b[0]),
    }
    for nombre, (tipo, inv, f) in funciones.items():
        for n in ([1] if nombre == "not" else [2] if "x" in nombre else [2, 3, 4]):
            c = Circuito(f"compuerta-{nombre}-{n}", [f"I{i}" for i in range(n)], ["Q"], lambda k: [int(f(bits(k, n)))])
            props = {}
            if n > 2:
                props["Num_Inputs"] = n
            if inv:
                props["invertPins"] = "out"
            c.poner(tipo, {**{f"in{i}": f"I{i}" for i in range(n)}, "out": "Q"}, **props)
            c.guardar()


def secuencia(paso, n, q=0):
    """Recorre las filas en orden y devuelve Q y Q negado de cada una."""
    filas, previo = [], [0] * n
    for k in range(2 ** n):
        b = bits(k, n)
        q = paso(q, previo, b)
        filas.append([q, 1 - q])
        previo = b
    return filas.__getitem__


def flipflops():
    # I0 = reloj. Las primeras filas mantienen Reset activo, para partir de Q=0.
    def con_reloj(calculo, reset):
        def paso(q, antes, b):
            if reset(b):
                return 0
            return calculo(q, b) if b[0] and not antes[0] else q
        return paso

    jk = lambda j, k: con_reloj(lambda q, b: int((b[j] and not q) or (not b[k] and q)), lambda b: not (b[3] or b[4]))
    for nombre, j, k in (("a", 1, 2), ("b", 2, 1)):
        ent = ["CLK", "J" if j == 1 else "K", "K" if j == 1 else "J", "X", "Y"]
        c = Circuito(f"flipflop-jk-{nombre}", ent, ["Q", "QN"], secuencia(jk(j, k), 5))
        c.poner("Or Gate", {"in0": "X", "in1": "Y", "out": "RN"})
        c.poner("Buffer", {"in0": "GND", "out": "UNO"}, invertPins="out")
        c.poner("FlipFlopJK", {"in0": "J", "in1": "K", "in2": "UNO", "in3": "RN", "in4": "CLK", "out0": "Q", "out1": "QN"})
        c.poner("Ground", {"Gnd": "GND"})
        c.guardar()

    for tipo, calc in (("D", lambda q, b: b[1]), ("T", lambda q, b: q ^ b[1])):
        c = Circuito(f"flipflop-{tipo.lower()}", ["CLK", tipo, "X", "Y"], ["Q", "QN"],
                     secuencia(con_reloj(calc, lambda b: not (b[2] or b[3])), 4))
        c.poner("Or Gate", {"in0": "X", "in1": "Y", "out": "RN"})
        c.poner("Buffer", {"in0": "GND", "out": "UNO"}, invertPins="out")
        c.poner(f"FlipFlop{tipo}", {"in0": tipo, "in1": "UNO", "in2": "RN", "in3": "CLK", "out0": "Q", "out1": "QN"})
        c.poner("Ground", {"Gnd": "GND"})
        c.guardar()

    # RS: S y R activos en bajo. SN = fila par -> pulsos que ponen, mantienen y borran, sin el estado prohibido.
    # Filas (A,B): 00 borra, 01 mantiene 0, 10 pone, 11 mantiene 1, y se repite.
    rs = lambda q, antes, b: 0 if not b[0] and not b[1] else 1 if not b[0] and b[1] else q
    for nombre in ("flipflop-rs", "latch-rs-nand"):
        c = Circuito(nombre, ["A", "B", "C"], ["Q", "QN"], secuencia(rs, 3))
        c.poner("Buffer", {"in0": "B", "out": "BN"}, invertPins="out")
        c.poner("Or Gate", {"in0": "A", "in1": "BN", "out": "SN"})  # SN=0 solo con A=0, B=1
        c.poner("Or Gate", {"in0": "A", "in1": "B", "out": "RN"})   # RN=0 solo con A=0, B=0
        if nombre == "flipflop-rs":
            c.poner("FlipFlopRS", {"in0": "SN", "in1": "RN", "out0": "Q", "out1": "QN"}, Trigger="None")
        else:
            c.poner("And Gate", {"in0": "SN", "in1": "QN", "out": "Q"}, invertPins="out")
            c.poner("And Gate", {"in0": "RN", "in1": "Q", "out": "QN"}, invertPins="out")
        c.guardar()


def contador():
    # Cuatro flip-flops T en cascada. 32 filas con Reset, después 16 pulsos: 1..15 y vuelve a 0.
    def esperado(k):
        return bits((k - 32 + 1) // 2 % 16 if k >= 32 else 0, 4)
    c = Circuito("contador-4-bits", ["CLK", "A", "B", "C", "D", "RN"], ["Q0", "Q1", "Q2", "Q3"], esperado)
    c.poner("Ground", {"Gnd": "GND"})
    c.poner("Buffer", {"in0": "GND", "out": "UNO"}, invertPins="out")
    for i in range(4):
        c.poner("FlipFlopT", {"in0": "UNO", "in1": "UNO", "in2": "RN", "in3": f"QN{i - 1}" if i else "CLK",
                              "out0": f"Q{i}", "out1": f"QN{i}"})
    c.guardar()


def arduino():
    SALIDA.mkdir(parents=True, exist_ok=True)
    for fuente in ("parpadeo", "compuertas"):
        elf = SALIDA / f"{fuente}.elf"
        subprocess.run(["avr-gcc", "-mmcu=atmega328p", "-Os", "-o", elf, AQUI / f"firmware/{fuente}.c"], check=True)
        subprocess.run(["avr-objcopy", "-O", "ihex", "-R", ".eeprom", elf, SALIDA / f"{fuente}.hex"], check=True)
        elf.unlink()
    mcu = dict(id="mega328", Frequency="16 MHz")

    # Muestras cada 4 ms (4, 8, 12...); el LED cambia en 10, 20, 30 ms...
    c = Circuito("atmega328-parpadeo", ["A", "B", "C", "D"], ["LED"], lambda k: [(k + 1) * 4 // 10 % 2 if (k + 1) * 4 % 10 else ((k + 1) * 4 // 10 - 1) % 2], 4_000_000)
    c.poner("MCU", {"PORTB5": "LED"}, Program="parpadeo.hex", **mcu)
    c.guardar()

    c = Circuito("atmega328-compuertas", ["A", "B"], ["AND", "OR", "XOR"],
                 lambda k: [k & k >> 1 & 1, int(k > 0), (k ^ k >> 1) & 1], 1_000_000)
    c.poner("MCU", {"PORTD2": "A", "PORTD3": "B", "PORTB0": "AND", "PORTB1": "OR", "PORTB2": "XOR"},
            Program="compuertas.hex", **mcu)
    c.guardar()


if __name__ == "__main__":
    compuertas(); flipflops(); contador(); arduino()
    print(f"{len(list(SALIDA.glob('*.sim2')))} circuitos en {SALIDA}")
