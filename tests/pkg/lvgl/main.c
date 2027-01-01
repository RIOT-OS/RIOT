/*
 * SPDX-FileCopyrightText: 2019 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       LVGL example application
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <inttypes.h>
#include <string.h>

#include "lvgl/lvgl.h"
#include "lvgl_riot.h"
#include "disp_dev.h"

#define CPU_LABEL_COLOR     "FF0000"
#define MEM_LABEL_COLOR     "0000FF"
#define CHART_POINT_NUM     100

/* Must be lower than LVGL_INACTIVITY_PERIOD_MS for autorefresh */
#define REFR_TIME           200

static lv_obj_t *win;
static lv_obj_t *chart;
static lv_chart_series_t * cpu_ser;
static lv_chart_series_t *mem_ser;
static lv_obj_t *info_label;
static lv_timer_t *refr_task;

static void sysmon_task(lv_timer_t *param)
{
    (void)param;

    /* Get CPU and memory information */
    uint8_t cpu_busy = 100 - lv_timer_get_idle();

    lv_mem_monitor_t mem_mon;
    lv_mem_monitor(&mem_mon);

    uint8_t mem_used_pct = mem_mon.used_pct;

    /* Add the CPU and memory data to the chart */
    lv_chart_set_next_value(chart, cpu_ser, cpu_busy);
    lv_chart_set_next_value(chart, mem_ser, mem_used_pct);

    /* Set the text info */
    lv_label_set_text_fmt(info_label,
                          "%s%s CPU: %d %%%s\n\n"
                          LV_TXT_COLOR_CMD"%s MEMORY: %d %%"LV_TXT_COLOR_CMD"\n"
                          "Total: %u bytes\n"
                          "Used: %u bytes\n"
                          "Free: %u bytes\n"
                          "Frag: %d %%",
                          LV_TXT_COLOR_CMD,
                          CPU_LABEL_COLOR,
                          cpu_busy,
                          LV_TXT_COLOR_CMD,
                          MEM_LABEL_COLOR,
                          mem_used_pct,
                          (unsigned)mem_mon.total_size,
                          (unsigned)(mem_mon.total_size - mem_mon.free_size),
                          (unsigned)mem_mon.free_size,
                          mem_mon.frag_pct);

    /* Force a wakeup of lvgl when each task is called: this ensures an activity
       is triggered and wakes up lvgl during the next LVGL_INACTIVITY_PERIOD ms */
    lvgl_wakeup();
}

void sysmon_create(void)
{
    int32_t hres = lv_display_get_horizontal_resolution(NULL);
    int32_t vres = lv_display_get_vertical_resolution(NULL);

    /* Create a window: a flex column with a title on top and a content area below */
    win = lv_obj_create(lv_screen_active());
    lv_obj_set_size(win, lv_pct(100), lv_pct(100));
    lv_obj_set_flex_flow(win, LV_FLEX_FLOW_COLUMN);
    /* The default padding of the theme is too large for small screens */
    lv_obj_set_style_pad_all(win, LV_DPX(4), 0);
    lv_obj_set_style_pad_row(win, LV_DPX(4), 0);

    lv_obj_t *title = lv_label_create(win);
    lv_label_set_text(title, "System monitor");

    lv_obj_t *cont = lv_obj_create(win);
    lv_obj_set_width(cont, lv_pct(100));
    lv_obj_set_flex_grow(cont, 1);
    lv_obj_set_style_pad_all(cont, LV_DPX(4), 0);
    lv_obj_set_style_pad_column(cont, LV_DPX(8), 0);
    lv_obj_set_style_border_width(cont, 0, 0);

    /* Make the window content responsive */
    lv_obj_set_layout(cont, LV_LAYOUT_FLEX);

    /* Create a chart with two data lines */
    chart = lv_chart_create(cont);
    lv_obj_set_size(chart, hres * 10L / 25, vres / 2);
    lv_obj_set_pos(chart, LV_DPI_DEF / 10, LV_DPI_DEF / 10);
    lv_chart_set_point_count(chart, CHART_POINT_NUM);
    lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
    cpu_ser = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_RED), LV_CHART_AXIS_PRIMARY_Y);
    mem_ser = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_BLUE), LV_CHART_AXIS_PRIMARY_Y);

    /* Set the data series to zero */
    uint16_t i;
    for (i = 0; i < CHART_POINT_NUM; i++) {
        lv_chart_set_next_value(chart, cpu_ser, 0);
        lv_chart_set_next_value(chart, mem_ser, 0);
    }

    /* Create a label for the details of Memory and CPU usage */
    info_label = lv_label_create(cont);
    lv_label_set_recolor(info_label, true);

    /* Create the task used to refresh the chart and label */
    refr_task = lv_timer_create(sysmon_task, REFR_TIME, NULL);
}

int main(void)
{
    /* Enable backlight */
    disp_dev_backlight_on();

    /* Create the system monitor widget */
    sysmon_create();

    lvgl_run();

    return 0;
}
