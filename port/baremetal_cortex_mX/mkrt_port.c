/******************************************************************************
 * @file      mkrt_port.c
 * @brief     Port Layer Implementation for ARM Cortex-M4 (STM32F4)
 * @details   This file contains all the vendor-specific hardware dirty work.
 * @author    suyan
 * @date      2026-07-08
 *****************************************************************************/

#include "mkrt_port.h"

/* 【脏活隔离区】：只有这里才允许包含厂家的库！ */
//#include "stm32f4xx_hal.h" 

/**
 * @brief 获取系统毫秒时间戳
 */
uint32_t mkrt_port_get_tick(void)
{
    /* 调用 ST 的 HAL 库 */
    return HAL_GetTick(); 
}

/**
 * @brief 获取当前主堆栈指针 (MSP) 用于内存逃逸检测
 */
uint32_t mkrt_port_get_sp(void)
{
    /* 调用 ARM CMSIS 汇编指令 */
    return __get_MSP(); 
}

/**
 * @brief CPU 进入低功耗休眠
 */
void mkrt_port_idle(void)
{
    __WFI(); 
}

/**
 * @brief 嵌套式临界区进入
 */
uint32_t mkrt_port_enter_critical(void)
{
    uint32_t primask_status = __get_PRIMASK();
    __disable_irq();
    return primask_status;
}

/**
 * @brief 嵌套式临界区退出
 */
void mkrt_port_exit_critical(uint32_t status)
{
    __set_PRIMASK(status);
}
