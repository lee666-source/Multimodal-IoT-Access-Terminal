#include "./28byj48/bsp_door.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

static const uint8_t step_seq[8][4] = {
    {1,0,0,0}, {1,1,0,0}, {0,1,0,0}, {0,1,1,0},
    {0,0,1,0}, {0,0,1,1}, {0,0,0,1}, {1,0,0,1}
};

static int8_t  current_step = 0;
static int32_t current_pos  = 0;   /* 当前位置（步数），正数=正转了多少步 */
static volatile uint8_t is_running = 0;


void Stepper_Init(void)
{
    HAL_GPIO_WritePin(MOTOR_IN1_PORT, MOTOR_IN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_IN2_PORT, MOTOR_IN2_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_IN3_PORT, MOTOR_IN3_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_IN4_PORT, MOTOR_IN4_PIN, GPIO_PIN_RESET);
    current_step = 0;
    current_pos  = 0;
    is_running   = 0;	
}

static void Stepper_SetOutput(uint8_t idx)
{
    idx &= 0x07;
    HAL_GPIO_WritePin(MOTOR_IN1_PORT, MOTOR_IN1_PIN, step_seq[idx][0] ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_IN2_PORT, MOTOR_IN2_PIN, step_seq[idx][1] ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_IN3_PORT, MOTOR_IN3_PIN, step_seq[idx][2] ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_IN4_PORT, MOTOR_IN4_PIN, step_seq[idx][3] ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* 强制设当前位置为"零点" */
void Stepper_SetHome(void)
{
    current_pos = 0;
}

static void Stepper_OneStep(Motor_Dir_t dir)
{
    if (dir == DIR_CW) {
        current_step++;
        current_pos++;
    } else {
        current_step--;
        current_pos--;
    }
    Stepper_SetOutput((uint8_t)current_step);
}

void Stepper_MoveSteps(Motor_Dir_t dir, uint32_t steps, uint16_t delay_ms)
{
    is_running = 1;
    for (uint32_t i = 0; i < steps; i++) {
        if (!is_running) break;
        Stepper_OneStep(dir);
        vTaskDelay(delay_ms);
    }
    is_running = 0;
} 
//dir=1 正向 dir=0 反向
void Stepper_MoveAngle(Motor_Dir_t dir, float angle, uint16_t delay_ms)
{
    if (angle < 0.0f) angle = -angle;
    uint32_t steps = (uint32_t)(angle * STEPPER_STEPS_PER_REV / 360.0f + 0.5f);
    Stepper_MoveSteps(dir, steps, delay_ms);
}

/* 软件回零：根据记录的 current_pos，反向走回原位 */
void Stepper_GoHome(uint16_t delay_ms)
{
    if (current_pos > 0) {
        Stepper_MoveSteps(DIR_CCW, (uint32_t)current_pos, delay_ms);
    } else if (current_pos < 0) {
        Stepper_MoveSteps(DIR_CW, (uint32_t)(-current_pos), delay_ms);
    }
    current_pos = 0;
}

void Stepper_Stop(void)
{
    is_running = 0;
}


extern void GetDoor_Mutex(void);
extern void PutDoor_Mutex(void);
extern uint8_t g_lock_state;
// 步进电机驱动函数 自行替换成你实际步进驱动代码
void StepMotor_OpenDoor(void)
{
	GetDoor_Mutex();
	g_lock_state = 0x01;
  Stepper_MoveAngle(DIR_CW,270.0f,1);
	PutDoor_Mutex();
}
void StepMotor_CloseDoor(void)
{
	GetDoor_Mutex();
	Stepper_MoveAngle(DIR_CCW,270.0f,1);
	g_lock_state = 0x00;
	PutDoor_Mutex();
}

