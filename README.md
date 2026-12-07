# Detector de Quedas Vestível (ESP32 + MPU6050)

Dispositivo usado na cintura que detecta quedas de idosos e avisa os cuidadores pelo Telegram.
Quando detecta uma queda, abre uma janela de 20 s com alarme sonoro, luminoso e vibratório para o
usuário cancelar um alarme falso ("Estou bem"). Se ninguém cancelar, envia a mensagem com data, hora e
nível de bateria. Também tem botão SOS, aviso de bateria fraca, fila persistente de eventos para quando
não há Wi-Fi e watchdog de tarefas com reinício automático.

Projeto final da disciplina de Sistemas Embarcados — Engenharia de Computação, 5º semestre.

![Arquitetura de software](docs/diagramas/arq-software.png)

## Funcionalidades

| Função | Requisito |
|---|---|
| Leitura do MPU6050 a 100 Hz (acelerômetro ±8 g, giroscópio ±500 °/s) | RF01 |
| Magnitude da aceleração (SVM) e inclinação por filtro complementar | RF02 |
| Detecção por impacto (≥ 2,5 g) + inatividade + mudança de orientação (≥ 60°) | RF03, RF04 |
| Janela de cancelamento de 20 s com buzzer, LED vermelho e vibracall | RF05, RF06 |
| Notificação de até 4 cuidadores via bot do Telegram, com horário por NTP | RF07 |
| Botão SOS (segurar 1 s) com envio imediato | RF08 |
| Aviso de bateria fraca (< 3,55 V, com histerese) | RF09 |
| Fila persistente de eventos na NVS com reenvio por *backoff* exponencial | RF10 |
| Modo de depuração com CSV dos dados brutos pela serial | RF11 |
| Watchdog de tarefas (TWDT) com supervisão por *heartbeat* e registro da causa de reinício | RF12, RF13 |

Requisitos completos e matriz de rastreabilidade: [`docs/03-requisitos.md`](docs/03-requisitos.md).

## Hardware

- ESP32 DevKit (ESP32-WROOM-32)
- MPU6050 (módulo GY-521)
- Bateria LiPo 1000 mAh + carregador TP4056 com proteção + LDO 3,3 V
- Buzzer ativo e motor de vibração (acionados por transistores BC337)
- LEDs vermelho e verde, botões CANCELAR e SOS, chave liga/desliga

| Sinal | GPIO |
|---|---|
| I2C SDA / SCL (MPU6050) | 21 / 22 |
| Buzzer | 25 |
| LED vermelho / verde | 26 / 27 |
| Vibracall | 23 |
| Botão CANCELAR / SOS | 32 / 33 (`INPUT_PULLUP`, ativo baixo) |
| ADC da bateria (VBAT/2) | 34 |

O sensor fica com o **eixo X apontando para cima** quando o dispositivo está no cinto.
Pinagem completa: [`hardware/pinout.md`](hardware/pinout.md) · Esquemático:
[`hardware/schematic/schematic.svg`](hardware/schematic/schematic.svg) · Custo estimado:
R$ 111,50 a R$ 194,00 ([`docs/08-bom-custos.md`](docs/08-bom-custos.md)).

## Estrutura do repositório

```
fall-detector/
├── docs/                 Documentação (introdução, escopo, requisitos, hardware, BOM, conclusão)
│   └── diagramas/        Diagramas UML em Mermaid (.mmd) com exports SVG/PNG
├── firmware/             Projeto PlatformIO
│   ├── include/          Cabeçalhos do firmware, config.h, secrets.example.h
│   ├── src/              Código dependente do ESP32 (tarefas, drivers, Wi-Fi, NVS, watchdog)
│   ├── lib/fallcore/     Lógica pura em C++ (detector, filtros, fila, debounce...), sem Arduino
│   └── test/             Testes unitários nativos (Unity)
├── hardware/             Pinagem, netlist, esquemático gerado, BOM
└── tools/                Scripts auxiliares (verificação de pinagem, total da BOM, diagramas)
```

A lógica de detecção fica em `lib/fallcore` e não depende do Arduino. Por isso ela é testada no PC
com os mesmos valores de `config.h` que vão para a placa.

## Como compilar e gravar

Pré-requisito: [PlatformIO](https://platformio.org/) (CLI ou extensão do VS Code).

1. **Credenciais.** Copie o modelo e preencha com Wi-Fi, token do bot e `chat_id` dos cuidadores:

   ```bash
   cd firmware
   cp include/secrets.example.h include/secrets.h
   ```

   O `secrets.h` está no `.gitignore` e **nunca deve ser versionado**. O token do bot é obtido com o
   @BotFather no Telegram. Sem o `secrets.h`, o firmware compila com o modelo, avisa no log (código
   `E12`) e não envia as mensagens.

2. **Compilar, gravar e abrir o monitor serial (115200 baud):**

   ```bash
   pio run -e esp32dev -t upload
   pio device monitor
   ```

### Ambientes do PlatformIO

| Ambiente | Uso |
|---|---|
| `esp32dev` | Firmware de produção (padrão) |
| `esp32dev_debug` | Inicia com o fluxo CSV de depuração ligado |
| `esp32dev_wdt_selftest` | Trava uma tarefa de propósito após 30 s para testar o watchdog. **Não usar em produção** |
| `native` | Testes unitários no PC |

## Comandos pela serial

| Tecla | Ação |
|---|---|
| `d` | Liga/desliga o CSV `timestamp_ms,ax,ay,az,gx,gy,gz,svm,estado` a 100 Hz |
| `s` | Mostra o estado do sistema |
| `c` | Calibra o acelerômetro (dispositivo parado, eixo X para cima, por 2 s) |
| `h` | Ajuda |

## Testes

```bash
cd firmware
pio test -e native
```

Os testes cobrem o detector de quedas (com sinais sintéticos de queda e de atividades do dia a dia),
os filtros, o *debounce*, a fila de eventos, o *backoff*, a lógica de bateria, a formatação das
mensagens e a supervisão por *heartbeat*.

Verificações auxiliares:

```bash
python3 tools/check_pinout.py        # pinagem do config.h confere com a netlist
python3 hardware/schematic/netlist.py  # regenera a tabela de pinagem e o esquemático
python3 tools/bom_total.py           # soma da BOM
./tools/render_diagrams.sh           # regenera SVG/PNG dos diagramas (requer mermaid-cli)
```

## Configuração

As constantes de configuração (pinagem, limiares do algoritmo, tempos, prioridades e pilhas das
tarefas) ficam centralizadas em [`firmware/include/config.h`](firmware/include/config.h). Para mudar
alguma delas basta editar esse arquivo, recompilar e regravar, sem mexer na lógica do programa.
Os `static_assert` no final do arquivo impedem a compilação se algum valor violar um requisito
(por exemplo, watchdog + supervisor > 10 s).

## Arquitetura do firmware

Seis tarefas FreeRTOS que se comunicam por filas:

| Tarefa | Prioridade | Núcleo | Função |
|---|---|---|---|
| Supervisora | 6 | 0 | Confere os *heartbeats* e alimenta o TWDT |
| Aquisição | 5 | 1 | Lê o MPU6050 a cada 10 ms |
| Detecção | 4 | 1 | Filtros e máquina de estados da queda |
| Alerta/UI | 3 | 1 | Botões, LEDs, buzzer e vibracall |
| Comunicação | 2 | 0 | Wi-Fi, NTP, Telegram e fila persistente |
| Bateria | 1 | 0 | Leitura do ADC a cada 10 s |

Diagramas em [`docs/diagramas/`](docs/diagramas/): casos de uso, sequências (queda notificada, queda
cancelada, SOS, sem rede, watchdog, bateria), máquina de estados, blocos de hardware, fluxogramas e
classes.

## Limitações

- Depende de Wi-Fi 2,4 GHz na residência (sem GSM/LoRa nem GPS).
- Algoritmo por limiares, sem aprendizado de máquina.
- Protótipo acadêmico, testado com voluntários adultos jovens e sem validação clínica com idosos.
- Sem `TELEGRAM_ROOT_CA` no `secrets.h`, a conexão TLS é cifrada mas o servidor não é autenticado.

Escopo completo e trabalhos futuros: [`docs/02-escopo.md`](docs/02-escopo.md).
