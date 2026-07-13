/******************************************************************************
 * @file      mkrt_timer.h
 * @brief     Software Timer Service Middleware.
 * @details   Manages a static array of software timers. When a timer expires, 
 *            it directly posts an event to the target AO's message queue.
 *****************************************************************************/
#ifndef MKRT_TIMER_H
#define MKRT_TIMER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mkrt_def.h"
#include "mkrt_conf.h"

#if (MKRT_CFG_USE_TIMER > 0)

/**
 * @brief Initialize the software timer middleware.
 */
void mkrt_timer_init(void);

/**
 * @brief Start or restart a software timer.
 * 
 * @param timer_id     Timer index [0 .. MKRT_CFG_TIMER_MAX-1].
 * @param target_ao_id ID of the AO to receive the expiry event.
 * @param signal       Event signal to post (e.g., SIG_TIMEOUT).
 * @param period_ms    Duration in ticks (usually milliseconds).
 * @param repeat       true for periodic reload, false for one-shot.
 */
void mkrt_timer_start(uint8_t timer_id, uint8_t target_ao_id, uint8_t signal,
                      uint32_t period_ms, bool repeat);

/**
 * @brief Stop a running timer.
 * 
 * @param timer_id Timer index to stop.
 */
void mkrt_timer_stop(uint8_t timer_id);

/**
 * @brief Check whether a timer is currently active.
 * 
 * @param timer_id Timer index to query.
 * @return true if running, false otherwise.
 */
bool mkrt_timer_is_active(uint8_t timer_id);

/**
 * @brief Timer tick processor.
 * @note  MUST be called from the Core's system tick ISR.
 */
void mkrt_timer_tick_isr(void);

#endif /* MKRT_CFG_USE_TIMER */

#ifdef __cplusplus
}
#endif

#endif /* MKRT_TIMER_H */