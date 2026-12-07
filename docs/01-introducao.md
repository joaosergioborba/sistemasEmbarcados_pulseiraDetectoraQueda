# 1. Introdução

## 1.1 Contexto

O envelhecimento populacional brasileiro é acelerado: segundo o Censo Demográfico 2022 do IBGE, a população com 60 anos ou mais ultrapassou 32 milhões de pessoas (15,6% do total), e a parcela com 65 anos ou mais cresceu cerca de 57% em relação a 2010 [IBGE 2023]. Nesse grupo, as quedas são um dos principais problemas de saúde pública. A Organização Mundial da Saúde estima que entre 28% e 35% das pessoas com 65 anos ou mais sofrem ao menos uma queda por ano, proporção que sobe para 32% a 42% acima dos 70 anos [OMS 2007].

Um agravante bem documentado é o chamado *long lie* (permanência prolongada no chão): idosos que caem sozinhos e não conseguem se levantar nem pedir ajuda ficam expostos a desidratação, hipotermia, rabdomiólise e pneumonia, e o tempo até o socorro está associado ao aumento da mortalidade [Fleming e Brayne 2008]. Reduzir o intervalo entre a queda e a chegada de ajuda é, portanto, um objetivo relevante mesmo quando não é possível evitar a queda.

## 1.2 Justificativa

Existem no mercado dispositivos comerciais de detecção de quedas (pingentes com central de monitoramento, relógios inteligentes com detecção de queda), mas em geral possuem custo de aquisição elevado, exigem assinatura mensal ou dependem de *smartphone* sempre próximo ao usuário. Isso limita o acesso para boa parte das famílias brasileiras.

Por outro lado, componentes de baixo custo amplamente disponíveis (microcontrolador ESP32 com Wi-Fi integrado e unidade de medição inercial MPU6050) permitem construir um protótipo funcional por menos de R$ 200, usando a rede Wi-Fi doméstica e um serviço de mensagens gratuito (Telegram) para avisar um cuidador. O projeto também é uma oportunidade didática de aplicar, de forma integrada, conteúdos de sistemas embarcados: aquisição de sinais com temporização determinística, processamento em tempo real, sistema operacional de tempo real (FreeRTOS), comunicação em rede, gerenciamento de energia e técnicas de confiabilidade como o *watchdog timer*.

Por se tratar de um dispositivo de segurança, a confiabilidade é tratada como requisito de primeira classe: um detector que trava silenciosamente dá falsa sensação de proteção, o que é pior do que não ter dispositivo algum. Por isso o firmware é supervisionado por *watchdog* com recuperação automática e aviso ao cuidador (RF12, RF13, RNF11).

## 1.3 Objetivos

### 1.3.1 Objetivo geral

Desenvolver um protótipo de dispositivo vestível, de baixo custo, usado na cintura, capaz de detectar quedas de pessoas idosas e notificar automaticamente um cuidador via Telegram, com mecanismos de cancelamento de falso alarme, acionamento manual de socorro e recuperação automática de falhas.

### 1.3.2 Objetivos específicos

1. Especificar requisitos funcionais e não funcionais mensuráveis, com rastreabilidade até o código e os testes ([03-requisitos.md](03-requisitos.md)).
2. Projetar o hardware (esquemático, pinagem, alimentação por bateria LiPo) com custo de componentes de até R$ 200 ([05-hardware.md](05-hardware.md), [08-bom-custos.md](08-bom-custos.md)).
3. Implementar firmware em tarefas FreeRTOS com aquisição a 100 Hz, algoritmo de detecção por limiares com verificação de inatividade e de mudança de orientação, janela de cancelamento e notificação com fila persistente ([06-firmware.md](06-firmware.md)).
4. Proteger o firmware com *Task Watchdog Timer* e supervisão por *heartbeats*, registrando a causa de cada reinício.
5. Validar o algoritmo com testes unitários automatizados e simulação com sinais sintéticos, e preparar o protocolo de testes físicos com voluntários ([07-testes.md](07-testes.md)).
6. Projetar um gabinete (*case*) paramétrico imprimível em 3D e documentar a montagem ([09-montagem.md](09-montagem.md)).
7. Produzir manual do usuário em linguagem simples e manual técnico para manutenção ([11-manual-usuario.md](11-manual-usuario.md), [12-manual-tecnico.md](12-manual-tecnico.md)).

## 1.4 Organização do documento

| Capítulo | Conteúdo |
|---|---|
| 2 – Escopo | O que está dentro e fora do projeto, premissas e restrições |
| 3 – Requisitos | RF01–RF13, RNF01–RNF12 e matriz de rastreabilidade |
| 4 – Arquitetura | Blocos de hardware, tarefas FreeRTOS, filas e diagramas UML |
| 5 – Hardware | Componentes, pinagem, alimentação e cálculos |
| 6 – Firmware | Módulos, máquina de estados, algoritmo, *watchdog*, parâmetros |
| 7 – Testes | Estratégia, testes automatizados, simulação e protocolo físico |
| 8 – BOM e custos | Lista de materiais e custo total |
| 9 – Montagem | Passo a passo de montagem do protótipo |
| 10 – Conclusão | Limitações, riscos residuais e trabalhos futuros |
| 11 – Manual do usuário | Para o idoso e o cuidador |
| 12 – Manual técnico | Para técnicos e mantenedores |
