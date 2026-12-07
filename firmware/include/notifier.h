/**
 * @file notifier.h
 * @brief Tarefa de Comunicação: Wi-Fi sob demanda, NTP, envio ao Telegram,
 *        reenvio com backoff (RF07, RF10, RNF02).
 */
#pragma once

namespace notifier {
void commTask(void* arg);
bool secretsConfigured();
}  // namespace notifier
