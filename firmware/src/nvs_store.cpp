#include "nvs_store.h"

bool NvsStore::begin(const char* ns) {
    mtx_ = xSemaphoreCreateMutex();
    return prefs_.begin(ns, false);
}

bool NvsStore::load(const char* key, void* buf, size_t len) {
    xSemaphoreTake(mtx_, portMAX_DELAY);
    bool ok = prefs_.isKey(key) && prefs_.getBytesLength(key) == len && prefs_.getBytes(key, buf, len) == len;
    xSemaphoreGive(mtx_);
    return ok;
}

bool NvsStore::save(const char* key, const void* buf, size_t len) {
    xSemaphoreTake(mtx_, portMAX_DELAY);
    bool ok = prefs_.putBytes(key, buf, len) == len;
    xSemaphoreGive(mtx_);
    return ok;
}

bool NvsStore::erase(const char* key) {
    xSemaphoreTake(mtx_, portMAX_DELAY);
    bool ok = !prefs_.isKey(key) || prefs_.remove(key);
    xSemaphoreGive(mtx_);
    return ok;
}
