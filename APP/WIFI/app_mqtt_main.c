#include "./WIFI/app_mqtt_main.h"
#include "./WIFI/app_onenet_mqtt.h"
#include "./WIFI/at_driver.h"
#include "./esp8266/bsp_esp8266.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "tim.h"
#include "usart.h"
#include "string.h"
#include "./DEBUG/debug.h"


Wifi_Msgdef Wifi_Msg=
{
	.Door_Unlock=0x01 ,  //门锁打开成功
	.Door_Lock = 0x00 
};
static QueueHandle_t g_xWIFI_Queue;
//外部获取wifi队列句柄函数
QueueHandle_t GetQueueWIFI(void)
{
	return g_xWIFI_Queue;
}

wifi_info_t wifi_info = {
	.ssid = "hello",		// wifi 账号
	.password = "ainixiaomeiya", // wifi 密码
};

mqtt_info_t mqtt_info = {
	.host = "mqtts.heclouds.com", // mqtt 服务器地址
	.port = 1883,				  // mqtt 端口
	.client_id = "dev-001",		  // mqtt 设备ID
	.username = "rrRd3MYMgO",	  // mqtt 用户名
	.password = "version=2018-10-31&res=products%2FrrRd3MYMgO%2Fdevices%2Fdev-001&et=1815728034&method=md5&sign=fXjTZLwMi%2FIsFeg5wV62LQ%3D%3D",
	.publish_topic_post = "$sys/rrRd3MYMgO/dev-001/thing/property/post",		 // mqtt 属性上报请求主题（发布）
	.subscribe_topic_post = "$sys/rrRd3MYMgO/dev-001/thing/property/post/reply", // mqtt 属性上报响应主题（订阅）
	.publish_topic_set = "$sys/rrRd3MYMgO/dev-001/thing/property/set_reply",	 // mqtt 属性设置响应主题（发布）
	.subscribe_topic_set = "$sys/rrRd3MYMgO/dev-001/thing/property/set",		 // mqtt 属性设置请求主题（订阅）
};

onenet_mqtt_topic_data_t onenet_topic_data = {0}; // mqtt主题数据

onenet_mqtt_propertySet_t onenet_propertySet = {0}; // mqtt属性设置数据

int fputc(int ch, FILE *f)
{
	HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 0xFFFF);
	return ch;
}


/**
 * @breif   应用初始化
 * @param   无
 * @retval  无
 */
static void mqtt_connect_init(void)
{
	uint8_t ret;
	at_init();

	ret = esp8266_init(0); // esp8266初始化
	printf("[ESP8266] init code: %d\r\n", ret);
	ret = esp8266_wifi_connect(wifi_info.ssid, wifi_info.password); // wifi连接
	printf("[ESP8266][wifi] connect code: %d\r\n", ret);

	ret = esp8266_mqtt_connect(mqtt_info.client_id, mqtt_info.username, mqtt_info.password, mqtt_info.host, mqtt_info.port); // mqtt连接
	printf("[ESP8266][mqtt] connect code: %d\r\n", ret);

	ret = esp8266_mqtt_subscribe(mqtt_info.subscribe_topic_set, 0); // mqtt订阅 属性设置响应
	printf("[ESP8266][mqtt] subscribe code: %d\r\n", ret);

	ret = esp8266_mqtt_subscribe(mqtt_info.subscribe_topic_post, 0); //	mqtt订阅 属性上报响应
	printf("[ESP8266][mqtt] subscribe code: %d\r\n", ret);
}

/**
 * @breif   获取到MQTT数据，用户处理函数
 * @param   data :接收并解析后的数据
 * @retval  0:成功 其他：失败
 */

//服务器控制下位机
uint8_t onenet_mqtt_user_handle(onenet_pub_data_t *data)
{
	if (strcmp(data->identifier, "Temp") == 0)
	{
		onenet_data[0].value.f32_val = data->value.f32_val;
		printf("[Temp] value: %f\r\n", data->value.f32_val);
	}
	else if (strcmp(data->identifier, "Hum") == 0)
	{
		onenet_data[1].value.f32_val = data->value.f32_val;
		printf("[Hum] value: %f\r\n", data->value.f32_val);
	}
	
	else if (strcmp(data->identifier, "led") == 0)
	{
			onenet_data[2].value.bool_val = data->value.bool_val;
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, (data->value.bool_val == 1) ? GPIO_PIN_RESET : GPIO_PIN_SET);
	}
	else if (strcmp(data->identifier, "Door") == 0)
	{
			
			onenet_data[3].value.bool_val = data->value.bool_val;
			
			Wifi_Msg.Door_Confirm = data->value.bool_val;
		
			//将收到的数据发送到WIFI队列里
			xQueueSend(g_xWIFI_Queue,&Wifi_Msg,0);
	}
	
		else if (strcmp(data->identifier, "led_pwm") == 0)
	{
			
			onenet_data[4].value.u32_val = data->value.u32_val;
			//设置灯的亮度
			__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,data->value.u32_val);		
	}
		
		
		
		
}
/**
 * @breif   属性数据更新
 * @param   无
 * @retval  无
 */

//下位机向服务器上报数据
extern uint8_t g_lock_state;
void onenet_data_update(void)
{
		onenet_data[3].value.bool_val	=	g_lock_state;
}

/**
 * @breif   应用初始化
 * @param   无
 * @retval  无
 */
void app_mqtt_init(void)
{
	//创建WIFI队列
	g_xWIFI_Queue = xQueueCreate(WIFI_QUEUE_DEPTH, sizeof(Wifi_Msgdef));
	mqtt_connect_init();
}

/**
 * @breif   应用主循环（每次调用执行一次循环迭代）
 * @param   无
 * @retval  无
 */
void app_main_loop(void)
{
	static uint16_t tick = 0;
	uint8_t ret = 0;
	uint8_t index = at_get_monitor_match_index(AT_LUN_ESP8266); // 模组获取到预设的匹配数据的下标，at_port.c 中定义的

	if (index != 0xFF) // 如果下标不为0xFF，则说明匹配到了预设的匹配数据
	{
		char *str = at_get_recv_buffer(AT_LUN_ESP8266); // 获取接收的数据

				printf("data:%s\r\n",str);

		
		// 先判断第一个主题
		ret = onenet_mqtt_get_topic_data((char *)mqtt_info.subscribe_topic_set, str, &onenet_topic_data); // 获取mqtt设备属性设置主题

		if (ret == 0) // 如果获取成功
		{
			onenet_mqtt_topic_log(&onenet_topic_data);													 // 打印mqtt主题数据
			ret = onenet_mqtt_parse_propertySet_topic(onenet_topic_data.json_data, &onenet_propertySet); // 解析mqtt主题数据
			if (ret == 0)
			{
				ret = onenet_mqtt_user_handle(&onenet_propertySet.data); // 用户处理mqtt主题数据，

				if (ret == 0) // 处理成功, 响应数据，返回成功
					onenet_mqtt_response_topic(onenet_propertySet.msg_id, 200, "user_succ");
				else // 处理失败, 响应数据，返回失败
					onenet_mqtt_response_topic(onenet_propertySet.msg_id, 200, "user_err");
			}
		}

		// 再判断第二个主题，以此类推
		ret = onenet_mqtt_get_topic_data((char *)mqtt_info.subscribe_topic_post, str, &onenet_topic_data); // 获取mqtt设备属性上报主题
		if (ret == 0)
			onenet_mqtt_topic_log(&onenet_topic_data); // 打印mqtt主题数据

		// 最后清除缓存
		at_clear_recv_buffer(AT_LUN_ESP8266);
	}

	if (tick % 50 == 0) // 每5000ms执行一次
	{
		onenet_data_update();										 // 属性数据更新
		onenet_mqtt_publish_post_data(onenet_data, ONENET_DATA_NUM); // 数据发布
	}

	tick++;
	vTaskDelay(100);
}
