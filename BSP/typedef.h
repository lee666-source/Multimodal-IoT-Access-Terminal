#include "main.h"

typedef struct 
{
	uint8_t open ;
	uint8_t close ;
}lock_state_def;


// 实体定义+标准C初始化
lock_state_def lock_state = {
    .open = 0x01,
    .close = 0x00
};

uint8_t g_lock_state=0x00;

