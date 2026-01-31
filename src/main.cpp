#include <Arduino.h>
#include <SPI.h>
#include <lvgl.h>
#include <TFT_eSPI.h>

/*  TFT  */
TFT_eSPI tft;

/*  LVGL OBJECTS  */
lv_obj_t *label_temp;
lv_obj_t *label_hum;

lv_obj_t *temp_arc;

lv_obj_t *chart;
lv_chart_series_t *chart_series;


/*  LVGL TICK (v9)  */
uint32_t my_tick_cb(void)
{
  return millis();
}

/*  DISPLAY FLUSH  */
void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
  uint32_t w = area->x2 - area->x1 + 1;
  uint32_t h = area->y2 - area->y1 + 1;

  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.pushColors((uint16_t *)px_map, w * h, true);
  tft.endWrite();

  lv_display_flush_ready(disp);
}

/*  DASHBOARD UI  */
void create_dashboard_screen()
{
  lv_obj_t *screen = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
  lv_scr_load(screen);

  /* ───── Sensor name (TOP CENTER) ───── */
  lv_obj_t *title = lv_label_create(screen);
  lv_label_set_text(title, "DHT11");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_22, 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

  /* ───── Sensor values ───── */
  label_temp = lv_label_create(screen);
  lv_label_set_text(label_temp, "Temp: --.- C");
  lv_obj_set_style_text_font(label_temp, &lv_font_montserrat_20, 0);
  lv_obj_align(label_temp, LV_ALIGN_TOP_LEFT, 20, 50);

  label_hum = lv_label_create(screen);
  lv_label_set_text(label_hum, "Hum : -- %");
  lv_obj_set_style_text_font(label_hum, &lv_font_montserrat_20, 0);
  lv_obj_align(label_hum, LV_ALIGN_TOP_LEFT, 20, 80);

  /* ───── Temperature Gauge (ARC) ───── */
  temp_arc = lv_arc_create(screen);
  lv_obj_set_size(temp_arc, 110, 110);
  lv_obj_align(temp_arc, LV_ALIGN_BOTTOM_LEFT, 10, -10);

  lv_arc_set_range(temp_arc, 0, 50);      // 0–50 °C
  lv_arc_set_value(temp_arc, 0);
  lv_arc_set_rotation(temp_arc, 135);
  lv_arc_set_bg_angles(temp_arc, 0, 270);

  lv_obj_remove_style(temp_arc, NULL, LV_PART_KNOB); // remove knob

  /* ───── Temperature Graph (FIXED) ───── */
  chart = lv_chart_create(screen);
  lv_obj_set_size(chart, 110, 110);
  lv_obj_align(chart, LV_ALIGN_BOTTOM_RIGHT, -10, -10);

  lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
  lv_chart_set_point_count(chart, 20);   // fixed buffer
  lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 50);

  chart_series = lv_chart_add_series(
    chart,
    lv_palette_main(LV_PALETTE_BLUE),
    LV_CHART_AXIS_PRIMARY_Y
  );

  for (int i = 0; i < 20; i++) {
    lv_chart_set_next_value(chart, chart_series, 0);
  }
}

/*  UPDATE DASHBOARD  */
void update_dashboard(float temp, float hum)
{
  char buf[32];

  snprintf(buf, sizeof(buf), "Temp: %.1f C", temp);
  lv_label_set_text(label_temp, buf);

  snprintf(buf, sizeof(buf), "Hum : %.0f %%", hum);
  lv_label_set_text(label_hum, buf);

  lv_arc_set_value(temp_arc, temp);
  lv_chart_set_next_value(chart, chart_series, temp);
}

/*  LVGL TIMER  */
void sensor_timer_cb(lv_timer_t * timer)
{
  // Fake data for now
  float temp = random(200, 350) / 10.0;  // 20.0–35.0
  float hum  = random(40, 80);           // 40–80 %

  update_dashboard(temp, hum);
}


void setup()
{
  Serial.begin(115200);
  Serial.println("Starting CYD Dashboard (LVGL v9)");

  /* TFT */
  tft.init();
  tft.setRotation(1);   // adjust if needed
  

  /* LVGL */
  lv_init();
  lv_tick_set_cb(my_tick_cb);

  static lv_color_t draw_buf[240 * 40];

  lv_display_t *disp = lv_display_create(320, 240);
  lv_display_set_flush_cb(disp, my_disp_flush);
  lv_display_set_buffers(
    disp,
    draw_buf,
    NULL,
    sizeof(draw_buf),
    LV_DISPLAY_RENDER_MODE_PARTIAL
  );

  /* UI */
  create_dashboard_screen();

  /* Timer for sensor updates */
  lv_timer_create(sensor_timer_cb, 1000, NULL);

  Serial.println("Dashboard ready");
  LV_LOG_INFO("Current Millis: %d\n", millis());
  LV_LOG_WARN("Done Setup!");
}


void loop()
{
  lv_timer_handler();
  delay(5);
}
