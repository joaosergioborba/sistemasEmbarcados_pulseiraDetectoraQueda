/**
 * @file nvs_store.h
 * @brief Implementação de fd::IKeyValueStore sobre NVS (Preferences), thread-safe.
 */
#pragma once
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "event_queue.h"

class NvsStore : public fd::IKeyValueStore {
public:
    bool begin(const char* ns);
    bool load(const char* key, void* buf, size_t len) override;
    bool save(const char* key, const void* buf, size_t len) override;
    bool erase(const char* key) override;

private:
    Preferences prefs_;
    SemaphoreHandle_t mtx_ = nullptr;
};
