# 10. Conclusão

## 10.1 Síntese

Este trabalho especificou, projetou e implementou um protótipo de detector de quedas vestível de baixo custo (estimativa de R$ 111,50 a R$ 194,00 em componentes), com firmware em FreeRTOS organizado em seis tarefas, algoritmo de detecção por limiares com verificação de inatividade e de mudança de orientação, janela de cancelamento, botão SOS, notificação via Telegram com fila persistente e reenvio, e supervisão por *watchdog* com registro da causa de reinício e aviso ao cuidador.

A lógica do sistema (detector, filtros, *debounce*, bateria, fila de eventos, supervisão por *heartbeat*, formatação de mensagens) foi isolada do hardware, o que permitiu verificá-la com testes unitários automatizados no PC e com um simulador que executa **o mesmo código C++** do firmware sobre sinais sintéticos. Os resultados de simulação (Capítulo 7) são indicativos; o atendimento de RNF03, RNF04, RNF05, RNF06 e RNF11 em hardware real depende dos testes físicos cujos protocolos e planilhas foram preparados e estão marcados como **A PREENCHER**.

## 10.2 Limitações

1. **Posição do sensor**: o algoritmo assume uso na cintura, com o eixo X do MPU6050 apontado para cima. Uso no bolso, na bolsa ou em outra orientação altera os sinais e pode reduzir a sensibilidade. A medida de mudança de orientação é independente dos eixos (ângulo entre vetores de gravidade), o que reduz, mas não elimina, essa dependência.
2. **Falsos positivos**: atividades com impacto forte seguidas de repouso deitado (por exemplo, deixar-se cair na cama) podem ser confundidas com quedas. A janela de cancelamento mitiga o problema, mas depende de o usuário ouvir o alarme e pressionar o botão.
3. **Falsos negativos**: quedas lentas (escorregar apoiado em um móvel) podem não ultrapassar o limiar de impacto; quedas seguidas de movimento intenso (o idoso se debate) podem não satisfazer o critério de inatividade. O botão SOS é a alternativa nesses casos.
4. **Ausência de validação clínica**: os testes físicos usam voluntários adultos jovens simulando quedas sobre colchão, cuja cinemática difere de quedas reais de idosos [Bagalà et al. 2012].
5. **Dados sintéticos**: o simulador gera sinais com modelos simplificados; as métricas obtidas nele não substituem os testes físicos e não devem ser citadas como desempenho do dispositivo.
6. **Dependência de infraestrutura**: sem Wi-Fi ou Internet, as mensagens ficam na fila e só são enviadas quando a conexão voltar. O alarme local continua funcionando.
7. **Relógio**: sem sincronização NTP, a data/hora dos eventos é reconstruída a partir do tempo desde o *boot*; eventos de um *boot* anterior sem hora sincronizada são enviados como "data/hora não disponível".
8. **TLS**: por padrão o certificado do servidor do Telegram não é validado (`setInsecure()`), o que expõe a comunicação a ataques do tipo *man-in-the-middle* na rede local. A validação por certificado raiz é suportada via `secrets.h` (ver manual técnico).

## 10.3 Riscos residuais

| Risco | Probabilidade | Impacto | Mitigação adotada | Risco residual |
|---|---|---|---|---|
| Queda não detectada | Média | Alto | Limiares calibráveis, botão SOS | Médio — exige teste físico e calibração |
| Alarme falso com envio ao cuidador | Média | Médio | Janela de 20 s, botão "Estou bem" | Baixo/médio |
| Travamento do firmware | Baixa | Alto | TWDT + *heartbeats*, aviso de reinício | Baixo |
| Reinício em laço (*boot loop*) | Baixa | Alto | Contador de reinícios em NVS, modo de falha do sensor sem reset | Baixo |
| Bateria descarregada sem perceber | Média | Alto | Aviso local e mensagem de bateria fraca | Médio — depende da rotina de recarga |
| Incêndio/dano da LiPo | Baixa | Muito alto | TP4056 com proteção, isolamento, orientações no manual | Baixo |
| Indisponibilidade do Telegram ou da Internet | Baixa | Alto | Fila persistente com reenvio | Médio — sem canal alternativo (GSM) |
| Vazamento do token do bot | Baixa | Médio | `secrets.h` fora do Git | Baixo |

## 10.4 Trabalhos futuros

1. **Conectividade alternativa**: módulo GSM/4G (SIM7080, A7670) ou LoRa/LoRaWAN para uso fora de casa ou como redundância ao Wi-Fi.
2. **GPS** para localização em ambientes externos.
3. **TinyML**: classificador (por exemplo, rede neural pequena ou árvore de decisão) treinado com bases públicas (SisFall, MobiFall) e dados próprios, executado no ESP32 com TensorFlow Lite Micro.
4. **Sinais vitais**: frequência cardíaca e SpO₂ com MAX30102 para enriquecer o alerta.
5. **Aplicativo próprio** para configuração (Wi-Fi, cuidadores, limiares) sem regravar o firmware, e provisionamento por BLE ou portal cativo.
6. **Otimização de energia**: uso do *wake-on-motion* do MPU6050 com *light sleep* do ESP32, FIFO do sensor e leitura em rajadas.
7. **PCB própria** com LDO, carregador e IMU integrados, reduzindo volume e massa.
8. **Validação clínica** com idosos, após aprovação em Comitê de Ética em Pesquisa, e processo de certificação regulatória.
9. **Validação de certificado TLS** obrigatória, com atualização remota de certificados e firmware (OTA assinado).
