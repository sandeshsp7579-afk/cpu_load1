#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_flash.h"          // Use esp_flash.h instead of deprecated esp_spi_flash.h
#include "esp_timer.h"
#include <esp_chip_info.h>
#include <inttypes.h>           // For PRIu32 macro for uint32_t formatting

static int idle_cnt = 0;

static void idle_task(void *parm)
{
    while(1)
    {
        int64_t now = esp_timer_get_time();  // time in microseconds
        vTaskDelay(pdMS_TO_TICKS(1000));     // delay 1 second
        int64_t now2 = esp_timer_get_time();

        idle_cnt += (now2 - now) / 1000;     // accumulate idle time in milliseconds
    }
}

static void mon_task(void *parm)
{
    while(1)
    {
        float new_cnt = (float)idle_cnt;

        // Compensate delay artifact for CPU usage estimation
        float cpu_percent = ((99.9f / 90.0f) * new_cnt) / 10.0f;
        printf("CPU Load: %.0f%%\n", 100 - cpu_percent);
        fflush(stdout);

        idle_cnt = 0;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main()
{
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);

    printf("ESP32, %d CPU cores, WiFi%s%s, silicon revision %d, ",
           chip_info.cores,
           (chip_info.features & CHIP_FEATURE_BT) ? "/BT" : "",
           (chip_info.features & CHIP_FEATURE_BLE) ? "/BLE" : "",
           chip_info.revision);

    uint32_t flash_size = 0;
    esp_flash_get_size(NULL, &flash_size);

    printf("%zuMB %s flash\n",
       spi_flash_get_chip_size() / (1024 * 1024),
       (chip_info.features & CHIP_FEATURE_EMB_FLASH) ? "embedded" : "external");

    xTaskCreate(idle_task, "idle_task", 4096, NULL, 0, NULL);
    xTaskCreate(mon_task, "mon_task", 4096, NULL, 5, NULL);

    printf("CPU Load Demo.\n");

    int cnt = 0;
    while(1)
    {
        if(++cnt % 10 == 0)
        {
            volatile int cnt_dummy = 0;
            printf(" work [[ ");
            fflush(stdout);

            for(int aa = 0; aa < 30000000; aa++)
            {
                cnt_dummy += 22;
            }

            printf(" ]] rest ");
            fflush(stdout);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));}