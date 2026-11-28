#include <lvgl.h>

#if LV_USE_STDLIB_MALLOC == LV_STDLIB_CUSTOM
#include <esp_heap_caps.h>
#include <esp_log.h>

namespace {
constexpr const char* tag = "LVGL-MEM";
constexpr uint32_t externalCaps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
uint32_t memoryCaps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
}

void lv_mem_init(void) {
    // Keep Wi-Fi, UART and DMA allocations out of competition with cached UI objects.
    memoryCaps = heap_caps_get_total_size(externalCaps) > 0
        ? externalCaps : MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    ESP_LOGI(tag, "Using %s for LVGL allocations",
        memoryCaps == externalCaps ? "PSRAM" : "internal RAM (no PSRAM available)");
}

void lv_mem_deinit(void) {}

lv_mem_pool_t lv_mem_add_pool(void*, size_t) {
    ESP_LOGW(tag, "Adding LVGL memory pools is not supported by the ESP heap allocator");
    return nullptr;
}

void lv_mem_remove_pool(lv_mem_pool_t) {
    ESP_LOGW(tag, "Removing LVGL memory pools is not supported by the ESP heap allocator");
}

void* lv_malloc_core(size_t size) {
    void* memory = heap_caps_malloc(size, memoryCaps);
    if (!memory && size > 0) ESP_LOGE(tag, "Allocation failed: %u bytes", static_cast<unsigned>(size));
    return memory;
}

void* lv_realloc_core(void* memory, size_t size) {
    void* resized = heap_caps_realloc(memory, size, memoryCaps);
    if (!resized && size > 0) ESP_LOGE(tag, "Reallocation failed: %u bytes", static_cast<unsigned>(size));
    return resized;
}

void lv_free_core(void* memory) {
    heap_caps_free(memory);
}

void lv_mem_monitor_core(lv_mem_monitor_t* monitor) {
    multi_heap_info_t info = {};
    heap_caps_get_info(&info, memoryCaps);
    *monitor = {};
    monitor->total_size = heap_caps_get_total_size(memoryCaps);
    monitor->free_size = info.total_free_bytes;
    monitor->free_biggest_size = info.largest_free_block;
    monitor->free_cnt = info.free_blocks;
    monitor->used_cnt = info.allocated_blocks;
    if (monitor->total_size > 0) {
        monitor->max_used = monitor->total_size - info.minimum_free_bytes;
        monitor->used_pct = 100 - 100 * monitor->free_size / monitor->total_size;
    }
    if (monitor->free_size > 0) {
        monitor->frag_pct = 100 - 100 * monitor->free_biggest_size / monitor->free_size;
    }
}

lv_result_t lv_mem_test_core(void) {
    return heap_caps_check_integrity(memoryCaps, true) ? LV_RESULT_OK : LV_RESULT_INVALID;
}
#endif
