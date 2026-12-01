#ifndef __STEPPER_28BYJ48_H
#define __STEPPER_28BYJ48_H

#include "main.h"

#define xDoorQueueLength 1U

#define MOTOR_IN1_PIN   GPIO_PIN_0
#define MOTOR_IN1_PORT  GPIOC
#define MOTOR_IN2_PIN   GPIO_PIN_1
#define MOTOR_IN2_PORT  GPIOC
#define MOTOR_IN3_PIN   GPIO_PIN_2
#define MOTOR_IN3_PORT  GPIOC
#define MOTOR_IN4_PIN   GPIO_PIN_3
#define MOTOR_IN4_PORT  GPIOB

#define STEPPER_STEPS_PER_REV   4096u
#define STEPPER_DEG_PER_STEP    (360.0f / 4096.0f)

typedef enum {
    DIR_CW  = 0,
    DIR_CCW = 1
} Motor_Dir_t;

void Stepper_Init(void);
void Stepper_MoveSteps(Motor_Dir_t dir, uint32_t steps, uint16_t delay_ms);
void Stepper_MoveAngle(Motor_Dir_t dir, float angle, uint16_t delay_ms);
void Stepper_GoHome(uint16_t delay_ms);   /* 软件回零 */
void Stepper_SetHome(void);               /* 强制设当前位置为零点 */
void Stepper_Stop(void);
// 步进电机驱动函数 自行替换成你实际步进驱动代码
void StepMotor_OpenDoor(void);
void StepMotor_CloseDoor(void);

void GetDoorMutex(void);
void ReleaseDoorMutex(void);



#endif

