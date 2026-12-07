#!/usr/bin/env python3
"""Desenha o esquemático do detector de quedas a partir da netlist (netlist.py).

Estilo: blocos funcionais ligados por RÓTULOS DE REDE (nomes iguais = mesmo nó),
como nas folhas hierárquicas de ferramentas EDA. Os nomes de rede e os valores
vêm de netlist.py, de modo que desenho, netlist e firmware permanecem coerentes.

Saídas: hardware/schematic/schematic.svg e schematic.png
Requer: pip install schemdraw matplotlib
"""
from __future__ import annotations

from pathlib import Path

import schemdraw
import schemdraw.elements as elm

from netlist import NETS, PARTS, validate

HERE = Path(__file__).resolve().parent
schemdraw.use("matplotlib")

LBL = 9  # tamanho da fonte dos rótulos de rede


def val(ref: str) -> str:
    return PARTS[ref][1]


def net_of(refpin: str) -> str:
    for net, pins in NETS.items():
        if refpin in pins:
            return net
    raise KeyError(refpin)


def stub(d, anchor, direction: str, net: str, length: float = 1.0):
    """Linha curta a partir de um pino terminando em rótulo de rede."""
    line = getattr(elm.Line().at(anchor), direction)(length)
    d.add(line)
    loc = {"left": "left", "right": "right", "up": "top", "down": "bottom"}[direction]
    d.add(elm.Dot().at(line.end).label(net, loc=loc, fontsize=LBL, color="#1f4e9a"))


def title(d, xy, text):
    d.add(elm.Label().at(xy).label(text, fontsize=12, halign="left", color="#7a1f1f"))


def draw() -> schemdraw.Drawing:
    d = schemdraw.Drawing(show=False)
    d.config(fontsize=9, unit=2.0, lw=1.1)

    # ------------------------------------------------------------------ Bloco A: Alimentação
    ox, oy = 0, 0
    title(d, (ox, oy + 3.2), "A) Alimentação: carregador TP4056 (com proteção) → chave → LDO 3,3 V")
    tp = elm.Ic(
        pins=[
            elm.IcPin(name="IN+", side="L", anchorname="INP"),
            elm.IcPin(name="IN-", side="L", anchorname="INN"),
            elm.IcPin(name="B+", side="R", anchorname="BP"),
            elm.IcPin(name="B-", side="R", anchorname="BN"),
            elm.IcPin(name="OUT+", side="B", anchorname="OUTP"),
            elm.IcPin(name="OUT-", side="B", anchorname="OUTN"),
        ],
        size=(4.6, 2.4), pinspacing=1.0, edgepadH=0.6,
        label="U3\nTP4056+DW01A\nUSB-C (carga)",
    ).at((ox + 1.5, oy)).theta(0)
    d.add(tp)
    d.add(elm.Label().at((ox - 0.6, oy + 1.2)).label("USB-C 5 V\n(no próprio\nmódulo)", fontsize=8))
    # Bateria
    d.add(elm.Line().at(tp.BP).right(1.2))
    bat = elm.Battery().down().label(f"BT1\n{val('BT1')}", loc="bottom", fontsize=8).reverse()
    d.add(bat)
    d.add(elm.Line().left(1.2 - 0.0).at(bat.end).to((tp.BN[0], bat.end[1])))
    d.add(elm.Line().at((tp.BN[0], bat.end[1])).to(tp.BN))
    # OUT- = GND da carga
    d.add(elm.Line().at(tp.OUTN).down(0.6))
    d.add(elm.Ground())
    # OUT+ -> chave -> VBAT_SW
    d.add(elm.Line().at(tp.OUTP).down(0.8))
    d.add(elm.Line().left(1.0))
    sw = elm.Switch().down().label("SW1\nliga/desliga", loc="left", fontsize=8)
    d.add(sw)
    d.add(elm.Dot().at(sw.end).label("VBAT_SW", loc="bottom", fontsize=LBL, color="#1f4e9a"))

    # LDO
    lx, ly = ox + 10.0, oy + 0.4
    ldo = elm.Ic(
        pins=[
            elm.IcPin(name="VIN", side="L", anchorname="VIN"),
            elm.IcPin(name="VOUT", side="R", anchorname="VOUT"),
            elm.IcPin(name="GND", side="B", anchorname="GND"),
        ],
        size=(5.0, 2.0), label="U4\n\nHT7833",
    ).at((lx, ly)).theta(0)
    d.add(ldo)
    d.add(elm.Line().at(ldo.VIN).left(1.5))
    vin_node = d.here
    d.add(elm.Dot().label("VBAT_SW", loc="left", fontsize=LBL, color="#1f4e9a"))
    d.add(elm.Capacitor().at((ldo.VIN[0] - 0.8, ldo.VIN[1])).down(1.6).label(f"C1\n{val('C1')}", loc="bottom", fontsize=8))
    d.add(elm.Ground())
    d.add(elm.Line().at(ldo.GND).down(0.5))
    d.add(elm.Ground())
    d.add(elm.Line().at(ldo.VOUT).right(1.5))
    d.add(elm.Dot().label("+3V3", loc="right", fontsize=LBL, color="#1f4e9a"))
    d.add(elm.Capacitor().at((ldo.VOUT[0] + 0.8, ldo.VOUT[1])).down(1.6).label(f"C2\n{val('C2')}", loc="bottom", fontsize=8))
    d.add(elm.Ground())
    _ = vin_node

    # ------------------------------------------------------------------ Bloco B: ESP32
    ex, ey = 0.5, -13.0
    title(d, (ex - 0.5, ey + 7.6), "B) Microcontrolador U1 — ESP32 DevKit V1 (30 pinos)")
    left_pins = ["3V3", "GND", "GPIO21", "GPIO22", "GPIO34"]
    right_pins = ["GPIO25", "GPIO23", "GPIO26", "GPIO27", "GPIO32", "GPIO33"]
    pins = [elm.IcPin(name=p, side="L", anchorname="P" + p) for p in left_pins]
    pins += [elm.IcPin(name=p, side="R", anchorname="P" + p) for p in right_pins]
    pins.append(elm.IcPin(name="VIN (NC)", side="B", anchorname="PVIN"))
    esp = elm.Ic(pins=pins, size=(5.5, 6.5), pinspacing=1.0, label="U1\nESP32\nDevKit").at((ex + 2.5, ey)).theta(0)
    d.add(esp)
    for p in left_pins:
        stub(d, getattr(esp, "P" + p), "left", net_of(f"U1.{p}"), 1.4)
    for p in right_pins:
        stub(d, getattr(esp, "P" + p), "right", net_of(f"U1.{p}"), 1.4)
    d.add(elm.Line().at(esp.PVIN).down(0.4))
    d.add(elm.Label().at((esp.PVIN[0], esp.PVIN[1] - 0.9)).label("× não conectar (ver 05-hardware §5.4)", fontsize=7))

    # ------------------------------------------------------------------ Bloco C: MPU6050
    mx, my = 13.0, -12.0
    title(d, (mx - 1.5, my + 6.6), "C) IMU U2 — GY-521 (MPU6050), endereço 0x68")
    mpu = elm.Ic(
        pins=[
            elm.IcPin(name="VCC", side="L", anchorname="VCC"),
            elm.IcPin(name="GND", side="L", anchorname="GND"),
            elm.IcPin(name="SCL", side="L", anchorname="SCL"),
            elm.IcPin(name="SDA", side="L", anchorname="SDA"),
            elm.IcPin(name="AD0", side="L", anchorname="AD0"),
            elm.IcPin(name="XDA (NC)", side="R", anchorname="XDA"),
            elm.IcPin(name="XCL (NC)", side="R", anchorname="XCL"),
            elm.IcPin(name="INT (NC)", side="R", anchorname="INT"),
        ],
        size=(5.6, 5.0), pinspacing=0.9, label="U2\nGY-521\n(pull-ups I2C\n4,7k no módulo)",
    ).at((mx + 2.5, my)).theta(0)
    d.add(mpu)
    for p in ["VCC", "GND", "SCL", "SDA", "AD0"]:
        stub(d, getattr(mpu, p), "left", net_of(f"U2.{p}"), 1.4)
    d.add(elm.Dot().at((mx + 10.0, my + 4.0)).label("+3V3", loc="top", fontsize=LBL, color="#1f4e9a"))
    d.add(elm.Capacitor().down(1.4).label(f"C4 {val('C4')}\n(junto ao U2)", loc="bottom", fontsize=7))
    d.add(elm.Ground())

    # ------------------------------------------------------------------ Bloco D: divisor da bateria
    dx, dy = 0.0, -17.5
    title(d, (dx - 0.5, dy + 1.4), "D) Medição da bateria (ADC1_CH6)")
    d.add(elm.Dot().at((dx + 1, dy + 0.6)).label("VBAT_SW", loc="top", fontsize=LBL, color="#1f4e9a"))
    d.add(elm.Resistor().down().label(f"R1 {val('R1')}", loc="bottom", fontsize=8))
    tap = d.here
    d.add(elm.Resistor().down().label(f"R2 {val('R2')}", loc="bottom", fontsize=8))
    d.add(elm.Ground())
    d.add(elm.Line().at(tap).right(1.5))
    node = d.here
    d.add(elm.Capacitor().down().label(f"C3 {val('C3')}", loc="bottom", fontsize=8))
    d.add(elm.Ground())
    d.add(elm.Line().at(node).right(1.0))
    d.add(elm.Dot().label("VBAT_SENSE\n(GPIO34)", loc="right", fontsize=LBL, color="#1f4e9a"))

    # ------------------------------------------------------------------ Bloco E: LEDs
    lx0, ly0 = 7.5, -17.5
    title(d, (lx0 - 0.5, ly0 + 1.4), "E) LEDs indicadores")
    for i, (ref_r, ref_d, net, color) in enumerate([("R3", "D1", "LED_R_CTRL", "vermelho"), ("R4", "D2", "LED_G_CTRL", "verde")]):
        x = lx0 + 1 + i * 3.2
        d.add(elm.Dot().at((x, ly0 + 0.6)).label(net, loc="top", fontsize=LBL, color="#1f4e9a"))
        d.add(elm.Resistor().down().label(f"{ref_r}\n{val(ref_r)}", loc="bottom", fontsize=8))
        d.add(elm.LED().down().label(f"{ref_d}\n{color}", loc="bottom", fontsize=8))
        d.add(elm.Ground())

    # ------------------------------------------------------------------ Bloco F: drivers NPN
    def driver(x0, y0, ctrl, rb, rpd, q, diode, load_ref, load_kind, load_lbl):
        # Topo: VBAT_SW -> carga -> nó do coletor; diodo em antiparalelo com a carga
        top = (x0 + 4.0, y0 + 4.0)
        d.add(elm.Dot().at(top).label("VBAT_SW", loc="top", fontsize=LBL, color="#1f4e9a"))
        if load_kind == "motor":
            load = elm.Motor().at(top).down(2.2)
        else:
            load = elm.RBox().at(top).down(2.2)
        d.add(load.label(f"{load_ref}\n{load_lbl}", loc="bottom", fontsize=8))
        col = load.end
        d.add(elm.Line().at(top).left(1.6))
        dio = elm.Diode().down(2.2).reverse().label(f"{diode}\n1N4148", loc="top", fontsize=8)
        d.add(dio)
        d.add(elm.Line().at(dio.end).to(col))
        d.add(elm.Dot().at(col))
        tr = elm.BjtNpn(circle=True).anchor("collector").at(col).label(f"{q}\nBC337", loc="right", fontsize=8)
        d.add(tr)
        d.add(elm.Line().at(tr.emitter).down(0.4))
        d.add(elm.Ground())
        # Base: resistor série vindo do GPIO + pull-down
        d.add(elm.Line().at(tr.base).left(0.6))
        base = d.here
        d.add(elm.Dot())
        d.add(elm.Resistor().left().label(f"{rb} {val(rb)}", loc="top", fontsize=8))
        d.add(elm.Dot().label(ctrl, loc="left", fontsize=LBL, color="#1f4e9a"))
        d.add(elm.Resistor().at(base).down().label(f"{rpd}\n{val(rpd)}", loc="bottom", fontsize=8))
        d.add(elm.Ground())

    fx, fy = 0.5, -26.5
    title(d, (fx - 0.5, fy + 4.8), "F) Drivers do buzzer e do vibracall (NPN + diodo de roda livre)")
    driver(fx + 1.0, fy, "BUZZER_CTRL", "R5", "R6", "Q1", "D3", "BZ1", "buzzer", "buzzer ativo")
    driver(fx + 9.5, fy, "VIB_CTRL", "R7", "R8", "Q2", "D4", "M1", "motor", "vibracall 3 V")

    # ------------------------------------------------------------------ Bloco G: botões
    gx, gy = 0.5, -32.5
    title(d, (gx - 0.5, gy + 1.4), "G) Botões (pull-up interno do ESP32, ativo em nível baixo)")
    for i, (net, ref, name) in enumerate([("BTN_CANCEL", "SW2", "CANCELAR\n(Estou bem)"), ("BTN_SOS", "SW3", "SOS")]):
        x = gx + 1 + i * 6
        d.add(elm.Dot().at((x, gy + 0.6)).label(net, loc="top", fontsize=LBL, color="#1f4e9a"))
        d.add(elm.Button().down().label(f"{ref}\n{name}", loc="bottom", fontsize=8))
        d.add(elm.Ground())

    d.add(elm.Label().at((gx + 12.5, gy + 0.3)).label(
        "Notas:\n• Rótulos de rede iguais indicam o mesmo nó.\n"
        "• GND = OUT- do TP4056 (terra chaveado pela proteção).\n"
        "• Valores e redes gerados de hardware/schematic/netlist.py.",
        fontsize=8, halign="left"))
    return d


if __name__ == "__main__":
    errs = validate()
    if errs:
        raise SystemExit("Netlist inválida: " + "; ".join(errs))
    drawing = draw()
    drawing.save(str(HERE / "schematic.svg"))
    drawing.save(str(HERE / "schematic.png"), dpi=130)
    print("Esquemático salvo em", HERE / "schematic.svg", "e .png")
