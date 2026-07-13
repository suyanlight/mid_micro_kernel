/******************************************************************************
 * @file      mkrt_ao.h
 * @brief     Active Object (AO) base class definition and API.
 * @details   This module defines the Active Object structure, which combines
 *            an event queue, a protothread state, and a dispatch callback
 *            into a single executable entity.
 *****************************************************************************/
#ifndef MKRT_AO_H
#define MKRT_AO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mkrt_def.h"
#include "mkrt_queue.h"


/**
 * @brief Initialize an Active Object instance.
 * 
 * @param ao        Pointer to the AO instance to initialize.
 * @param id        Unique ID for this AO (used for routing/priority).
 * @param dispatch  The state machine callback function.
 * @return mkrt_status_t MKRT_OK on success, or an error code.
 */
mkrt_status_t mkrt_ao_init(mkrt_active_object_t* ao, 
                           uint8_t               id, 
                           int (*dispatch)(mkrt_active_object_t* ao,
                                           mkrt_event_msg_t*     event) );

/**
 * @brief Post an event to the Active Object's exclusive queue.
 * 
 * @param ao    Pointer to the target Active Object.
 * @param event Pointer to the event payload to be enqueued.
 * @param ctx   Calling context (MKRT_CONTEXT_TASK or MKRT_CONTEXT_ISR).
 * @return mkrt_status_t MKRT_OK if posted, MKRT_ERR_FULL if queue is full.
 */
mkrt_status_t mkrt_ao_post(mkrt_active_object_t *ao, 
                           const mkrt_event_msg_t *event,
                           mkrt_context_t ctx);

/**
 * @brief Let the Active Object process one event from its queue.
 * @details Usually called by the core scheduler in a while(1) loop.
 * 
 * @param ao Pointer to the target Active Object.
 * @return mkrt_status_t MKRT_OK if an event was processed, MKRT_ERR_EMPTY
 *         if there was nothing to do.
 */
mkrt_status_t mkrt_ao_dispatch_once(mkrt_active_object_t *ao);

#ifdef __cplusplus
}
#endif

#endif /* MKRT_AO_H */
