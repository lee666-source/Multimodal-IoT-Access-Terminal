#include "./esp8266/bsp_esp8266.h"
#include "usart.h"
#include "./WIFI/at_driver.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

/**
 * @brief   初始化ESP8266模块
 * @param   is_frist 是否是第一次初始化
 * @retval  0:成功，其他:失败
 */
uint8_t esp8266_init(uint8_t first)
{
    char *p_recv = NULL;
    uint8_t index = 0;

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_AT, "") != 0)
        goto error;

    index++;
    if (first == 1)
    {
        if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_RESTORE, "") != 0)
            goto error;
    }
    else
    {
        if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_RST, "") != 0)
            goto error;
    }

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_AT, "") != 0)
        goto error;

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_ATE, "0") != 0)
        goto error;

    return 0;

error:
    ESP_LOG("[ESP8266][ERROR] init err:%d, recv: %s \r\n", index, p_recv);
    return index;
}

/**
 * @brief   连接WIFI
 * @param   ssid:WIFI名称
 * @param   pwd:WIFI密码
 * @retval  0:成功，其他:失败
 */
uint8_t esp8266_wifi_connect(char *ssid, char *pwd)
{
    char *p_recv = NULL;
    uint8_t index = 0;

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_WIFI_SET_MODE, "1") != 0)
        goto error;

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_WIFI_CONNECT, "\"%s\",\"%s\"", ssid, pwd) != 0)
        goto error;

    return 0;

error:
    ESP_LOG("[ESP8266][ERROR] wifi_connect err:%d, recv: %s \r\n", index, p_recv);
    return index;
}

/**
 * @brief   连接MQTT
 * @param   client_id:MQTT客户端ID
 * @param   username:MQTT用户名
 * @param   password:MQTT密码
 * @param   host:MQTT服务器地址
 * @param   port:MQTT服务器端口
 * @retval  0:成功，其他:失败
 */
uint8_t esp8266_mqtt_connect(char *client_id, char *username, char *password, char *host, uint16_t port)
{
    char *p_recv = NULL;
    uint8_t index = 0;

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_MQTT_SET_INFO,
                                    "0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"",
                                    client_id, username, password) != 0)
        goto error;

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_MQTT_CONNECT, "0,\"%s\",%d,1", host, port) != 0)
        goto error;

    return 0;

error:
    ESP_LOG("[ESP8266][ERROR] mqtt_connect err:%d, recv: %s \r\n", index, p_recv);
    return index;
}

/**
 * @brief   订阅MQTT
 * @param   topic:MQTT主题
 * @param   qos:QOS等级
 * @retval  0:成功，其他:失败
 */
uint8_t esp8266_mqtt_subscribe(char *topic, uint8_t qos)
{
    char *p_recv = NULL;
    uint8_t index = 0;

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_MQTT_SUBSCRIBE, "0,\"%s\",%d", topic, qos) != 0)
        goto error;

    return 0;

error:
    ESP_LOG("[ESP8266][ERROR] mqtt_subscribe err:%d, recv: %s \r\n", index, p_recv);
    return index;
}

/**
 * @brief   发布MQTT
 * @param   topic:MQTT主题
 * @param   data:数据
 * @param   len:数据长度
 * @param   qos:QOS等级
 * @param   retain:是否保留
 * @retval  0:成功，其他:失败
 */
uint8_t esp8266_mqtt_publish(char *topic, char *data, uint16_t len, uint8_t qos, uint8_t retain)
{
    char *p_recv = NULL;
    uint8_t index = 0;

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_MQTT_PUBLISH_RAW, "0,\"%s\",%d,%d,%d", topic, len, qos, retain) != 0)
        goto error;

    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_MQTT_PUBLISH_DATA, "%s", data) != 0)
        goto error;

    return 0;

error:
    ESP_LOG("[ESP8266][ERROR] mqtt_publish err:%d, recv: %s \r\n", index, p_recv);
    return index;
}


void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART3)
  {
    // 
    at_uart_recv_handler(AT_LUN_ESP8266, at_rx_data[AT_LUN_ESP8266], 1);
    //
    HAL_UART_Receive_IT(&huart3, at_rx_data[AT_LUN_ESP8266], 1);
  }
}




