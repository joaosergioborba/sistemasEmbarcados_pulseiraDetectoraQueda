#!/usr/bin/env python3
"""Netlist do detector de quedas — FONTE ÚNICA DE VERDADE do hardware.

A partir deste arquivo são gerados:
  * hardware/schematic/netlist.txt   — netlist textual (rede → pinos)
  * hardware/schematic/netlist.csv   — mesma informação em CSV
  * hardware/schematic/pinout_table.md — tabela pino a pino (incluída em hardware/pinout.md)
e ele é usado por:
  * hardware/schematic/draw_schematic.py — desenho do esquemático (SVG/PNG)
  * tools/check_pinout.py — confere se os pinos do firmware (config.h) batem com a netlist

Uso: python3 hardware/schematic/netlist.py   (regera os arquivos de saída)
"""
from __future__ import annotations

import csv
from collections import defaultdict
from pathlib import Path

HERE = Path(__file__).resolve().parent

# ---------------------------------------------------------------------------
# Componentes: referência -> (descrição, valor/modelo)
# ---------------------------------------------------------------------------
PARTS: dict[str, tuple[str, str]] = {
    "U1": ("Microcontrolador", "ESP32 DevKit V1 30 pinos"),
    "U2": ("IMU acelerômetro/giroscópio", "GY-521 (MPU6050)"),
    "U3": ("Carregador LiPo com proteção", "Módulo TP4056 + DW01A + FS8205A (USB-C)"),
    "U4": ("Regulador LDO 3,3 V", "HT7833 (ou ME6211C33)"),
    "BT1": ("Bateria", "LiPo 3,7 V 1000 mAh"),
    "SW1": ("Chave liga/desliga", "SS12D00"),
    "SW2": ("Botão CANCELAR (Estou bem)", "Táctil 12x12"),
    "SW3": ("Botão SOS", "Táctil 12x12"),
    "R1": ("Divisor bateria (alto)", "100k"),
    "R2": ("Divisor bateria (baixo)", "100k"),
    "R3": ("Resistor LED vermelho", "220R"),
    "R4": ("Resistor LED verde", "220R"),
    "R5": ("Base Q1 (buzzer)", "1k"),
    "R6": ("Pull-down base Q1", "10k"),
    "R7": ("Base Q2 (vibracall)", "680R"),
    "R8": ("Pull-down base Q2", "10k"),
    "C1": ("Entrada LDO", "10uF"),
    "C2": ("Saída LDO", "10uF"),
    "C3": ("Filtro ADC bateria", "100nF"),
    "C4": ("Desacoplamento MPU6050", "100nF"),
    "D1": ("LED vermelho", "5 mm vermelho"),
    "D2": ("LED verde", "5 mm verde"),
    "D3": ("Roda livre buzzer", "1N4148"),
    "D4": ("Roda livre vibracall", "1N4148"),
    "Q1": ("Driver buzzer", "BC337-25 (NPN)"),
    "Q2": ("Driver vibracall", "BC337-25 (NPN)"),
    "BZ1": ("Buzzer ativo", "3-5 V"),
    "M1": ("Motor de vibração", "Moeda 10 mm 3 V"),
}

# ---------------------------------------------------------------------------
# Redes: nome -> lista de "REF.PINO"
# ---------------------------------------------------------------------------
NETS: dict[str, list[str]] = {
    # Alimentação
    "BAT_P": ["BT1.+", "U3.B+"],
    "BAT_N": ["BT1.-", "U3.B-"],
    "VBAT_OUT": ["U3.OUT+", "SW1.COM"],
    "VBAT_SW": ["SW1.NO", "U4.VIN", "C1.1", "R1.1", "BZ1.+", "D3.K", "M1.+", "D4.K"],
    "+3V3": ["U4.VOUT", "C2.1", "U1.3V3", "U2.VCC", "C4.1"],
    # OUT- do TP4056 é o terra da carga (chaveado pelo FS8205A da proteção)
    "GND": [
        "U3.OUT-", "U4.GND", "C1.2", "C2.2", "C3.2", "C4.2", "U1.GND", "U2.GND", "U2.AD0",
        "R2.2", "D1.K", "D2.K", "Q1.E", "Q2.E", "R6.2", "R8.2", "SW2.2", "SW3.2",
    ],
    # I2C
    "I2C_SDA": ["U1.GPIO21", "U2.SDA"],
    "I2C_SCL": ["U1.GPIO22", "U2.SCL"],
    # Bateria (ADC1_CH6)
    "VBAT_SENSE": ["R1.2", "R2.1", "C3.1", "U1.GPIO34"],
    # LEDs
    "LED_R_CTRL": ["U1.GPIO26", "R3.1"],
    "LED_R_A": ["R3.2", "D1.A"],
    "LED_G_CTRL": ["U1.GPIO27", "R4.1"],
    "LED_G_A": ["R4.2", "D2.A"],
    # Buzzer
    "BUZZER_CTRL": ["U1.GPIO25", "R5.1"],
    "Q1_BASE": ["R5.2", "R6.1", "Q1.B"],
    "BZ_N": ["BZ1.-", "Q1.C", "D3.A"],
    # Vibracall
    "VIB_CTRL": ["U1.GPIO23", "R7.1"],
    "Q2_BASE": ["R7.2", "R8.1", "Q2.B"],
    "VIB_N": ["M1.-", "Q2.C", "D4.A"],
    # Botões (pull-up interno do ESP32)
    "BTN_CANCEL": ["U1.GPIO32", "SW2.1"],
    "BTN_SOS": ["U1.GPIO33", "SW3.1"],
}

# Pinos intencionalmente desconectados (documentação)
NO_CONNECT = ["U1.VIN", "U2.XDA", "U2.XCL", "U2.INT", "U3.IN+", "U3.IN-"]

# Mapeamento macro do firmware (config.h) -> rede. Usado por tools/check_pinout.py.
FIRMWARE_PIN_NETS = {
    "PIN_I2C_SDA": "I2C_SDA",
    "PIN_I2C_SCL": "I2C_SCL",
    "PIN_BUZZER": "BUZZER_CTRL",
    "PIN_LED_RED": "LED_R_CTRL",
    "PIN_LED_GREEN": "LED_G_CTRL",
    "PIN_VIBRATION": "VIB_CTRL",
    "PIN_BTN_CANCEL": "BTN_CANCEL",
    "PIN_BTN_SOS": "BTN_SOS",
    "PIN_BATTERY_ADC": "VBAT_SENSE",
}

# Descrição funcional dos GPIOs (para a tabela de pinagem)
GPIO_FUNCTION = {
    "I2C_SDA": ("I2C SDA do MPU6050", "Pull-up 4,7 kΩ já presente no GY-521"),
    "I2C_SCL": ("I2C SCL do MPU6050", "Pull-up 4,7 kΩ já presente no GY-521; 400 kHz"),
    "BUZZER_CTRL": ("Buzzer (via Q1 BC337)", "Saída; nível alto = buzzer ligado"),
    "LED_R_CTRL": ("LED vermelho (via 220 Ω)", "Saída; ≈ 5,9 mA"),
    "LED_G_CTRL": ("LED verde (via 220 Ω)", "Saída; ≈ 5,0 mA"),
    "VIB_CTRL": ("Vibracall (via Q2 BC337)", "Saída; nível alto = motor ligado"),
    "BTN_CANCEL": ("Botão CANCELAR / Estou bem", "INPUT_PULLUP; pressionado = nível baixo"),
    "BTN_SOS": ("Botão SOS", "INPUT_PULLUP; pressionado = nível baixo"),
    "VBAT_SENSE": ("ADC tensão da bateria (ADC1_CH6)", "Entrada analógica; VBAT/2; atenuação 11 dB"),
}


def pins_by_ref() -> dict[str, dict[str, str]]:
    """Retorna {ref: {pino: rede}}."""
    out: dict[str, dict[str, str]] = defaultdict(dict)
    for net, pins in NETS.items():
        for p in pins:
            ref, pin = p.split(".", 1)
            if pin in out[ref]:
                raise ValueError(f"Pino {p} aparece em duas redes ({out[ref][pin]} e {net})")
            out[ref][pin] = net
    return out


def validate() -> list[str]:
    """Verificações básicas de consistência (regras elétricas simples)."""
    errors = []
    refs_used = {p.split(".")[0] for pins in NETS.values() for p in pins}
    for ref in PARTS:
        if ref not in refs_used:
            errors.append(f"Componente {ref} sem conexões")
    for ref in refs_used:
        if ref not in PARTS:
            errors.append(f"Referência {ref} usada nas redes mas não declarada em PARTS")
    for net, pins in NETS.items():
        if len(pins) < 2:
            errors.append(f"Rede {net} tem apenas um pino")
    try:
        pins_by_ref()
    except ValueError as e:
        errors.append(str(e))
    return errors


def esp32_gpio_of_net(net: str) -> int | None:
    for p in NETS[net]:
        ref, pin = p.split(".", 1)
        if ref == "U1" and pin.startswith("GPIO"):
            return int(pin[4:])
    return None


def write_outputs() -> None:
    # Netlist textual
    lines = ["# Netlist gerada por hardware/schematic/netlist.py — NÃO EDITAR À MÃO", ""]
    lines.append("## Componentes")
    for ref, (desc, val) in PARTS.items():
        lines.append(f"{ref:4s} {val:45s} {desc}")
    lines.append("")
    lines.append("## Redes")
    for net, pins in NETS.items():
        lines.append(f"{net:12s}: {' '.join(pins)}")
    lines.append("")
    lines.append("## Não conectados")
    lines.append(" ".join(NO_CONNECT))
    (HERE / "netlist.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")

    with (HERE / "netlist.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["rede", "referencia", "pino", "componente"])
        for net, pins in NETS.items():
            for p in pins:
                ref, pin = p.split(".", 1)
                w.writerow([net, ref, pin, PARTS[ref][1]])

    # Tabela pino a pino do ESP32 + demais ligações
    md = ["<!-- Gerado por hardware/schematic/netlist.py — NÃO EDITAR À MÃO -->", ""]
    md.append("| GPIO | Macro em `config.h` | Rede | Função | Ligado a | Observação |")
    md.append("|---|---|---|---|---|---|")
    for macro, net in FIRMWARE_PIN_NETS.items():
        gpio = esp32_gpio_of_net(net)
        others = [p for p in NETS[net] if not p.startswith("U1.")]
        func, obs = GPIO_FUNCTION[net]
        md.append(f"| GPIO{gpio} | `{macro}` | {net} | {func} | {', '.join(others)} | {obs} |")
    md.append("")
    md.append("| Rede | Pinos conectados |")
    md.append("|---|---|")
    for net, pins in NETS.items():
        md.append(f"| {net} | {', '.join(pins)} |")
    (HERE / "pinout_table.md").write_text("\n".join(md) + "\n", encoding="utf-8")


if __name__ == "__main__":
    errs = validate()
    if errs:
        for e in errs:
            print("ERRO:", e)
        raise SystemExit(1)
    write_outputs()
    print(f"OK: {len(PARTS)} componentes, {len(NETS)} redes. Arquivos gerados em {HERE}")
