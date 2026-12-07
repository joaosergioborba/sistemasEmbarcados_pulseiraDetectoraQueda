#!/usr/bin/env python3
"""Confere se os pinos definidos em firmware/include/config.h correspondem à netlist
(hardware/schematic/netlist.py). Sai com código 1 em caso de divergência.

Uso: python3 tools/check_pinout.py
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "hardware" / "schematic"))
from netlist import FIRMWARE_PIN_NETS, esp32_gpio_of_net, validate  # noqa: E402

cfg = (ROOT / "firmware" / "include" / "config.h").read_text(encoding="utf-8")
erros = validate()
for macro, net in FIRMWARE_PIN_NETS.items():
    m = re.search(rf"#define\s+{macro}\s+(\d+)", cfg)
    if not m:
        erros.append(f"{macro} não encontrado em config.h")
        continue
    fw, hw = int(m.group(1)), esp32_gpio_of_net(net)
    status = "OK " if fw == hw else "ERRO"
    print(f"[{status}] {macro:16s} firmware=GPIO{fw:<3d} netlist({net})=GPIO{hw}")
    if fw != hw:
        erros.append(f"{macro}: firmware GPIO{fw} != netlist GPIO{hw}")
# Confere também os pinos citados no documento de pinagem
pin_md = (ROOT / "hardware" / "pinout.md").read_text(encoding="utf-8")
for macro, net in FIRMWARE_PIN_NETS.items():
    if f"GPIO{esp32_gpio_of_net(net)}" not in pin_md:
        erros.append(f"GPIO de {macro} ausente em hardware/pinout.md")
if erros:
    print("\n".join("ERRO: " + e for e in erros))
    sys.exit(1)
print("Pinagem consistente entre config.h, netlist e pinout.md.")
