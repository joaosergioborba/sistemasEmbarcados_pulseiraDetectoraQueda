# 8. Lista de materiais (BOM) e custos

## 8.1 Lista de materiais

A fonte de verdade é [`hardware/bom.csv`](../hardware/bom.csv). Os preços são **estimativas de faixa** (mínimo/máximo, em R$, por linha) obtidas de lojas brasileiras de eletrônica e marketplaces; variam com frete, câmbio e quantidade. A equipe deve registrar os preços efetivamente pagos na coluna "Pago" da Tabela 8.2.

| # | Qtd | Componente | Função | Mín (R$) | Máx (R$) |
|---|---|---|---|---:|---:|
| 1 | 1 | ESP32 DevKit V1 30 pinos | Microcontrolador com Wi-Fi | 35,00 | 50,00 |
| 2 | 1 | Módulo GY-521 (MPU6050) | IMU (acelerômetro + giroscópio) | 12,00 | 20,00 |
| 3 | 1 | Bateria LiPo 3,7 V 1000 mAh (603450) | Fonte de energia | 25,00 | 40,00 |
| 4 | 1 | Módulo TP4056 USB-C com proteção | Carregador + proteção da LiPo | 5,00 | 10,00 |
| 5 | 1 | LDO 3,3 V 500 mA HT7833 (ou ME6211C33) | Regulação 3V3 a partir da bateria | 4,00 | 10,00 |
| 6 | 4 | Capacitores 10 µF (2) e 100 nF (2) | Desacoplamento / filtro ADC | 1,00 | 3,00 |
| 7 | 1 | Buzzer ativo 3–5 V | Alarme sonoro | 2,00 | 4,00 |
| 8 | 1 | Motor de vibração tipo moeda 3 V | Alarme vibratório | 4,00 | 8,00 |
| 9 | 2 | Transistor NPN BC337-25 | Drivers buzzer/vibracall | 1,00 | 2,00 |
| 10 | 2 | Diodo 1N4148 | Roda livre (*flyback*) | 0,50 | 1,00 |
| 11 | 8 | Resistores (220 Ω ×2, 680 Ω, 1 kΩ, 10 kΩ ×2, 100 kΩ ×2) | LEDs, bases, *pull-down*, divisor | 2,00 | 5,00 |
| 12 | 2 | LED difuso 5 mm (vermelho e verde) | Sinalização | 1,00 | 2,00 |
| 13 | 2 | Botão táctil 12×12 mm com capa | CANCELAR e SOS | 2,00 | 6,00 |
| 14 | 1 | Chave deslizante SS12D00 | Liga/desliga | 1,00 | 3,00 |
| 15 | 1 | Placa perfurada 5×7 cm | Montagem | 3,00 | 6,00 |
| 16 | 1 | Fios, barra de pinos fêmea, termorretrátil | Interligações | 5,00 | 8,00 |
| 17 | 1 | Filamento PLA/PETG (~40 g) | Gabinete impresso em 3D | 4,00 | 8,00 |
| 18 | 1 | Parafusos M2,5×8 (4), presilha/velcro 25 mm | Fixação e uso na cintura | 4,00 | 8,00 |
| | | **Total** | | **111,50** | **194,00** |

O total foi calculado por `python3 tools/bom_total.py` (inspeção INS-01):

```
Total mínimo estimado: R$  111.50
Total médio estimado:  R$  152.75
Total máximo estimado: R$  194.00
Meta RNF07 (<= R$ 200.00): ATENDIDA (pior caso)
```

## 8.2 Custos efetivos (A PREENCHER)

| # | Componente | Loja | Pago (R$) | Data |
|---|---|---|---:|---|
| 1 | ESP32 DevKit | A PREENCHER | A PREENCHER | A PREENCHER |
| 2 | GY-521 | A PREENCHER | A PREENCHER | A PREENCHER |
| 3 | LiPo 1000 mAh | A PREENCHER | A PREENCHER | A PREENCHER |
| … | demais itens | A PREENCHER | A PREENCHER | A PREENCHER |
| | **Total pago** | | **A PREENCHER** | |

## 8.3 Observações

1. Não estão incluídos ferramentas (ferro de solda, multímetro), frete, nem o custo do cabo/carregador USB, considerado já disponível na residência.
2. Comprar **duas** unidades de ESP32 e MPU6050 reduz o risco de atraso por componente defeituoso (aumenta o custo do projeto, não o custo unitário do dispositivo).
3. A bateria deve ser comprada com circuito de proteção ou usada exclusivamente com o TP4056 com DW01A (item 4). Evitar baterias sem marca/sem especificação.
4. O LDO (item 5) é necessário porque o regulador AMS1117 da DevKit tem queda de tensão (~1,1 V) incompatível com a faixa da LiPo (3,0–4,2 V); ver [05-hardware.md](05-hardware.md), Seção 5.4.
