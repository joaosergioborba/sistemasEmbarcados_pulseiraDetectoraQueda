#!/usr/bin/env python3
"""Soma a BOM (hardware/bom.csv) e confere a meta de custo do RNF07 (<= R$ 200).

Uso: python3 tools/bom_total.py [caminho_bom.csv]
Saída com código 1 se o custo máximo estimado ultrapassar a meta.
"""
import csv
import sys
from pathlib import Path

META_BRL = 200.0


def main() -> int:
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "hardware" / "bom.csv"
    total_min = total_max = 0.0
    with path.open(encoding="utf-8") as f:
        for row in csv.DictReader(f):
            # Os preços da BOM são por linha (já consideram a quantidade).
            total_min += float(row["preco_min_brl"])
            total_max += float(row["preco_max_brl"])
    media = (total_min + total_max) / 2
    print(f"Total mínimo estimado: R$ {total_min:7.2f}")
    print(f"Total médio estimado:  R$ {media:7.2f}")
    print(f"Total máximo estimado: R$ {total_max:7.2f}")
    ok = total_max <= META_BRL
    print(f"Meta RNF07 (<= R$ {META_BRL:.2f}): {'ATENDIDA' if ok else 'NÃO ATENDIDA'} (pior caso)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
