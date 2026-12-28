#include <esp_ipc.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

extern "C" esp_err_t __real_esp_ipc_call_blocking(uint32_t cpu_id, esp_ipc_func_t func, void *arg);

// Same-core calls run on the caller's stack; attaching a GPIO interrupt can overflow the 1 KB ipc1 stack (GM-324).
extern "C" esp_err_t __wrap_esp_ipc_call_blocking(uint32_t cpu_id, esp_ipc_func_t func, void *arg) {
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING && xTaskGetAffinity(nullptr) == static_cast<BaseType_t>(cpu_id)) {
        func(arg);
        return ESP_OK;
    }
    return __real_esp_ipc_call_blocking(cpu_id, func, arg);
}
