/******************************************************************************
 * @file      mkrt_queue.h
 * @brief     Lock-free Ring Buffer Queue API
 *
 * @details   Provides a Single-Producer Single-Consumer (SPSC) 
 * lock-free queue tailored for the micro-kernel. 
 * Utilizes bitmask wrapping for O(1) time complexity.
 *
 * @author    suyan
 * @date      2026-07-09
 * @version   2.1.0
 *****************************************************************************/
#ifndef MKRT_QUEUE_H_
#define MKRT_QUEUE_H_

#ifdef __cplusplus
extern "C" {
#endif


//******************************* Includes **********************************//

/* 0.come from C standard library headers. */
/** If you are not using standard C library variable types, 
 * please replace the corresponding files.
 */
#include <stdbool.h>

/* 1.come from mkrt library headers.       */  
#include "mkrt_types.h"


//******************************* Includes **********************************//


//****************************** Declaring **********************************//

/**
 * @brief   Initialize a micro-kernel event queue.
 * @param   q        Pointer to the queue handle.
 * @param   storage  Pointer to the array backing the queue.
 * @param   capacity Number of slots (MUST be a power of 2).
 * @return  mkrt_status_t MKRT_OK on success.
 */
mkrt_status_t mkrt_queue_init(mkrt_queue_t *q,
                              mkrt_event_msg_t *storage,
                              uint32_t capacity);

/**
 * @brief   Reset a queue to its empty state.
 * @note    Does not free dynamic payloads inside events.
 * @param   q        Pointer to the queue handle.
 * @return  mkrt_status_t MKRT_OK on success.
 */
mkrt_status_t mkrt_queue_reset(mkrt_queue_t *q);

/**
 * @brief   Enqueue an event into the queue.
 * @param   q        Pointer to the queue handle.
 * @param   evt      Pointer to the event message to copy.
 * @param   ctx      Calling context (Task or ISR).
 * @return  mkrt_status_t MKRT_OK or MKRT_ERR_FULL.
 */
mkrt_status_t mkrt_queue_enqueue(mkrt_queue_t *q,
                                 const mkrt_event_msg_t *evt,
                                 mkrt_context_t ctx);

/**
 * @brief   Dequeue an event from the queue.
 * @param   q        Pointer to the queue handle.
 * @param   evt      Pointer to the buffer to receive the event.
 * @return  mkrt_status_t MKRT_OK or MKRT_ERR_EMPTY.
 */
mkrt_status_t mkrt_queue_dequeue(mkrt_queue_t *q,
                                 mkrt_event_msg_t *evt);

/**
 * @brief   Check if the queue is currently empty.
 * @param   q        Pointer to the queue handle.
 * @return  bool     true if empty or invalid, false otherwise.
 */
bool mkrt_queue_is_empty(const mkrt_queue_t *q);

/**
 * @brief   Check if the queue is currently full.
 * @param   q        Pointer to the queue handle.
 * @return  bool     true if full or invalid, false otherwise.
 */
bool mkrt_queue_is_full(const mkrt_queue_t *q);

/**
 * @brief   Get the number of pending events in the queue.
 * @param   q        Pointer to the queue handle.
 * @return  uint32_t Number of elements (0 if invalid).
 */
uint32_t mkrt_queue_get_count(const mkrt_queue_t *q);

/**
 * @brief   Get the total storage capacity allocated.
 * @param   q        Pointer to the queue handle.
 * @return  uint32_t Total physical slots.
 */
uint32_t mkrt_queue_get_slot_capacity(const mkrt_queue_t *q);

/**
 * @brief   Get the maximum usable capacity (Capacity - 1).
 * @param   q        Pointer to the queue handle.
 * @return  uint32_t Usable slots.
 */
uint32_t mkrt_queue_get_usable_capacity(const mkrt_queue_t *q);


//****************************** Declaring **********************************//


#ifdef __cplusplus
}
#endif


#endif /* MKRT_QUEUE_H_ */


/************************ (C) COPYRIGHT 2026 suyan *********END OF FILE*******/

