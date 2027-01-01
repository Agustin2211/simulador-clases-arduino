#!/usr/bin/env python3
"""Prueba las herramientas para explicar: tabla de todo el circuito, paso a paso y diagrama de tiempos.

Uso: pruebas/explicar.py programa carpeta
Arma circuitos como los haría un alumno (llaves, relojes y luces) y compara contra valores calculados acá.
"""
import json
import pathlib
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import generar

PROG, SALIDA = sys.argv[1], pathlib.Path(sys.argv[2])
generar.SALIDA = SALIDA


class Circuito(generar.Circuito):
    def __init__(self, nombre):
        self.nombre, self.items, self.n = nombre, [], 0

    def llave(self, red, **p):
        self.poner("Fixed Voltage", {"outnod": red}, Show_id="true", label=red, Voltage="5 V", **p)

    def reloj(self, red, hz=1):
        self.poner("Clock", {"outnod": red}, Show_id="true", label=red, Voltage="5 V", Freq=f"{hz} Hz", Always_On="true")

    def luz(self, red):
        self.poner("Led", {"lPin": red}, Show_id="true", label="Luz " + red, Color="Red", Grounded="true", Resistance="100 Ω")

    def compuerta(self, tipo, ent, sal, inv=False):
        p = {"invertPins": "out"} if inv else {}
        self.poner(tipo, {**{f"in{i}": e for i, e in enumerate(ent)}, "out": sal}, **p)

    def uno(self, red):
        self.poner("Ground", {"Gnd": "GND"})
        self.compuerta("Buffer", ["GND"], red, True)


def correr(c, pasos=0):
    c.guardar()
    r = subprocess.run([PROG, "-explicar", str(SALIDA / f"{c.nombre}.sim2"), str(pasos)], capture_output=True, text=True,
                       encoding="utf-8", timeout=100)
    datos = [json.loads(l[1:]) for l in r.stdout.splitlines() if l.startswith("@")]
    assert r.returncode == 0 and datos, f"no corrió (código {r.returncode})\n{r.stderr[-800:]}"
    assert datos[0]["intacto"], "calcular la tabla modificó el circuito"
    return datos[0], [d for d in datos if "paso" in d], {d["historia"]: d["marcas"] for d in datos if "historia" in d}


def sumador():
    c = Circuito("sumador")
    for e in "ABC":
        c.llave(e, Out="true" if e == "B" else "false")
    c.compuerta("Xor Gate", "AB", "X"); c.compuerta("Xor Gate", "XC", "S")
    c.compuerta("And Gate", "AB", "M"); c.compuerta("And Gate", "XC", "N"); c.compuerta("Or Gate", "MN", "Lleva")
    c.luz("S"); c.luz("Lleva")
    t, _, _ = correr(c)
    assert t["entradas"] == ["A", "B", "C"] and t["salidas"] == ["Luz S", "Luz Lleva"], t
    assert t["tabla"] == [f"{bin(k).count('1') % 2}{bin(k).count('1') // 2}" for k in range(8)], t


def pulsador():
    c = Circuito("pulsador")
    c.poner("Push", {"pinP0": "V", "switch0pinN": "P"}, Show_id="true", label="Boton")
    c.poner("Rail", {"outnod": "V"}, Voltage="5 V")
    c.poner("Resistor", {"lPin": "P", "rPin": "GND"}, Resistance="10 kΩ")
    c.poner("Ground", {"Gnd": "GND"})
    c.compuerta("Buffer", ["P"], "Q", True)
    c.luz("Q")
    t, _, _ = correr(c)
    assert t["tabla"] == ["1", "0"], t


def sin_luces():
    c = Circuito("sin-luces")
    c.llave("A"); c.llave("B"); c.compuerta("And Gate", "AB", "Q", True)
    t, _, _ = correr(c)
    assert t["salidas"] == ["NAND"] and t["tabla"] == ["1", "1", "1", "0"], t


def latch():
    c = Circuito("latch")
    c.llave("S"); c.llave("R")
    c.compuerta("And Gate", ["S", "QN"], "Q", True); c.compuerta("And Gate", ["R", "Q"], "QN", True)
    c.luz("Q")
    t, _, _ = correr(c)
    assert not t["tabla"] and "memoria" in t["motivo"], t


def oscilador():
    c = Circuito("oscilador")
    c.llave("E"); c.compuerta("And Gate", ["E", "Q"], "Q", True); c.luz("Q")
    t, _, _ = correr(c)
    assert not t["tabla"] and "no se quedan quietas" in t["motivo"], t


def demasiadas():
    c = Circuito("demasiadas")
    for i in range(7):
        c.llave(f"E{i}"); c.luz(f"E{i}")
    t, _, _ = correr(c)
    assert not t["tabla"] and "128" in t["motivo"], t


def contador(hz):
    """Dos flip-flops JK en modo invertir: cuentan flancos de subida del reloj."""
    c = Circuito(f"contador-{hz}hz")
    c.reloj("CLK", hz); c.uno("UNO")
    c.poner("FlipFlopJK", {"in0": "UNO", "in1": "UNO", "in4": "CLK", "out0": "Q0", "out1": "N0"}, UseRS="false", label="F0")
    c.poner("FlipFlopJK", {"in0": "UNO", "in1": "UNO", "in4": "N0", "out0": "Q1", "out1": "N1"}, UseRS="false", label="F1")
    c.luz("Q0"); c.luz("Q1")
    t, pasos, hist = correr(c, 12)
    assert "memoria" in t["motivo"], t
    medio = 1e12 / hz / 2
    previo = None
    for p in pasos:
        n, s = p["paso"], p["senales"]
        assert s["CLK"] == n % 2, f"el paso {n} no es un flanco: {p}"
        assert n * medio < p["t"] <= n * medio * 1.0001 + min(250e9, medio / 4), f"tiempo {p}"
        cuenta = s["Luz Q0"] + 2 * s["Luz Q1"]
        if previo is not None:
            assert cuenta == (previo + (n % 2)) % 4, f"cuenta {previo} -> {cuenta} en {p}"
        assert p["filas"]["F0"] == -2, p      # J=K=1: invierte
        previo = cuenta
    flancos = [m for m in hist["CLK"] if m[0] > 10]
    assert len(flancos) == 12, hist["CLK"]
    for i, (t_, v) in enumerate(flancos, 1):
        assert abs(t_ - i * medio) < 1e5 and v == i % 2, flancos


def datos():
    """D recibe el reloj dividido: la fila marcada tiene que anticipar lo que hace en el flanco siguiente."""
    c = Circuito("prediccion")
    c.reloj("CLK", 1000)
    c.poner("FlipFlopD", {"in0": "N0", "in3": "CLK", "out0": "Q0", "out1": "N0"}, UseRS="false", label="D")
    c.poner("FlipFlopT", {"in0": "Q0", "in3": "CLK", "out0": "Q1"}, UseRS="false", label="T")
    c.poner("FlipFlopJK", {"in0": "Q1", "in1": "Q0", "in4": "CLK", "out0": "Q2"}, UseRS="false", label="JK")
    c.poner("FlipFlopRS", {"in0": "Q1", "in1": "N1", "out0": "Q3"}, Trigger="None", invertPins=" ", label="RS")
    c.compuerta("Buffer", ["Q1"], "N1", True)
    for i in range(4):
        c.luz(f"Q{i}")
    _, pasos, _ = correr(c, 40)
    for a, b in zip(pasos, pasos[1:]):
        for i, ff in enumerate(["D", "T", "JK"]):
            q, fila = a["senales"][f"Luz Q{i}"], a["filas"][ff]
            sube = b["senales"]["CLK"]
            espera = {0: 0, 1: 1, -1: q, -2: 1 - q}[fila] if sube else q
            assert b["senales"][f"Luz Q{i}"] == espera, f"{ff}: {a} -> {b}"
        assert b["filas"]["RS"] == b["senales"]["Luz Q3"], b


def sin_reloj():
    c = Circuito("sin-reloj")
    c.llave("A", Out="true"); c.luz("A")
    _, pasos, _ = correr(c, 3)
    assert [p["senales"]["Luz A"] for p in pasos] == [1, 1, 1], pasos
    assert [round(p["t"] / 1e9) for p in pasos] == [250, 500, 750], pasos


CASOS = {"sumador": sumador, "pulsador": pulsador, "sin luces": sin_luces, "latch": latch, "oscilador": oscilador,
         "demasiadas entradas": demasiadas, "contador 1 Hz": lambda: contador(1), "contador 1 kHz": lambda: contador(1000),
         "contador 1 MHz": lambda: contador(1_000_000), "filas marcadas": datos, "sin reloj": sin_reloj}


def probar(caso):
    try:
        CASOS[caso]()
        return None
    except Exception as e:
        return f"  {caso}: {e}"


with ThreadPoolExecutor(3) as grupo:
    fallas = [f for f in grupo.map(probar, CASOS) if f]
print("\n".join(fallas) or f"BIEN: {len(CASOS)} pruebas de las herramientas para explicar.")
sys.exit(bool(fallas))
