#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "MAIN";

extern "C" void app_main();

void app_main()
{
  // 2. Hello World na Serial Port
  // ESP-IDF konfiguruje domyślny UART0 automatycznie na pinach TX/RX przed uruchomieniem app_main
  printf("\n========================================\n");
  printf("Hello World z poziomu app_main w C++!\n");
  printf("========================================\n");

  // Alternatywny, ustrukturyzowany sposób logowania w ESP-IDF (z kolorowaniem składni w terminalu)
  ESP_LOGI(TAG, "Inicjalizacja udana. Witamy w świecie ESP-IDF.");

  uint32_t iteration = 0;

  // 3. Pętla główna wątku app_main
  while (true)
  {
    ESP_LOGI(TAG, "Iteracja pętli: %lu", iteration++);

    // W FreeRTOS nie wolno blokować procesora pustą pętlą (watchdog zresetuje układ).
    // vTaskDelay usypia obecny wątek na określoną liczbę ticków (1000ms / czas ticka).
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}
