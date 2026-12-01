#include "app_freertos.h"
#include "typedef.h"


#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"

#include "usart.h"
#include "app_lvgl.h"
#include "./debug/debug.h"
#include "./WIFI/app_mqtt_main.h"
#include "./rc522/bsp_rc522.h"
#include "./28byj48/bsp_door.h"
#include "./voice_controll/voice_controll.h"



//任務
static void MyTaskFunc(void *pvParameters);
static void Wifi_Task(void *pvParameters);
extern void Task_RFID_Check(void* param);


static QueueSetHandle_t g_xQueueSetInput; /* 输入设备的队列集 */
static QueueHandle_t g_xQueueRFID;
static QueueHandle_t g_xQueueLCD;
static QueueHandle_t g_xQueueWIFI;

static QueueHandle_t g_xDoorQueue;

static SemaphoreHandle_t g_xDoorMutex;

void GetDoor_Mutex(void)
{
	xSemaphoreTake(g_xDoorMutex,portMAX_DELAY);
}
void PutDoor_Mutex(void)
{
	xSemaphoreGive(g_xDoorMutex);
}
	
	
	



//创建全部任务初始化
void app_freertos_Init(void)
{
		BaseType_t ret = xTaskCreate(Wifi_Task, "Wifi_Task", 128, NULL, 3, NULL);
		if (ret != pdPASS)
    {
        LOG_ERROR("Wifi_Task create failed!");
    }
    else
    {
        LOG_OK("Wifi_Task create success");   
			
    }
		//讀卡任務
		//*先创建队列再把队列加入队列集 先创建的先执行
		xTaskCreate(Task_RFID_Check, "Task_RFID_Check", 128, NULL, 2, NULL);
    if (ret != pdPASS)
    {
        LOG_ERROR("Task_RFID_Check create failed!");
    }
    else
    {
        LOG_OK("Task_RFID_Check create success");   
			
    }
	
    xTaskCreate(MyTaskFunc, "MyTaskFunc", 512, NULL, 2, NULL);
    if (ret != pdPASS)
    {
        LOG_ERROR("MyTaskFunc create failed!");
    }
    else
    {
        LOG_OK("MyTaskFunc create success");   
			
    }

}
//门锁
void Door_Task(void* param)
{
		Stepper_Init();
		uint8_t idata;
	
		
	
		while(1)
		{
			xQueueReceive(g_xDoorQueue,&idata,portMAX_DELAY);
			
			
			if(idata == 0x01)
			{
				HAL_UART_Transmit_IT(&huart2,&idata,sizeof(idata));
				StepMotor_OpenDoor();
				vTaskDelay(pdMS_TO_TICKS(3000));
				StepMotor_CloseDoor();
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);			
			}
			else if(idata == 0x00)
			{
					HAL_UART_Transmit_IT(&huart2,&idata,sizeof(idata));
			}
			
			
		
			
			vTaskDelete(NULL);

		}
}


static void ProcessRFIDData(void)
{
			RFID_Msg_def  RFID_Message;
			
			xQueueReceive(g_xQueueRFID,&RFID_Message,portMAX_DELAY);
	
			if(!strncmp((char *)RFID_Message.readUid,(char *)RFID_Message.UID,4))   //卡号正确
			{
				//比对卡号正确要做什么
				HAL_GPIO_WritePin(GPIOA,GPIO_PIN_7,GPIO_PIN_RESET);
				
				//创建门锁任务
				if(xTaskCreate(Door_Task, "Door_Task", 128, NULL, 4, NULL) == pdTRUE)
				{
						//数据转换
						

						xQueueSend(g_xDoorQueue,&lock_state.open,portMAX_DELAY);
				}
				
				
			}
			else                                              //卡号错误
			{
				HAL_GPIO_WritePin(GPIOA,GPIO_PIN_7,GPIO_PIN_SET);
					//创建门锁任务
				if(xTaskCreate(Door_Task, "Door_Task", 128, NULL, 4, NULL) == pdTRUE)
				{
						//数据转换
					
						xQueueSend(g_xDoorQueue,&lock_state.close,portMAX_DELAY);
				}
				
			
			}
}
static void ProcessWIFIData(void)
{
		Wifi_Msgdef  Wifi_Msg;
		
		xQueueReceive(g_xQueueWIFI,&Wifi_Msg,portMAX_DELAY);
	
		if(Wifi_Msg.Door_Confirm == Wifi_Msg.Door_Unlock)  //收到开锁指令
		{
				//创建门锁任务
				if(xTaskCreate(Door_Task, "Door_Task", 128, NULL, 4, NULL) == pdTRUE)
				{
						//将收到的指令发送到门锁队列中
						
						xQueueSend(g_xDoorQueue,&Wifi_Msg.Door_Confirm,portMAX_DELAY);
				}
			
				
		}
		
		else if(Wifi_Msg.Door_Confirm == Wifi_Msg.Door_Lock)  //收到关锁指令
		{
				//创建门锁任务
				if(xTaskCreate(Door_Task, "Door_Task", 128, NULL, 4, NULL) == pdTRUE)
				{
						//将收到的指令发送到门锁队列中
						
						xQueueSend(g_xDoorQueue,&Wifi_Msg.Door_Confirm,portMAX_DELAY);
				}
			
		}
		
	

}
static void ProcessLCDData(void)
{
			Password_Msg_def  Password_Msg ;

			xQueueReceive(g_xQueueLCD,&Password_Msg,portMAX_DELAY);
	
			if (strcmp(Password_Msg.pwd_buf, Password_Msg.password) == 0) 
			{
				
				//创建门锁任务
				if(xTaskCreate(Door_Task, "Door_Task", 128, NULL, 4, NULL) == pdTRUE)
				{
					HAL_GPIO_WritePin(GPIOA,GPIO_PIN_7,GPIO_PIN_RESET);
					
					xQueueSend(g_xDoorQueue,&Password_Msg.success,portMAX_DELAY);
				}
				
			
			}
			else   //密码错误
			{
				//创建门锁任务
				if(xTaskCreate(Door_Task, "Door_Task", 128, NULL, 4, NULL) == pdTRUE)
				{
					HAL_GPIO_WritePin(GPIOA,GPIO_PIN_7,GPIO_PIN_SET);
					
					xQueueSend(g_xDoorQueue,&Password_Msg.fail,portMAX_DELAY);
				}
				
			}
			
	
	
}

static void InputTask(void *pvParameters)
{
	QueueSetMemberHandle_t xQueueHandle;
	while(1)
	{
		/* 读队列集, 得到有数据的队列句柄 */
		xQueueHandle = xQueueSelectFromSet(g_xQueueSetInput, portMAX_DELAY);
		
		if (xQueueHandle)
		{
			/* 读队列句柄得到数据,处理数据 */
			
			//读卡
			if (xQueueHandle == g_xQueueRFID)
			{
				ProcessRFIDData();
			}
			//小程序
			else if(xQueueHandle == g_xQueueWIFI)
			{
				ProcessWIFIData();
			}
			
			
			//屏幕
			else if(xQueueHandle == g_xQueueLCD)
			{
				ProcessLCDData();
			}
			
	
		}
	
	}	

}
//WIFI任务
static void Wifi_Task(void *pvParameters)
{
	app_mqtt_init();
	while(1)
	{
			app_main_loop();
	}

}

static void MyTaskFunc(void *pvParameters)
{


	
	
	/* 创建队列,队列集,创建输入任务InputTask */
	g_xDoorQueue = xQueueCreate(xDoorQueueLength, sizeof(lock_state_def));
	g_xQueueSetInput = xQueueCreateSet(RFID_QUEUE_DEPTH + LCD_QUEUE_DEPTH + WIFI_QUEUE_DEPTH);
	//获取句柄
	g_xQueueRFID = GetQueueRFID();
	g_xQueueLCD =  GetQueueLCD();
	g_xQueueWIFI = GetQueueWIFI();
	
	g_xDoorMutex = xSemaphoreCreateMutex();
	if(g_xDoorMutex == NULL)
	{
			LOG_ERROR("g_xDoorMutex create failed");
	}
	
	//将队列加入队列集
	if(xQueueAddToSet(g_xQueueRFID, g_xQueueSetInput) == pdTRUE  &&  
			xQueueAddToSet(g_xQueueLCD, g_xQueueSetInput) == pdTRUE  &&  
			xQueueAddToSet(g_xQueueWIFI, g_xQueueSetInput) == pdTRUE)
	{
			xTaskCreate(InputTask, "InputTask", 128, NULL, 4, NULL);
	}

	
	

    for (;;)
    {
        vTaskDelay(500);
    }
}


