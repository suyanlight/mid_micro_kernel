/******************************************************************************
 * @file    mkrt_pt.h
 * @brief   Zero-Stack Protothreads Engine for Bare-Metal Systems
 *
 * @details
 * This module implements a micro-kernel coroutine engine (Protothreads) designed 
 * exclusively for resource-constrained bare-metal environments. It leverages 
 * C switch-case state tracking with __LINE__ macros to provide true zero-stack 
 * overhead concurrency without requiring dedicated task stacks.
 *
 * Key characteristics:
 * - Zero RAM overhead: All coroutines share the system stack
 * - Synchronous coding style for asynchronous execution
 * - Explicit yield/wait semantics
 * - Minimal CPU overhead (single uint16_t state per coroutine)
 *
 * @warning
 * This implementation assumes you have full control of stack management.
 * Local variables across yields require static/struct storage.
 *
 * @usage
 * 1. Embed mkrt_pt_t in your Active Object (AO) struct
 * 2. Initialize with MKRT_PT_INIT()
 * 3. Wrap logic in MKRT_PT_BEGIN() / MKRT_PT_END()
 * 4. Use blocking-style waits: MKRT_PT_WAIT_UNTIL()
 *
 * @version 2.1.0 — Changelog:
 * v2.1.0: Refactored prefix to MKRT_. Added MKRT_PT_WAIT_ANY_EVENT_3 macro. 
 * Decoupled tick fetch dependency to port layer.
 * v2.0.0: Added MK_PT_DELAY blocking delay macro.
 *
 * @author  suyan
 * @date    2026-07-08
 *****************************************************************************/
#ifndef MKRT_PT_H
#define MKRT_PT_H

#ifdef __cplusplus
extern "C" {
#endif

//******************************* Includes **********************************//

/* 0.come from C standard library headers. */
/* If you are not using standard C library variable types, 
 * please replace the corresponding files.
 */
#include <stdint.h>

/* 1.come from mkrt port layer.             */
#include "mkrt_types.h"
#include "mkrt_port.h" 


//******************************* Includes **********************************//


//******************************** Defines  *********************************//

/**
 * @brief  Initialize a protothread context.
 * @param  pt Pointer to the mkrt_pt_t structure.
 */
#define MKRT_PT_INIT(pt)                            \
            do {                                    \
                (pt)->line = PT_INITVALUE;          \
            } while(0)

/**
 * @brief  Declaration of the start of a protothread.
 * @param  pt Pointer to the mkrt_pt_t structure.
 */
#define MKRT_PT_BEGIN(pt)                           \
            switch((pt)->line)                      \
            {                                       \
                case 0:                             

/**
 * @brief  Block protothread until a specific condition is met.
 * @param  pt        Pointer to the mkrt_pt_t structure.
 * @param  condition The boolean expression to check.
 * @return PT_WAITING if condition is false.
 */
#define MKRT_PT_WAIT_UNTIL(pt, condition)           \
            do {                                    \
                (pt)->line = __LINE__;              \
                case __LINE__:                      \
                    if (!(condition))               \
                    {                               \
                        return PT_WAITING;          \
                    }                               \
            } while(0)                              

/**
 * @brief  Voluntarily yield the CPU to allow other tasks to run.
 * @param  pt Pointer to the mkrt_pt_t structure.
 * @return PT_YIELDED when invoked.
 */
#define MKRT_PT_YIELD(pt)                           \
            do {                                    \
                (pt)->line = __LINE__;              \
                return PT_YIELDED;                  \
                case __LINE__:;                     \
            } while(0)                              

/**
 * @brief  Declaration of the end of a protothread.
 * @param  pt Pointer to the mkrt_pt_t structure.
 * @return PT_ENDED when execution finishes normally.
 */
#define MKRT_PT_END(pt)                             \
            }                                       \
            (pt)->line = PT_ENDED;                  \
            return PT_ENDED

/**
 * @brief  Block protothread execution for a specified duration (milliseconds).
 * * @warning [CRITICAL BUG HAZARD] 
 * Using this macro inside an Event-Driven Active Object (AO) will cause 
 * it to IGNORE and DISCARD any incoming events (like SIG_STOP) during 
 * the delay period! For event-driven AOs, use MKRT Software Timers instead.
 *
 * @param  ao Pointer to the AO instance containing delay_deadline.
 * @param  ms Delay duration in milliseconds.
 */
#define MKRT_PT_DELAY(ao, ms)                                                \
            do {                                                             \
                (ao)->delay_deadline = MKRT_PORT_GET_TICK() + (uint32_t)(ms);\
                (ao)->pt_state.line = __LINE__;                              \
                case __LINE__:                                               \
                    if ((int32_t)(MKRT_PORT_GET_TICK() - (ao)->delay_deadline) < 0)\
                    {                                                        \
                        return PT_WAITING;                                   \
                    }                                                        \
            } while(0)

/**
 * @brief  Advanced composite wait loop with background task.
 * @param  pt              Pointer to the mkrt_pt_t structure.
 * @param  condition       The boolean expression to check.
 * @param  background_task A C statement executed while waiting. 
 */
#define MKRT_PT_WAIT_UNTIL_DO(pt, condition, background_task) \
            do {                                            \
                (pt)->line = __LINE__;                      \
                case __LINE__:                              \
                    if (!(condition))                       \
                    {                                       \
                        { background_task; }                \
                        return PT_WAITING;                  \
                    }                                       \
            } while(0)

/**
 * @brief   Wait until current event matches one of 3 specific signals.
 * @param   pt          Pointer to the mkrt_pt_t structure.
 * @param   current_evt Pointer to the current received event message.
 * @param   sig1        First acceptable signal.
 * @param   sig2        Second acceptable signal.
 * @param   sig3        Third acceptable signal.
 * @warning This macro does NOT preserve unmatched events.
 *          Unmatched events may be consumed by the scheduler.
 *          For strict event preservation, use AO private flags or requeue logic.
 */
#define MKRT_PT_WAIT_ANY_EVENT_3(pt, current_evt, sig1, sig2, sig3) \
            do {                                                    \
                (pt)->line = __LINE__;                              \
                case __LINE__:                                      \
                    if ((current_evt)->event_signal != (sig1) &&    \
                        (current_evt)->event_signal != (sig2) &&    \
                        (current_evt)->event_signal != (sig3))      \
                    {                                               \
                        return PT_WAITING;                          \
                    }                                               \
            } while(0)


//******************************** Defines  *********************************//   


#ifdef __cplusplus
}
#endif


#endif /* MKRT_PT_H */


/************************ (C) COPYRIGHT 2026 suyan *********END OF FILE*******/
