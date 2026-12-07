# 2. Escopo

## 2.1 Dentro do escopo

1. Dispositivo vestível na cintura, alimentado por bateria LiPo recarregável via USB.
2. Leitura de acelerômetro e giroscópio (MPU6050) a 100 Hz.
3. Algoritmo de detecção de quedas por limiares: magnitude do vetor de aceleração (SVM), mudança de orientação estimada por filtro complementar e verificação de inatividade pós-impacto.
4. Janela de cancelamento de 20 s (configurável) com alarme sonoro, luminoso e vibratório.
5. Botão "Estou bem" (CANCELAR) e botão SOS.
6. Notificação de um ou mais cuidadores via bot do Telegram, usando a rede Wi-Fi doméstica, com data/hora obtida por NTP.
7. Fila persistente de eventos (memória NVS) com reenvio automático quando a rede volta.
8. Monitoramento e aviso de bateria fraca.
9. *Watchdog timer* com supervisão das tarefas críticas, registro da causa de reinício e aviso ao cuidador.
10. Modo de depuração com fluxo de dados brutos pela serial para calibração.
11. Testes unitários automatizados, simulador com sinais sintéticos e protocolo de testes físicos com voluntários adultos jovens.
12. Gabinete paramétrico (OpenSCAD), esquemático, BOM, manuais do usuário e técnico.

## 2.2 Fora do escopo (trabalhos futuros)

| Item | Motivo da exclusão |
|---|---|
| Comunicação celular (GSM/4G) ou LoRa | Custo e complexidade; uso previsto é doméstico com Wi-Fi |
| Localização por GPS | Uso doméstico; consumo de energia elevado |
| Aplicativo móvel próprio | O Telegram atende ao requisito de notificação sem custo de desenvolvimento |
| Aprendizado de máquina embarcado (TinyML) | Exige base de dados rotulada e validação que não cabem no prazo |
| Validação clínica com idosos | Exige aprovação em Comitê de Ética em Pesquisa (CEP) e estudo prolongado |
| Certificação (ANVISA, ANATEL, INMETRO) | O protótipo é acadêmico e não será comercializado |
| Placa de circuito impresso (PCB) própria | O protótipo usa módulos e placa perfurada |
| Prevenção de quedas | O sistema apenas detecta e notifica |

## 2.3 Premissas

1. A residência possui rede Wi-Fi 2,4 GHz com acesso à Internet na área em que o idoso circula.
2. O cuidador possui *smartphone* com Telegram instalado e acesso à Internet.
3. O dispositivo é usado na cintura, preso ao cinto ou cós, na posição descrita no manual (eixo X do sensor apontando para cima).
4. O idoso é capaz de pressionar um botão para cancelar falsos alarmes ou pedir ajuda (quando consciente).
5. A bateria é recarregada diariamente (por exemplo, durante a noite).

## 2.4 Restrições

| Tipo | Restrição |
|---|---|
| Custo | Componentes até R$ 200 (RNF07) |
| Hardware | ESP32 DevKit 30 pinos, MPU6050, LiPo 3,7 V 1000–1500 mAh, TP4056 com proteção |
| Firmware | PlatformIO, framework Arduino sobre ESP-IDF, FreeRTOS, C++ |
| Segurança da informação | Credenciais (SSID, senha, token, chat_id) fora do repositório (`secrets.h`) |
| Ética | Testes físicos apenas com voluntários adultos jovens, sobre colchão/tatame; nunca com idosos |
| Prazo | Um semestre letivo |

## 2.5 Partes interessadas

| Parte interessada | Interesse |
|---|---|
| Idoso (usuário) | Ser socorrido rapidamente; dispositivo confortável e com poucos alarmes falsos |
| Cuidador/familiar | Ser avisado de forma confiável e com informação clara |
| Equipe de desenvolvimento | Calibrar, depurar e manter o sistema |
| Professor/avaliador | Verificar requisitos, qualidade de engenharia e documentação |
