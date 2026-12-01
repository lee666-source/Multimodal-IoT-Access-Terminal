#include "./lvgl.h"
#include "./examples/porting/lv_port_disp.h"
#include "./examples/porting/lv_port_indev.h"
#include "app_lvgl.h"
#include "./debug/debug.h"
#include <stdio.h>
#include <string.h>
#include "main.h"
//freertos
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"


Password_Msg_def password_Msg=
{
	.password = "123456" ,   	 //可以在这里修改密码
	.success  = 0x01    ,
	.fail     = 0x00   
};

//LCD队列
static QueueHandle_t g_xLCD_Queue;
//外部获取LCD句柄函数
QueueHandle_t GetQueueLCD(void)
{
	return g_xLCD_Queue;
}


//pv
static uint8_t app_lvgl_flag = 0;
/********************* 门锁界面 *********************/

static uint8_t pwd_len = 0;             // 已输入长度
static lv_obj_t *pwd_label = NULL;      // 密码显示标签
static bool    pwd_visible = false;      // 是否明文显示密码

// 更新密码显示
static void update_pwd_display(void)
{
    char text[PWD_MAX_LEN + 1];
    if (pwd_visible)
    {
        // 明文模式：显示实际数字
        memcpy(text, password_Msg.pwd_buf, pwd_len);
        text[pwd_len] = '\0';
    }
    else
    {
        // 密文模式：显示为星号
        for (int i = 0; i < pwd_len; i++) text[i] = '*';
        text[pwd_len] = '\0';
    }
    lv_label_set_text(pwd_label, text);
}

// 切换密码明/密文显示
static void toggle_visible_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    pwd_visible = !pwd_visible;
    update_pwd_display();
}

// ============ 按键事件处理 ============

// 数字键回调
static void num_key_cb(lv_event_t *e)
{
    uint8_t num = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    if (pwd_len < PWD_MAX_LEN)
    {
        password_Msg.pwd_buf[pwd_len++] = '0' + num;
        update_pwd_display();
    }
}

// 退格键回调（删除最后一位）
static void backspace_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (pwd_len > 0)
    {
        pwd_len--;
        password_Msg.pwd_buf[pwd_len] = '\0';
        update_pwd_display();
    }
}

// 清空键回调（清空所有输入）
static void clear_all_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    pwd_len = 0;
    memset(password_Msg.pwd_buf, 0, sizeof(password_Msg.pwd_buf));
    update_pwd_display();
}

// 确认键回调  ////===================================================================================================================================
static void confirm_cb(lv_event_t *e)
{
    LV_UNUSED(e);

    // TODO: 在这里添加密码验证逻辑
    // 例如：if (strcmp(password_Msg.pwd_buf, "123456") == 0) { 开门... }
		
		//直接将密码发送到队列里
		xQueueSend(g_xLCD_Queue,&password_Msg,0);
		

	
    pwd_len = 0;
    memset(password_Msg.pwd_buf, 0, sizeof(password_Msg.pwd_buf));
    update_pwd_display();
}

// ============ 创建单个按键 ============
static lv_obj_t *create_btn(lv_obj_t *parent, const char *text,
                             lv_color_t color, lv_color_t text_color,
                             int32_t w, int32_t h)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_style_bg_color(btn, color, 0);
    lv_obj_set_style_radius(btn, 6, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);      // 去掉阴影省资源

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    lv_obj_set_style_text_color(label, text_color, 0);

    return btn;
}

// ============ 更新时间显示（每秒调用） ============
static lv_obj_t *time_label = NULL;
static void update_time_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    // 简单演示：固定日期 + 递增秒数（实际应读RTC）
    // 这里用一个静态计数器模拟时间变化
    static uint32_t sec = 0;
    sec++;
    uint8_t h = (sec / 3600) % 24;
    uint8_t m = (sec / 60) % 60;
    uint8_t s = sec % 60;

    char buf[32];
    snprintf(buf, sizeof(buf), "2026-08-03  %02d:%02d:%02d", h, m, s);
    lv_label_set_text(time_label, buf);
}

// ============ 主界面构建 ============
static void My_lvgl_demo(void)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x1A1A2E), 0); // 深色背景
    lv_obj_set_style_pad_all(screen, 0, 0);

    // 初始化密码
    memset(password_Msg.pwd_buf, 0, sizeof(password_Msg.pwd_buf));
    pwd_len = 0;

    // ============ 顶部：日期时间 ============
    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_set_size(header, 240, 65);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(0x16213E), 0);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_pad_all(header, 0, 0);
    lv_obj_set_style_border_width(header, 0, 0);

    // 时间文本
    time_label = lv_label_create(header);
    lv_label_set_text(time_label, "2026-08-03  00:00:00");
    lv_obj_center(time_label);
    lv_obj_set_style_text_color(time_label, lv_color_hex(0xFFFFFF), 0);
    static lv_style_t style_time_font;
    lv_style_init(&style_time_font);
    lv_style_set_text_font(&style_time_font, &lv_font_montserrat_14);
    lv_obj_add_style(time_label, &style_time_font, 0);

    // 创建定时器每秒更新时间
    lv_timer_create(update_time_cb, 1000, NULL);

    // ============ 密码显示行 ============
    lv_obj_t *pwd_row = lv_obj_create(screen);
    lv_obj_set_size(pwd_row, 240, 50);
    lv_obj_align_to(pwd_row, header, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(pwd_row, lv_color_hex(0x0F3460), 0);
    lv_obj_set_style_radius(pwd_row, 0, 0);
    lv_obj_set_style_pad_all(pwd_row, 8, 0);
    lv_obj_set_style_border_width(pwd_row, 0, 0);

    // 密码显示（圆点）
    pwd_label = lv_label_create(pwd_row);
    lv_label_set_text(pwd_label, "");
    lv_obj_align(pwd_label, LV_ALIGN_LEFT_MID, 10, 0);
    lv_obj_set_style_text_color(pwd_label, lv_color_hex(0x00FF88), 0);

    // ============ 数字键盘 ============
    lv_obj_t *keypad = lv_obj_create(screen);
    lv_obj_set_size(keypad, 240, 205);
    lv_obj_align_to(keypad, pwd_row, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(keypad, lv_color_hex(0x1A1A2E), 0);
    lv_obj_set_style_radius(keypad, 0, 0);
    lv_obj_set_style_pad_all(keypad, 5, 0);
    lv_obj_set_style_border_width(keypad, 0, 0);

    // 使用5行×4列的网格布局
    // 按钮大小
    const int32_t bw = 52;   // 按钮宽
    const int32_t bh = 44;   // 按钮高
    const int32_t gap = 5;   // 间距
    const int32_t col_w = 57; // 列宽 = bw + gap
    const int32_t row_h = 49; // 行高 = bh + gap

    lv_color_t c_num  = lv_color_hex(0xFFFFFF);  // 数字按钮底色
    lv_color_t t_num  = lv_color_hex(0x1A1A2E);  // 数字文字色
    lv_color_t c_func = lv_color_hex(0xE94560);  // 功能键底色
    lv_color_t t_func = lv_color_hex(0xFFFFFF);  // 功能键文字色
    lv_color_t c_conf = lv_color_hex(0x00C853);  // 确认键底色

    // 给 keypad 用绝对定位的子对象
    lv_obj_set_layout(keypad, LV_LAYOUT_NONE);

    // ---- 第1行: [1] [2] [3] [退格] ----
    lv_obj_t *btn;

    btn = create_btn(keypad, "1", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 0 * col_w, 0 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)1);

    btn = create_btn(keypad, "2", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 1 * col_w, 0 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)2);

    btn = create_btn(keypad, "3", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 2 * col_w, 0 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)3);

    // 3的右边：退格键（Ctrl+Z 风格）
    btn = create_btn(keypad, LV_SYMBOL_BACKSPACE, c_func, t_func, bw, bh);
    lv_obj_set_pos(btn, 3 * col_w, 0 * row_h);
    lv_obj_add_event_cb(btn, backspace_cb, LV_EVENT_CLICKED, NULL);

    // ---- 第2行: [4] [5] [6] [清空] ----
    btn = create_btn(keypad, "4", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 0 * col_w, 1 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)4);

    btn = create_btn(keypad, "5", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 1 * col_w, 1 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)5);

    btn = create_btn(keypad, "6", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 2 * col_w, 1 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)6);

    // 6的右边：清空键（Ctrl+Z 风格，清空所有输入）
    btn = create_btn(keypad, "C", c_func, t_func, bw, bh);
    lv_obj_set_pos(btn, 3 * col_w, 1 * row_h);
    lv_obj_add_event_cb(btn, clear_all_cb, LV_EVENT_CLICKED, NULL);

    // ---- 第3行: [7] [8] [9] [明/密] ----
    btn = create_btn(keypad, "7", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 0 * col_w, 2 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)7);

    btn = create_btn(keypad, "8", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 1 * col_w, 2 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)8);

    btn = create_btn(keypad, "9", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 2 * col_w, 2 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)9);

    // 9的右边：明/密文切换键
    c_func = lv_color_hex(0xF39C12);  // 橙色，区分于其他功能键
    btn = create_btn(keypad, LV_SYMBOL_EYE_OPEN, c_func, t_func, bw, bh);
    lv_obj_set_pos(btn, 3 * col_w, 2 * row_h);
    lv_obj_add_event_cb(btn, toggle_visible_cb, LV_EVENT_CLICKED, NULL);

    // ---- 第4行: [*] [0] [#] [确认✓] ----
    btn = create_btn(keypad, "*", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 0 * col_w, 3 * row_h);
    // * 键暂不绑定功能

    btn = create_btn(keypad, "0", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 1 * col_w, 3 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)0);

    btn = create_btn(keypad, "#", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 2 * col_w, 3 * row_h);
    // # 键暂不绑定功能

    // 右下角：确认键
    btn = create_btn(keypad, LV_SYMBOL_OK, c_conf, t_func, bw, bh);
    lv_obj_set_pos(btn, 3 * col_w, 3 * row_h);
    lv_obj_add_event_cb(btn, confirm_cb, LV_EVENT_CLICKED, NULL);
}

// ============ LVGL 任务 ============
static void app_lvgl(void *pvParameters)
{
		//创建LCD队列
		g_xLCD_Queue = xQueueCreate(LCD_QUEUE_DEPTH, sizeof(password_Msg));
		LOG_INFO("Step 0: LCD Queue...");
	
	
    TickType_t tick = xTaskGetTickCount();
    app_lvgl_flag = 1;

    LOG_INFO("Step 1: screen...");
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x1A1A2E), 0);
    lv_obj_set_style_pad_all(screen, 0, 0);
    LOG_INFO("Step 1 OK");

    LOG_INFO("Step 2: header...");
    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_set_size(header, 240, 65);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(0x16213E), 0);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_pad_all(header, 0, 0);
    lv_obj_set_style_border_width(header, 0, 0);
    time_label = lv_label_create(header);
    lv_label_set_text(time_label, "2026-08-04  00:00:00");
    lv_obj_center(time_label);
    lv_obj_set_style_text_color(time_label, lv_color_hex(0xFFFFFF), 0);
    lv_timer_create(update_time_cb, 1000, NULL);
    LOG_INFO("Step 2 OK");

    LOG_INFO("Step 3: password row...");
    lv_obj_t *pwd_row = lv_obj_create(screen);
    lv_obj_set_size(pwd_row, 240, 50);
    lv_obj_align_to(pwd_row, header, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(pwd_row, lv_color_hex(0x0F3460), 0);
    lv_obj_set_style_radius(pwd_row, 0, 0);
    lv_obj_set_style_pad_all(pwd_row, 8, 0);
    lv_obj_set_style_border_width(pwd_row, 0, 0);
    pwd_label = lv_label_create(pwd_row);
    lv_label_set_text(pwd_label, "");
    lv_obj_align(pwd_label, LV_ALIGN_LEFT_MID, 10, 0);
    lv_obj_set_style_text_color(pwd_label, lv_color_hex(0x00FF88), 0);
    lv_obj_set_style_text_font(pwd_label, &lv_font_montserrat_20, 0);
    LOG_INFO("Step 3 OK");

    LOG_INFO("Step 4: keypad...");
    lv_obj_t *keypad = lv_obj_create(screen);
    lv_obj_set_size(keypad, 240, 205);
    lv_obj_align_to(keypad, pwd_row, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(keypad, lv_color_hex(0x1A1A2E), 0);
    lv_obj_set_style_radius(keypad, 0, 0);
    lv_obj_set_style_pad_all(keypad, 5, 0);
    lv_obj_set_style_border_width(keypad, 0, 0);
    lv_obj_set_layout(keypad, LV_LAYOUT_NONE);
    LOG_INFO("Step 4 OK");

    LOG_INFO("Step 5: buttons...");
    const int32_t bw = 52, bh = 44, col_w = 57, row_h = 49;
    lv_color_t c_num = lv_color_hex(0xFFFFFF), t_num = lv_color_hex(0x1A1A2E);
    lv_color_t c_func = lv_color_hex(0xE94560), t_func = lv_color_hex(0xFFFFFF);
    lv_color_t c_conf = lv_color_hex(0x00C853);
    lv_obj_t *btn;

    // Row 1: 1 2 3 Backspace
    btn = create_btn(keypad, "1", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 0, 0);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)1);
    LOG_INFO("Btn 1 OK");

    btn = create_btn(keypad, "2", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 1 * col_w, 0);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)2);
    btn = create_btn(keypad, "3", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 2 * col_w, 0);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)3);
    btn = create_btn(keypad, LV_SYMBOL_BACKSPACE, c_func, t_func, bw, bh);
    lv_obj_set_pos(btn, 3 * col_w, 0);
    lv_obj_add_event_cb(btn, backspace_cb, LV_EVENT_CLICKED, NULL);

    // Row 2: 4 5 6 C
    btn = create_btn(keypad, "4", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 0, 1 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)4);
    btn = create_btn(keypad, "5", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 1 * col_w, 1 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)5);
    btn = create_btn(keypad, "6", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 2 * col_w, 1 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)6);
    btn = create_btn(keypad, "C", c_func, t_func, bw, bh);
    lv_obj_set_pos(btn, 3 * col_w, 1 * row_h);
    lv_obj_add_event_cb(btn, clear_all_cb, LV_EVENT_CLICKED, NULL);

    // Row 3: 7 8 9 Eye
    btn = create_btn(keypad, "7", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 0, 2 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)7);
    btn = create_btn(keypad, "8", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 1 * col_w, 2 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)8);
    btn = create_btn(keypad, "9", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 2 * col_w, 2 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)9);
    c_func = lv_color_hex(0xF39C12);
    btn = create_btn(keypad, LV_SYMBOL_EYE_OPEN, c_func, t_func, bw, bh);
    lv_obj_set_pos(btn, 3 * col_w, 2 * row_h);
    lv_obj_add_event_cb(btn, toggle_visible_cb, LV_EVENT_CLICKED, NULL);

    // Row 4: * 0 # OK
    btn = create_btn(keypad, "*", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 0, 3 * row_h);
    btn = create_btn(keypad, "0", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 1 * col_w, 3 * row_h);
    lv_obj_add_event_cb(btn, num_key_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)0);
    btn = create_btn(keypad, "#", c_num, t_num, bw, bh);
    lv_obj_set_pos(btn, 2 * col_w, 3 * row_h);
    btn = create_btn(keypad, LV_SYMBOL_OK, c_conf, t_func, bw, bh);
    lv_obj_set_pos(btn, 3 * col_w, 3 * row_h);
    lv_obj_add_event_cb(btn, confirm_cb, LV_EVENT_CLICKED, NULL);
    LOG_INFO("Step 5 OK - all buttons created");

    memset(password_Msg.pwd_buf, 0, sizeof(password_Msg.pwd_buf));
    pwd_len = 0;

    LOG_INFO("Door Lock UI ready!");

    while (app_lvgl_flag)            //app_lvgl_flag==1 循环执行
    {
			lv_timer_handler();
			 vTaskDelay(pdMS_TO_TICKS(5)); // 固定阻塞等待
			
    }
    app_lvgl_flag = 0;
    vTaskDelete(NULL);
}

uint8_t app_lvgl_start(void)
{
    if (app_lvgl_flag)
    {
        LOG_WARN("App lvgl already running");
        return 1;
    }
    else
    {
        if (xTaskCreate(app_lvgl, "app_lvgl", 2048 + 1024, NULL, 5, NULL) != pdPASS)
        {
            LOG_ERROR("Failed to create app_lvgl task");
            return 1;
        }
    
			
        LOG_OK("App lvgl is starting");
				
				
				
				
        return 0;
    }
}

void app_lvgl_stop(void)
{
    if (app_lvgl_flag)
    {
        app_lvgl_flag = 0;
        LOG_OK("App lvgl is stopping");
    }
    else
    {
        LOG_WARN("App lvgl not running");
    }
}
