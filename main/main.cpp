#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_sh1107.h"
#include "esp_lcd_panel_ops.h"
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "lvgl.h"
#include "esp_lvgl_port.h"

static const char *TAG = "main_app";

// Definicje pinów I2C dla LilyGO T-TWR Plus
#define I2C_HOST_NUM              I2C_NUM_0
#define PIN_NUM_SDA               8
#define PIN_NUM_SCL               9
#define LCD_PIXEL_CLOCK_HZ        (400 * 1000) // 400kHz i2c
#define LCD_I2C_ADDRESS           0x3C

// Rozdzielczość ekranu OLED w LilyGO
#define LCD_H_RES                 128
#define LCD_V_RES                 64


void create_hello_world_ui(lv_disp_t *disp)
{
    // Pobieramy aktywny ekran (obiekt nadrzędny) przypisany do naszego wyświetlacza
    lv_obj_t *scr = lv_disp_get_scr_act(disp);

    // Tworzymy obiekt etykiety tekstowej (Label)
    lv_obj_t *labelUL = lv_label_create(scr);
    lv_obj_t *labelUR = lv_label_create(scr);
    lv_obj_t *labelC = lv_label_create(scr);
    lv_obj_t *labelDL = lv_label_create(scr);
    lv_obj_t *labelDR = lv_label_create(scr);

    // Ustawiamy treść tekstu
    lv_label_set_text(labelUL, "TL");
    lv_label_set_text(labelUR, "TR");
    lv_label_set_text(labelC, "SP5YAM");
    lv_label_set_text(labelDL, "BL");
    lv_label_set_text(labelDR, "BR");

    // Ponieważ ekran jest czarno-biały, wymuszamy kolor tekstu na biały
    lv_obj_set_style_text_color(labelUL, lv_color_black(), 0);
    lv_obj_set_style_text_color(labelUR, lv_color_black(), 0);
    lv_obj_set_style_text_color(labelC, lv_color_black(), 0);
    lv_obj_set_style_text_color(labelDL, lv_color_black(), 0);
    lv_obj_set_style_text_color(labelDR, lv_color_black(), 0);

    // Możemy opcjonalnie powiększyć czcionkę na nieco bardziej czytelną (wbudowaną w LVGL)
    lv_obj_set_style_text_font(labelUL, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_font(labelUR, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_font(labelC, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_font(labelDL, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_font(labelDR, &lv_font_montserrat_14, 0);

    // Wyrównujemy tekst idealnie do środka ekranu
    lv_obj_align(labelUL, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_align(labelUR, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_align(labelC, LV_ALIGN_CENTER, 0, 0);
    lv_obj_align(labelDL, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_align(labelDR, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
}


extern "C" void app_main(void) {
    vTaskDelay(pdMS_TO_TICKS(10));


    ESP_LOGI(TAG, "Inicjalizacja nowej magistrali I2C (Master Bus)...");
    i2c_master_bus_handle_t bus_handle;

    // Zapobiegamy błędowi 'missing initializer' poprzez czyszczenie struktury {}
    i2c_master_bus_config_t bus_config = {};
    bus_config.i2c_port = I2C_NUM_0;
    bus_config.sda_io_num = GPIO_NUM_8;
    bus_config.scl_io_num = GPIO_NUM_9;
    bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_config.glitch_ignore_cnt = 7;
    bus_config.flags.enable_internal_pullup = true;

    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus_handle));

    ESP_LOGI(TAG, "Instalowanie panelu IO sterownika ekranu...");
    esp_lcd_panel_io_handle_t io_handle = NULL;

    // Inicjalizacja struktury zerami dla ESP-IDF v6.0 (brak błędu on_color_trans_done)
    esp_lcd_panel_io_i2c_config_t io_config = {};
    io_config.dev_addr = LCD_I2C_ADDRESS;
    io_config.scl_speed_hz = LCD_PIXEL_CLOCK_HZ;
    io_config.control_phase_bytes = 1;
    io_config.lcd_cmd_bits = 8;
    io_config.lcd_param_bits = 8;
    io_config.dc_bit_offset = 6;
    io_config.flags.disable_control_phase = 1;

    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(bus_handle, &io_config, &io_handle));

    ESP_LOGI(TAG, "Instalowanie sterownika kontrolera SSD1306...");
    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_panel_sh1107_config_t sh1107_config = {
        .contrast = 128,
        .offset = 0,
    };

    // Inicjalizacja struktury zerami (brak missing initializer dla pól v6.0 jak rgb_ele_order)
    esp_lcd_panel_dev_config_t panel_config = {};
    panel_config.bits_per_pixel = 1;
    panel_config.reset_gpio_num = GPIO_NUM_NC;
    panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    panel_config.vendor_config = &sh1107_config;

    ESP_ERROR_CHECK(esp_lcd_new_panel_sh1107(io_handle, &panel_config, &panel_handle));


    esp_lcd_panel_set_gap(panel_handle, 2,0);
    // Budzimy kontroler ekranu OLED
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_handle, true));

    ESP_LOGI(TAG, "Inicjalizacja oficjalnego portu LVGL...");
    const lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    lvgl_port_init(&lvgl_cfg);

    // Konfiguracja wyświetlacza w esp_lvgl_port
    lvgl_port_display_cfg_t disp_cfg = {};
    disp_cfg.io_handle = io_handle;
    disp_cfg.panel_handle = panel_handle;
    disp_cfg.buffer_size = LCD_H_RES * LCD_V_RES;
    disp_cfg.double_buffer = true;
    disp_cfg.hres = LCD_H_RES; // width
    disp_cfg.vres = LCD_V_RES; // height
    disp_cfg.monochrome = true;
    disp_cfg.rotation.swap_xy = false;
    disp_cfg.rotation.mirror_x = false;
    disp_cfg.rotation.mirror_y = false;

    lv_disp_t *disp = lvgl_port_add_disp(&disp_cfg);

    /* Brak rotacji ekranu */
    lv_disp_set_rotation(disp, LV_DISP_ROT_180);

    ESP_LOGI(TAG, "Rysowanie interfejsu Hello World...");

    // WAŻNE: Kiedy ręcznie modyfikujemy widgety LVGL w wątku głównym,
    // zaleca się zabezpieczenie pamięci mutexem portu, aby system operacyjny
    // nie próbował odświeżać ekranu w trakcie tworzenia obiektu.
    lvgl_port_lock(0);
    create_hello_world_ui(disp);
    lvgl_port_unlock();

    ESP_LOGI(TAG, "Program działa stabilnie. Koniec app_main.");


    ESP_LOGI(TAG, "Wejscie w główną pętlę aplikacji.");
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}