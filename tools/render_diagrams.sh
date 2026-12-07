#!/usr/bin/env bash
# Renderiza todos os diagramas Mermaid de docs/diagramas/*.mmd para SVG e PNG.
# Requer mermaid-cli (mmdc). Instalação: npm i -g @mermaid-js/mermaid-cli
# Variável MMDC pode apontar para um binário local.
set -euo pipefail
cd "$(dirname "$0")/../docs/diagramas"
MMDC="${MMDC:-mmdc}"
PCFG="$(mktemp)"; echo '{"args":["--no-sandbox"]}' > "$PCFG"
for f in *.mmd; do
  base="${f%.mmd}"
  echo "-> $base"
  "$MMDC" -q -p "$PCFG" -i "$f" -o "$base.svg" -b white
  "$MMDC" -q -p "$PCFG" -i "$f" -o "$base.png" -b white -s 2
done
rm -f "$PCFG"
