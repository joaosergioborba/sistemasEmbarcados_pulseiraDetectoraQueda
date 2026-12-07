# 3. Requisitos

Este capítulo especifica os requisitos funcionais (RF) e não funcionais (RNF) do sistema. Cada requisito tem uma meta verificável e é rastreado até o módulo de código que o implementa e até o teste que o verifica (Seção 3.4). Os parâmetros citados (por exemplo, `IMPACT_THRESHOLD_G`) estão definidos em [`firmware/include/config.h`](../firmware/include/config.h).

Prioridade: **E** = essencial, **D** = desejável.

## 3.1 Requisitos funcionais

| ID | Descrição | Meta / critério de aceitação | Prioridade |
|---|---|---|---|
| RF01 | O sistema deve ler acelerômetro e giroscópio do IMU periodicamente. | Taxa ≥ 50 Hz (padrão 100 Hz, `IMU_SAMPLE_RATE_HZ`), período com *jitter* ≤ 2 ms, usando `vTaskDelayUntil`. | E |
| RF02 | O sistema deve calcular a magnitude do vetor aceleração (SVM) e a inclinação do usuário. | SVM = √(ax²+ay²+az²) em g, erro numérico < 0,001 g; inclinação por filtro complementar (`COMPLEMENTARY_ALPHA`) em graus. | E |
| RF03 | O sistema deve detectar impacto quando o SVM ultrapassar um limiar configurável. | Limiar `IMPACT_THRESHOLD_G` (padrão 2,5 g) alterável em `config.h`; detecção na mesma amostra em que o limiar é ultrapassado. | E |
| RF04 | Após o impacto, o sistema deve verificar inatividade e mudança de orientação antes de confirmar a queda. | Inatividade: desvio padrão do SVM ≤ `INACTIVITY_SVM_STD_MAX_G` e média a ±`INACTIVITY_SVM_MEAN_TOL_G` de 1 g por `INACTIVITY_WINDOW_MS` (2,5 s); orientação: variação ≥ `ORIENTATION_CHANGE_MIN_DEG` (60°). | E |
| RF05 | Confirmada a queda, o sistema deve abrir uma janela de cancelamento com alarme sonoro, luminoso e vibratório. | Janela de `CANCEL_WINDOW_MS` (padrão 20 s, configurável); buzzer, LED vermelho e vibracall ativos durante toda a janela. | E |
| RF06 | O usuário deve poder cancelar o alerta pelo botão "Estou bem" (CANCELAR). | Pressão curta (≥ `BUTTON_DEBOUNCE_MS`) durante a janela cancela o alerta, silencia o alarme e nenhuma mensagem de queda é enviada. | E |
| RF07 | Se o alerta não for cancelado, o sistema deve notificar o cuidador via Telegram com data/hora e tipo de evento. | Mensagem contém tipo do evento, data/hora local (NTP, UTC−3) e nível de bateria; texto idêntico ao documentado no manual. | E |
| RF08 | O usuário deve poder pedir socorro pelo botão SOS, com envio imediato. | Pressionar SOS por ≥ `SOS_HOLD_MS` (1 s) envia a mensagem de SOS sem janela de cancelamento. | E |
| RF09 | O sistema deve avisar quando a bateria estiver fraca. | Abaixo de `BATTERY_LOW_MV` (3,55 V): sinal local (LED/bipe) e uma mensagem ao cuidador por ciclo de descarga (histerese até `BATTERY_LOW_CLEAR_MV`). | E |
| RF10 | Eventos não enviados devem ser armazenados em fila persistente e reenviados quando a conexão voltar. | Fila em NVS com capacidade `EVENT_QUEUE_CAPACITY` (16), sobrevive a reinício; reenvio com *backoff* exponencial (`RETRY_BASE_MS` a `RETRY_MAX_MS`); ordem FIFO; nenhum evento perdido com fila não cheia. | E |
| RF11 | O sistema deve oferecer modo de depuração com dados brutos via serial. | CSV `timestamp_ms,ax,ay,az,gx,gy,gz,svm,estado` a 100 Hz, ativável por `DEBUG_STREAM_DEFAULT` ou comando serial `d`. | D |
| RF12 | O sistema deve reiniciar automaticamente caso alguma tarefa crítica trave, por meio do *watchdog timer*. | Tarefas Aquisição, Detecção, Alerta/UI e Comunicação supervisionadas pelo TWDT e por *heartbeats*; travamento de qualquer uma provoca reinício. | E |
| RF13 | Após reinício por *watchdog*, o sistema deve registrar a causa, voltar a monitorar em até 5 s e, se possível, avisar o cuidador. | Causa (`esp_reset_reason()`) gravada no log serial e em contadores NVS; tarefa de Aquisição ativa em ≤ 5 s do *boot*; mensagem "DISPOSITIVO REINICIADO" enviada quando houver Wi-Fi; alerta pendente retomado. | E |

## 3.2 Requisitos não funcionais

| ID | Descrição | Meta / critério de aceitação | Prioridade |
|---|---|---|---|
| RNF01 | Latência entre a confirmação da queda e o início do alerta local. | ≤ 2 s. | E |
| RNF02 | Latência entre o fim da janela de cancelamento e o envio da notificação (com Wi-Fi disponível). | ≤ 10 s. | E |
| RNF03 | Autonomia da bateria em uso normal (monitorando, Wi-Fi desligado entre envios). | ≥ 12 h com bateria de 1000 mAh. | E |
| RNF04 | Sensibilidade na detecção de quedas simuladas por voluntários. | ≥ 85% (VP / (VP + FN)). | E |
| RNF05 | Especificidade frente a atividades da vida diária (AVD). | ≥ 90% (VN / (VN + FP)). | E |
| RNF06 | Massa do dispositivo completo (com bateria e gabinete). | ≤ 100 g. | D |
| RNF07 | Custo dos componentes. | ≤ R$ 200,00. | E |
| RNF08 | Recarga da bateria. | Via conector USB padrão, com carregador TP4056 (corrente ≤ 1 A, corte em 4,2 V). | E |
| RNF09 | Organização do firmware. | Tarefas FreeRTOS com prioridades e pilhas documentadas; código versionado em Git com Conventional Commits. | E |
| RNF10 | Segurança elétrica da bateria. | Módulo TP4056 com proteção (DW01A + FS8205A) contra sobrecarga, descarga profunda e curto; chave liga/desliga; bateria isolada mecanicamente no gabinete. | E |
| RNF11 | Tempo máximo para detecção de travamento e reinício pelo *watchdog*. | ≤ 10 s (`WDT_TIMEOUT_S` = 8 s; verificado em tempo de compilação por `static_assert`). | E |
| RNF12 | Compreensibilidade do manual do usuário por pessoa sem conhecimento técnico. | Linguagem simples, fonte grande, ilustrações; índice de legibilidade Flesch adaptado ao português ≥ 50; ≥ 80% de acertos em questionário de compreensão com leitores leigos. | E |

## 3.3 Regras de negócio e restrições de projeto

1. **RN01** — Nunca enviar mensagem de queda se o usuário cancelar dentro da janela.
2. **RN02** — Em caso de dúvida (por exemplo, reinício durante a janela de cancelamento), o sistema prefere **enviar** o alerta a perdê-lo.
3. **RN03** — O *watchdog* permanece ativo em todos os estados, inclusive durante a janela de cancelamento e o envio.
4. **RN04** — Credenciais nunca são versionadas.

## 3.4 Matriz de rastreabilidade

Legenda de testes (detalhados em [07-testes.md](07-testes.md)):

- **UT-xx**: teste unitário automatizado no PC (`pio test -e native`);
- **SIM-01**: simulação com sinais sintéticos (`tools/simulate.py`);
- **IT-01**: integração do formatador/cliente Telegram com servidor HTTP *mock* (`tools/mock_telegram_test.py`);
- **TF-xx**: teste físico (protocolo em `tests/`);
- **INS-xx**: inspeção/análise.

| Requisito | Módulo(s) de código | Teste(s) |
|---|---|---|
| RF01 | `src/imu.cpp`, `src/main.cpp` (tarefa Aquisição) | TF-13 (taxa medida no log de depuração, `tools/analyze_log.py`) |
| RF02 | `lib/fallcore/filter.*`, `lib/fallcore/fall_detector.*` | UT-FI (filtros), UT-FD-01 |
| RF03 | `lib/fallcore/fall_detector.*`, `include/config.h` | UT-FD-02, UT-FD-03, SIM-01 |
| RF04 | `lib/fallcore/fall_detector.*` | UT-FD-04 a UT-FD-07, SIM-01, TF-01 |
| RF05 | `lib/fallcore/fall_detector.*`, `lib/fallcore/patterns.*`, `src/alert.cpp` | UT-FD-08, UT-PT, TF-02 |
| RF06 | `lib/fallcore/debounce.*`, `src/buttons.cpp`, `lib/fallcore/fall_detector.*` | UT-DB, UT-FD-09, TF-01 |
| RF07 | `lib/fallcore/message_format.*`, `src/notifier.cpp` | UT-MS, IT-01, TF-03 |
| RF08 | `lib/fallcore/fall_detector.*`, `lib/fallcore/debounce.*`, `src/notifier.cpp` | UT-FD-10, UT-DB, TF-14 |
| RF09 | `lib/fallcore/battery_logic.*`, `src/battery.cpp` | UT-BA, TF-05 |
| RF10 | `lib/fallcore/event_queue.*`, `lib/fallcore/backoff.*`, `src/notifier.cpp`, `src/nvs_store.cpp` | UT-EQ, UT-BO, IT-01, TF-04 |
| RF11 | `src/main.cpp` (tarefa Detecção, `printDebugCsv`) | TF-13, inspeção da saída serial |
| RF12 | `lib/fallcore/heartbeat.*`, `src/watchdog_manager.cpp` | UT-WD, TF-07, TF-08 |
| RF13 | `lib/fallcore/reset_reason.*`, `src/watchdog_manager.cpp`, `src/main.cpp`, `src/notifier.cpp` | UT-WD (mapeamento de causas), UT-MS-04, TF-07, TF-09 |
| RNF01 | `lib/fallcore/fall_detector.*`, `src/main.cpp` (Detecção → Alerta/UI) | UT-FD-08 (alerta na mesma amostra), TF-02 |
| RNF02 | `src/notifier.cpp` (pré-conexão Wi-Fi na janela) | TF-03 |
| RNF03 | `src/notifier.cpp` (Wi-Fi sob demanda), `include/config.h` (`CPU_FREQ_MHZ`) | TF-06 |
| RNF04 | `lib/fallcore/fall_detector.*` | SIM-01 (indicativo), TF-01 (definitivo) |
| RNF05 | `lib/fallcore/fall_detector.*` | SIM-01 (indicativo), TF-01 (definitivo) |
| RNF06 | `hardware/case/case.scad` | TF-10 |
| RNF07 | `hardware/bom.csv` | INS-01 (`tools/bom_total.py`) |
| RNF08 | Hardware (TP4056) | TF-11 |
| RNF09 | `src/main.cpp`, repositório Git | INS-02 |
| RNF10 | Hardware (TP4056 com DW01A, chave), `docs/09-montagem.md` | TF-11, checklist de montagem |
| RNF11 | `include/config.h` (`static_assert`), `src/watchdog_manager.cpp` | Compilação (`pio run`), UT-WD, TF-07 |
| RNF12 | `docs/11-manual-usuario.md`, `docs/11a-guia-rapido.md` | INS-03 (`tools/legibilidade.py`), TF-12 |

## 3.5 Matriz inversa (teste → requisitos)

| Teste | Requisitos verificados |
|---|---|
| UT-FD | RF02, RF03, RF04, RF05, RF06, RF08, RNF01 |
| UT-FI | RF02 |
| UT-DB | RF06, RF08 |
| UT-BA | RF09 |
| UT-EQ | RF10 |
| UT-BO | RF10 |
| UT-MS | RF07, RF13 |
| UT-PT | RF05 |
| UT-WD | RF12, RF13, RNF11 |
| SIM-01 | RF03, RF04, RNF04, RNF05 |
| IT-01 | RF07, RF10 |
| TF-01 | RF04, RF06, RNF04, RNF05 |
| TF-02 | RF05, RNF01 |
| TF-03 | RF07, RNF02 |
| TF-04 | RF10 |
| TF-05 | RF09 |
| TF-06 | RNF03 |
| TF-07 | RF12, RF13, RNF11 |
| TF-08 | RF12 |
| TF-09 | RF13 |
| TF-10 | RNF06 |
| TF-11 | RNF08, RNF10 |
| TF-12 | RNF12 |
| TF-13 | RF01, RF11 |
| TF-14 | RF08 |
| INS-01 | RNF07 |
| INS-02 | RNF09 |
| INS-03 | RNF12 |
