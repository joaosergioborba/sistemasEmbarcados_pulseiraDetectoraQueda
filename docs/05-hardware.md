# 5. Hardware

## 5.1 Diagrama de blocos

![Diagrama de blocos do hardware](diagramas/blk-hardware.png)

*Figura 5.1 — Blocos de hardware (fonte: `diagramas/blk-hardware.mmd`).*

## 5.2 Componentes

| Ref. | Componente | Função | Justificativa |
|---|---|---|---|
| U1 | ESP32 DevKit V1 (30 pinos) | Processamento, Wi-Fi | Dois núcleos, FreeRTOS nativo, Wi-Fi integrado, baixo custo |
| U2 | GY-521 (MPU6050) | Acelerômetro ±8 g e giroscópio ±500 °/s | Barato, I2C, amplamente documentado |
| U3 | TP4056 + DW01A + FS8205A | Carga da LiPo e proteção | Corte em 4,2 V; proteção contra sobredescarga (~2,5 V), sobrecorrente e curto (RNF10) |
| U4 | LDO HT7833 (ou ME6211C33) | 3,3 V a partir da bateria | Baixa queda de tensão, até 500 mA (Seção 5.4) |
| BT1 | LiPo 3,7 V 1000 mAh | Energia | Autonomia estimada > 12 h (Seção 5.7) |
| SW1 | Chave deslizante | Liga/desliga | Desconecta toda a carga, inclusive o divisor |
| SW2, SW3 | Botões tácteis | CANCELAR e SOS | Grandes (12×12 mm) para uso por idosos |
| D1, D2 | LEDs 5 mm vermelho e verde | Sinalização | Ver tabela de sinais no manual do usuário |
| BZ1 | Buzzer ativo 3–5 V | Alarme | Não exige PWM; som alto (~85 dB a 10 cm, típico) |
| M1 | Motor de vibração 3 V | Alarme tátil | Útil para usuários com perda auditiva |
| Q1, Q2 | BC337-25 | Drivers | Correntes acima do recomendado para um GPIO |

## 5.3 Pinagem

Ver [`hardware/pinout.md`](../hardware/pinout.md) (tabela pino a pino gerada da netlist) e o esquemático completo:

![Esquemático](../hardware/schematic/schematic.png)

*Figura 5.2 — Esquemático (gerado por `hardware/schematic/draw_schematic.py`; netlist em `hardware/schematic/netlist.txt`).*

## 5.4 Alimentação

Caminho: **USB-C (5 V) → TP4056 → LiPo ↔ proteção DW01A → OUT+ → SW1 → VBAT_SW → LDO U4 → +3V3 → pino 3V3 do ESP32 e VCC do GY-521**.

Por que não usar o pino VIN (5 V) da DevKit? O regulador AMS1117-3.3 da placa tem queda de tensão de cerca de 1,1 V. Com a bateria entre 3,0 e 4,2 V, sua saída ficaria entre 1,9 e 3,1 V, abaixo da faixa do ESP32 (3,0–3,6 V). Também **não** se pode ligar a bateria direto no pino 3V3, pois 4,2 V excede o máximo absoluto (3,6 V). Por isso usa-se um LDO externo de baixa queda (HT7833 ou ME6211, até 500 mA, queda da ordem de 0,1–0,4 V conforme a corrente, ver *datasheet*). O ESP32 continua operando até VBAT ≈ 3,4 V; abaixo disso a tensão de 3,3 V cai gradualmente e o *brownout* do ESP32 pode reiniciar o sistema. Esse reinício é registrado (RF13), e o aviso de bateria fraca em 3,55 V (Seção 5.6) acontece antes.

**Precaução**: ao conectar a USB da DevKit para gravar o firmware, **desligue SW1**. Assim o regulador da placa e o LDO externo não ficam em paralelo.

O terra da carga é o **OUT−** do TP4056, e não o B−: o MOSFET FS8205A da proteção fica entre B− e OUT−. Ligar a carga em B− anularia a proteção contra descarga profunda.

## 5.5 Divisor resistivo da bateria

R1 = R2 = 100 kΩ, ponto médio no GPIO34 (ADC1_CH6) com C3 = 100 nF ao terra.

- Tensão máxima no ADC: V_ADC = VBAT × R2/(R1+R2) = 4,2 × 0,5 = **2,10 V**. Fica abaixo de 3,3 V e dentro da faixa linear do ADC com atenuação de 11 dB (até ~2,45–3,1 V conforme a calibração).
- Mínima de interesse: 3,0 V → 1,50 V.
- Corrente drenada: 4,2 V / 200 kΩ = **21 µA**, que só circula com SW1 ligado, porque o divisor está depois da chave.
- Impedância de Thévenin 50 kΩ. C3 fornece a carga para o capacitor de amostragem do ADC (τ = 50 kΩ × 100 nF = 5 ms; a leitura ocorre a cada 10 s).
- O firmware usa `analogReadMilliVolts()` (calibração de fábrica do eFuse) com média de 16 amostras e multiplica por `BATTERY_DIVIDER_RATIO` = 2,0.

## 5.6 Cálculos dos componentes

### 5.6.1 Resistores dos LEDs

I = (V_GPIO − V_F)/R, com V_GPIO = 3,3 V e R = 220 Ω:

| LED | V_F típico | Corrente | Potência no resistor |
|---|---|---|---|
| Vermelho | 2,0 V | (3,3−2,0)/220 = **5,9 mA** | 7,7 mW |
| Verde | 2,2 V | (3,3−2,2)/220 = **5,0 mA** | 5,5 mW |

Essas correntes ficam bem abaixo do limite de 20 mA por GPIO e dão brilho suficiente para LEDs difusos em ambiente interno.

### 5.6.2 Driver do buzzer (Q1)

- Corrente do buzzer ativo a 3,7 V: I_C ≈ 30 mA (típico; **A PREENCHER** com medição).
- R5 = 1 kΩ: I_B = (3,3 − 0,75)/1000 = **2,55 mA**. β forçado = 30/2,55 ≈ 12, muito menor que o h_FE mínimo do BC337-25 (160), o que garante saturação (V_CE(sat) ≈ 0,1 V).
- R6 = 10 kΩ (*pull-down*): mantém Q1 cortado durante o *boot*, quando o GPIO25 está em alta impedância. Desvia 0,75/10k = 75 µA da base, o que é desprezível.
- D3 (1N4148) em antiparalelo com o buzzer absorve picos indutivos de buzzers magnéticos.

### 5.6.3 Driver do vibracall (Q2)

- Motor tipo moeda 3 V: I_C ≈ 80 mA em regime e até ~120 mA na partida (típico; **A PREENCHER**).
- R7 = 680 Ω: I_B = (3,3 − 0,8)/680 = **3,7 mA**. β forçado = 120/3,7 ≈ 32 < 160 (saturado mesmo na partida).
- Dissipação em Q2: 0,2 V × 0,08 A = 16 mW (BC337: 625 mW).
- D4 (1N4148, 300 mA contínuos, 2 A de pico): o diodo de roda livre é **obrigatório**, porque o motor é indutivo. Sem ele, o pico de tensão ao desligar pode destruir Q2.
- Com bateria cheia o motor recebe ~4,0 V. Isso é aceitável para o uso intermitente (1 s ligado / 1 s desligado). Se o motor esquentar, adicionar 10 Ω em série.
- R8 = 10 kΩ: *pull-down* da base (mesma função de R6).

### 5.6.4 Botões

Ligados entre o GPIO e o GND, usando o *pull-up* interno do ESP32 (~45 kΩ). Pressionado = nível baixo. O *debounce* é feito por software (`BUTTON_DEBOUNCE_MS` = 30 ms).

### 5.6.5 I2C

O GY-521 já possui resistores de *pull-up* de 4,7 kΩ para o seu VCC. Com 3,3 V e capacitância de barramento curta (< 50 pF), o tempo de subida (≈ 0,8473 × 4,7k × 50 pF ≈ 0,2 µs) atende ao modo *fast* (400 kHz, ≤ 0,3 µs). Não são necessários *pull-ups* externos. AD0 = GND → endereço 0x68.

## 5.7 Consumo estimado e autonomia

Os valores abaixo são **estimativas de *datasheet***, não medições. As medições estão no teste TF-06 ([07-testes.md](07-testes.md)).

| Modo | Componentes ativos | Corrente estimada | Medida |
|---|---|---|---|
| Monitorando (Wi-Fi desligado, CPU 80 MHz) | ESP32 ~20–30 mA, MPU6050 3,9 mA, LED da DevKit ~2 mA, LEDs piscando ~0,1 mA | **~26–36 mA** | A PREENCHER |
| Wi-Fi conectado (ocioso, *modem sleep*) | + rádio | ~40–80 mA | A PREENCHER |
| Transmitindo (picos) | + TX 2,4 GHz | até ~240 mA (picos) | A PREENCHER |
| Alarme | + buzzer 30 mA + motor 80 mA (50% do tempo) + LED 6 mA | ~+60 mA média | A PREENCHER |

Autonomia estimada (monitorando) = 1000 mAh × 0,8 (capacidade útil até 3,5 V) / 36 mA ≈ **22 h** no pior caso da faixa. Isso atende à meta de 12 h do RNF03 com margem para envios esporádicos. **Autonomia real: A PREENCHER (TF-06).**

## 5.8 Massa estimada

| Item | Massa típica (g) | Medida (g) |
|---|---|---|
| ESP32 DevKit | 9 | A PREENCHER |
| GY-521 | 2 | A PREENCHER |
| TP4056 | 2 | A PREENCHER |
| LiPo 1000 mAh | 20–25 | A PREENCHER |
| Placa perfurada + componentes + fios | 12 | A PREENCHER |
| Gabinete impresso (PLA, 20% preenchimento) | 25–35 | A PREENCHER |
| **Total** | **70–85** | **A PREENCHER (TF-10)** |

## 5.9 Precauções de segurança com a bateria LiPo

1. Usar **somente** o TP4056 com proteção (DW01A + FS8205A). Conferir se o módulo tem os dois CIs de 6 pinos ao lado do TP4056.
2. Conferir a **polaridade** antes de soldar (fio vermelho = B+). A inversão destrói o módulo e pode aquecer a bateria.
3. Não soldar diretamente nos terminais da célula. Usar os fios que vêm da bateria, isolar com termorretrátil e evitar aquecimento prolongado.
4. Nunca perfurar, amassar ou dobrar a bateria. O gabinete tem compartimento próprio e folga de 1 mm para a expansão.
5. Não carregar acima de 45 °C nem abaixo de 0 °C, nem sob o sol ou dentro de veículos.
6. Descartar baterias estufadas (inchadas) em ponto de coleta. Não usar e não carregar.
7. Durante o desenvolvimento, carregar sobre superfície não inflamável e sob supervisão.
8. A corrente de carga do TP4056 é definida pelo resistor R_PROG do módulo (1,2 kΩ → 1 A). Para 1000 mAh, 1 A corresponde a 1 C, que é aceitável. Para baterias menores que 1000 mAh, trocar R_PROG por 2,4 kΩ (500 mA).
