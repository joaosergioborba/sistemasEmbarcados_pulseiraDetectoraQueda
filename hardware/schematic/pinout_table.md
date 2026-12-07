<!-- Gerado por hardware/schematic/netlist.py — NÃO EDITAR À MÃO -->

| GPIO | Macro em `config.h` | Rede | Função | Ligado a | Observação |
|---|---|---|---|---|---|
| GPIO21 | `PIN_I2C_SDA` | I2C_SDA | I2C SDA do MPU6050 | U2.SDA | Pull-up 4,7 kΩ já presente no GY-521 |
| GPIO22 | `PIN_I2C_SCL` | I2C_SCL | I2C SCL do MPU6050 | U2.SCL | Pull-up 4,7 kΩ já presente no GY-521; 400 kHz |
| GPIO25 | `PIN_BUZZER` | BUZZER_CTRL | Buzzer (via Q1 BC337) | R5.1 | Saída; nível alto = buzzer ligado |
| GPIO26 | `PIN_LED_RED` | LED_R_CTRL | LED vermelho (via 220 Ω) | R3.1 | Saída; ≈ 5,9 mA |
| GPIO27 | `PIN_LED_GREEN` | LED_G_CTRL | LED verde (via 220 Ω) | R4.1 | Saída; ≈ 5,0 mA |
| GPIO23 | `PIN_VIBRATION` | VIB_CTRL | Vibracall (via Q2 BC337) | R7.1 | Saída; nível alto = motor ligado |
| GPIO32 | `PIN_BTN_CANCEL` | BTN_CANCEL | Botão CANCELAR / Estou bem | SW2.1 | INPUT_PULLUP; pressionado = nível baixo |
| GPIO33 | `PIN_BTN_SOS` | BTN_SOS | Botão SOS | SW3.1 | INPUT_PULLUP; pressionado = nível baixo |
| GPIO34 | `PIN_BATTERY_ADC` | VBAT_SENSE | ADC tensão da bateria (ADC1_CH6) | R1.2, R2.1, C3.1 | Entrada analógica; VBAT/2; atenuação 11 dB |

| Rede | Pinos conectados |
|---|---|
| BAT_P | BT1.+, U3.B+ |
| BAT_N | BT1.-, U3.B- |
| VBAT_OUT | U3.OUT+, SW1.COM |
| VBAT_SW | SW1.NO, U4.VIN, C1.1, R1.1, BZ1.+, D3.K, M1.+, D4.K |
| +3V3 | U4.VOUT, C2.1, U1.3V3, U2.VCC, C4.1 |
| GND | U3.OUT-, U4.GND, C1.2, C2.2, C3.2, C4.2, U1.GND, U2.GND, U2.AD0, R2.2, D1.K, D2.K, Q1.E, Q2.E, R6.2, R8.2, SW2.2, SW3.2 |
| I2C_SDA | U1.GPIO21, U2.SDA |
| I2C_SCL | U1.GPIO22, U2.SCL |
| VBAT_SENSE | R1.2, R2.1, C3.1, U1.GPIO34 |
| LED_R_CTRL | U1.GPIO26, R3.1 |
| LED_R_A | R3.2, D1.A |
| LED_G_CTRL | U1.GPIO27, R4.1 |
| LED_G_A | R4.2, D2.A |
| BUZZER_CTRL | U1.GPIO25, R5.1 |
| Q1_BASE | R5.2, R6.1, Q1.B |
| BZ_N | BZ1.-, Q1.C, D3.A |
| VIB_CTRL | U1.GPIO23, R7.1 |
| Q2_BASE | R7.2, R8.1, Q2.B |
| VIB_N | M1.-, Q2.C, D4.A |
| BTN_CANCEL | U1.GPIO32, SW2.1 |
| BTN_SOS | U1.GPIO33, SW3.1 |
