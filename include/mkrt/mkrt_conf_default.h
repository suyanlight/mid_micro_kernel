/******************************************************************************
 * @file      mkrt_conf_default.h
 * @brief     Micro-Kernel Default Configuration Template.
 * @details   This file defines the system default parameters for
 *            the microkernel scheduler. 
 *            Users shouldn't modify this file directly. 
 *            If you need to make changes, 
 *            edit the mkrt_conf.h file in the project directory.
 * @note      For what these parameters do, check the comments above the macro. 
 * @author    suyan
 * @date      2026-07-07
 * @version   1.0.0
 * @copyright (C) COPYRIGHT 2026 Suyan. All rights reserved.
 *****************************************************************************/
#ifndef MKRT_CONF_DEFAULT_H
#define MKRT_CONF_DEFAULT_H

#ifdef __cplusplus
extern "C" {
#endif


//******************************** Defines  *********************************//

/* The following are all default settings.                 */ 
/* If you want to change them, go to the mktr_conf.h file. */

/*************************************************************************/
/* 1.System Capacity and Resource Limit Configuration. */
/*************************************************************************/

/**
 * @brief   This microkernel scheduler supports the maximum number of AOs.
 * @details Decided the size of the internal storage area s_ao_table array.
 * @note    This value can't be 0, just pick something between 1 and 255.
 */
#ifndef MKRT_CFG_AO_MAX
#define MKRT_CFG_AO_MAX                  16u
#endif

/**
 * @brief   Depth/capacity of each AO's exclusive event queue.
 * @details It has to be a power of 2 (like 4, 8, 16) 
 *          to support efficient bitmask operations.
 */
#ifndef MKRT_CFG_AO_QUEUE_CAPACITY
#define MKRT_CFG_AO_QUEUE_CAPACITY       8u
#endif

/**
 * @brief   This microkernel scheduler Maximum number of supported timers.
 * @details If there’s no scheduled task, it can be set to 0.
 * @note    It's not recommended to define too many timers; 
 *          please define them according to the project's needs.
 */
#ifndef MKRT_CFG_TIMER_MAX
#define MKRT_CFG_TIMER_MAX               16u
#endif

/*************************************************************************/
/* 2.System feature module switch. */
/*************************************************************************/

/**
 * @brief   Global Assertion Switch.
 * @details 1: On 0: Off.
 */
#ifndef MKRT_CFG_USE_ASSERT
#define MKRT_CFG_USE_ASSERT              1u
#endif

/**
 * @brief   System Operation Status Stats Switch.
 * @details 1: On 0: Off.
 * @note    CPU usage or task duration telemetry.
 */
#ifndef MKRT_CFG_USE_STATS
#define MKRT_CFG_USE_STATS               1u
#endif

/**
 * @brief   Software timer Switch.
 * @details 1: Enable software timer services; 
 *          0: Disable to save RAM/ROM.
 * @note    It's recommended to turn on.
 */
#ifndef MKRT_CFG_USE_TIMER
#define MKRT_CFG_USE_TIMER               1u
#endif

/**
 * @brief   stackless coroutine Switch.
 * @details 1: Allow AO to use macros like MK_PT_BEGIN 
 *             for linear state machine management.
 *          0: Pure routing mode.
 * @note    It's recommended to turn on.
 */
#ifndef MKRT_CFG_USE_PT
#define MKRT_CFG_USE_PT                  1u
#endif

/*************************************************************************/
/* 3.Memory Management and Core Kernel Scheduling Configuration. */
/*************************************************************************/

/**
 * @brief   Message Pool Switch.
 * @details 1: On 0: Off.
 * @note    Turn on the fixed-length message pool to solve the lifecycle 
 *          problem of passing struct pointers across tasks.
 */
#ifndef MKRT_CFG_USE_MSG_POOL
#define MKRT_CFG_USE_MSG_POOL            1u
#endif

/**
 * @brief   Dynamic memory allocation Switch.
 * @details 1: Allows using malloc/free 
 *             at runtime to dynamically create AO or queues; 
 *          0: Forces purely static memory allocation, 
 *             suitable for ultra-high security scenarios.
 * @note    Default is 0 for embedded safety.
 */
#ifndef MKRT_CFG_SUPPORT_DYNAMIC_ALLOC
#define MKRT_CFG_SUPPORT_DYNAMIC_ALLOC   0u
#endif

/**
 * @brief   Core scheduling algorithm selection.
 * @details Set up the scheduler's running strategy.
 * - MKRT_SCHED_QUEUE:  AO queue based scheduling
 * - MKRT_SCHED_BITMAP: Based on the hardware CLZ instruction. 
 */
#ifndef MKRT_CFG_SCHEDULER_MODE
#define MKRT_CFG_SCHEDULER_MODE          MKRT_SCHED_QUEUE
#endif

/*************************************************************************/
/* 4.Debug and Safety Configuration. */
/*************************************************************************/

/**
 * @brief   Queue debug Switch.
 * @details 1: On 0: Off.
 * @note    It's recommended to turn on.
 */
#ifndef MKRT_CFG_QUEUE_CLEAR_ON_DEQUEUE
#define MKRT_CFG_QUEUE_CLEAR_ON_DEQUEUE  1u
#endif

/**
 * @brief   Strict memory check Switch.
 * @details 1: Turn on runtime stack address detection. 
 *             When mk_post_event is called, the kernel will check 
 *             the physical address of the params pointer at the low level. 
 *             If it finds that the pointer points to 
 *             the current task's stack space (local variables), 
 *             the system will directly intercept the event 
 *             and trigger an assertion, 
 *             completely stopping any wild pointer disasters.
 *          0: Turn off this feature to save CPU cycles
 * @note    It's strongly recommended to keep it on during Alpha/Beta 
 *          development testing. When mass production comes, 
 *          you can decide whether to turn it 
 *          off based on available computing power.
 */
#ifndef MKRT_CFG_USE_STRICT_MEM_CHECK
#define MKRT_CFG_USE_STRICT_MEM_CHECK    0u
#endif

/**
 * @brief   Queue boundary corruption detection (Magic Word/Canary).
 * @details 1: Inserts a fixed "magic word" at the head and tail of 
 *             each AO's event queue. The kernel verifies these words 
 *             during every enqueue/dequeue operation. If altered, 
 *             it indicates a severe buffer overflow, and the kernel 
 *             will intercept it to prevent further memory corruption.
 *          0: Turn off this feature to save RAM and CPU cycles.
 * @note    Highly recommended for automotive or industrial applications 
 * to ensure data integrity within the kernel.
 */
#ifndef MKRT_CFG_USE_QUEUE_CANARY
#define MKRT_CFG_USE_QUEUE_CANARY        0u
#endif

/**
 * @brief   AO execution time supervision (Task Watchdog).
 * @details 1: The scheduler monitors the execution duration of each 
 *             AO's state machine (pf_dispatch). If an AO blocks the 
 *             CPU longer than the allowed threshold (deadlock or 
 *             infinite loop), the kernel will flag a timeout fault.
 *          0: Turn off to avoid tick-reading overhead.
 * @note    Prevents a single poorly written AO from freezing the 
 *          entire cooperative microkernel.
 */
#ifndef MKRT_CFG_USE_TASK_WATCHDOG
#define MKRT_CFG_USE_TASK_WATCHDOG       0u
#endif

/**
 * @brief   Global Safe State entry hook.
 * @details 1: When the kernel detects a fatal fault (e.g., wild pointer, 
 *             queue corruption, watchdog timeout), it will call a 
 *             user-defined 'mk_enter_safe_state()' function before 
 *             halting. This allows the application to shut down 
 *             hardware (e.g., disable PWM, turn off motors) safely.
 *          0: Halt or reset immediately without executing a safe state.
 * @note    Can be used as part of a project-specific 
 *          functional safety strategy.
 */
#ifndef MKRT_CFG_USE_SAFE_STATE_HOOK
#define MKRT_CFG_USE_SAFE_STATE_HOOK     0u
#endif

/*************************************************************************/
/* 5.Assertion Configuration. */
/*************************************************************************/

#if (MKRT_CFG_AO_MAX == 0u)
#error "MKRT_CFG_AO_MAX must be > 0"
#endif

#if (MKRT_CFG_AO_MAX > 255u)
#error "MKRT_CFG_AO_MAX must be <= 255 because AO id is uint8_t"
#endif

#if (MKRT_CFG_USE_TIMER > 0)
#if (MKRT_CFG_TIMER_MAX == 0u)
#error "MKRT_CFG_TIMER_MAX must be > 0 when timer is enabled"
#endif
#endif

#if ((MKRT_CFG_USE_ASSERT != 0u) && (MKRT_CFG_USE_ASSERT != 1u))
#error "MKRT_CFG_USE_ASSERT must be 0 or 1"
#endif


//******************************** Defines  *********************************//


#ifdef __cplusplus
}
#endif


#endif /* MKRT_CONF_DEFAULT_H */


/************************ (C) COPYRIGHT 2026 suyan *********END OF FILE*******/
