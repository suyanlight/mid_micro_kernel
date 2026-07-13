/******************************************************************************
 * @file      mkrt_types.h
 * @brief     Core Data Structures and Types for the Micro-Kernel
 *
 * @details   This file defines the fundamental data types, enumerations, 
 * and structures used throughout the MKRT (Micro-Kernel RT) 
 * ecosystem. It includes definitions for system status codes, 
 * event messages, lock-free queues, and the base Active Object 
 * (AO) class. 
 * * Adhering to OOP-C principles, the active object structure 
 * must be inherited (placed as the first member) by user 
 * application objects.
 *
 * @author    suyan
 * @date      2026-07-08
 * @version   2.1.0
 * @copyright (C) COPYRIGHT 2026 suyan. All rights reserved.
 *****************************************************************************/
#ifndef MKRT_TYPES_H
#define MKRT_TYPES_H    

#ifdef __cplusplus
extern "C" {
#endif


//******************************* Includes **********************************//

/* 0.come from C standard library headers. */
/** If you are not using standard C library variable types, 
 * please replace the corresponding files.
 */
#include <stdint.h>
#include <stdbool.h>

/* 1.come from mkrt library headers.       */           
#include "mkrt_def.h"


//******************************* Includes **********************************//


//******************************** Defines  *********************************//

/**
 * @name   Coroutine Return Codes.
 * @brief  Defines the execution status of the protothread.
 */
#define PT_WAITING    0  /* Waiting for a certain condition.         */
#define PT_YIELDED    1  /* Voluntarily yielded CPU.                 */
#define PT_EXITED     2  /* Was forcibly exited.                     */
#define PT_ENDED      3  /* Completed execution normally.            */


#define PT_INITVALUE  0  /* Initial state value for coroutine.       */

/**
 * @brief Protothread context structure.
 * @details Stores the execution state (line number) of the coroutine.
 */
typedef struct mkrt_pt
{
    uint16_t line;
} mkrt_pt_t;

/**
 * @brief  Status return codes for event queue operations.
 */
typedef enum
{
    /* Operation completed successfully.            */
    MKRT_QUEUE_OK     = 0,  
    /* Queue is full, enqueue operation failed.     */
    MKRT_QUEUE_FULL   = 1, 
    /* Queue is empty, dequeue operation failed.    */ 
    MKRT_QUEUE_EMPTY  = 2,  
    /* Internal error or unexpected state detected. */
    MKRT_QUEUE_ERR    = 3   
} mkrt_queue_status_t;

/**
 * @brief   Event parameter payload types.
 * @details Defines how the event payload data is passed and managed 
 * by the kernel, especially for memory lifecycle control.
 */
typedef enum
{
    /* No parameter payload attached to this event.         */
    MKRT_PARAM_NONE = 0,
    /* Parameter is a pointer to static/global memory.      */
    /* The kernel will NOT attempt to free this memory.     */
    MKRT_PARAM_REF,
    /* Parameter is dynamically allocated from a msg pool.  */
    /* The kernel MUST auto-free it after AO processes it.  */
    MKRT_PARAM_POOL,
    /* Parameter is a direct raw 32-bit value.              */
    MKRT_PARAM_VALUE
} mkrt_param_type_t;

/**
 * @brief   Advanced structure representing an event message packet.
 * @details Used for routing asynchronous signals and data payloads. 
 *          Upgraded with a union and lifecycle tracking to safely 
 *          handle by-value data, static references, and dynamic 
 *          pool-allocated blocks without memory leaks.
 */
typedef struct mkrt_event_msg
{
    /* Target Active Object ID for message routing.         */
    uint8_t target_id;
    /* Signal/event type identifier.                        */
    uint8_t event_signal;
    /* Payload type tag (mapped to mkrt_param_type_t).      */
    uint8_t param_type;
    /* Reserved for strict 4-byte memory alignment.         */
    uint8_t reserved;

    /* Payload union to maximize RAM efficiency.            */
    union
    {
        /* Used when param_type is MKRT_PARAM_REF or POOL.  */
        void     *ptr;
        /* Used when param_type is MKRT_PARAM_VALUE.        */
        uint32_t value;
    } param;

    /* Pointer to the origin memory pool (if applicable).   */
    /* Used by the scheduler for auto-garbage collection.   */
    void *owner_pool;
} mkrt_event_msg_t;

/**
 * @brief   Lock-free SPSC queue handle (per-AO).
 * @details Each Active Object holds one of these as its private event inbox.
 *          The buffer pointer, read/write indices, 
 *          and bitmask wrap provide O(1) enqueue/dequeue 
 *          without modulo division or critical sections on single-producer.
 */
typedef struct mkrt_queue
{
    /* Pointer to ring buffer storage.             */
    mkrt_event_msg_t*   buffer; 
    /* Consumer read index (updated by scheduler). */
    volatile uint32_t   rd_idx; 
    /* Producer write index (updated by ISRs).     */
    volatile uint32_t   wr_idx; 
    /* total slot count, must be power of 2.       */
    uint32_t            capacity;   
    /* Capacity-1, for bitmask wrapping.           */
    uint32_t            mask;   
} mkrt_queue_t;

/**
 * @brief   Structure representing an Active Object (AO) base class.
 * @details Serves as the super class in OOP-C. Business modules must embed 
 *          this structure as their first member 
 *          to achieve inheritance and state tracking.
 *          Each AO now carries its own lock-free event queue 
 *          and a delay deadline field.
 *          for protothread-based blocking delays.
 */
typedef struct mkrt_active_object
{
    /* Unique AO ID used for O(1) routing table.          */   
    uint8_t         active_object_id; 
    /* Embedded protothread context for execution state.  */  
    mkrt_pt_t       pt_state;        
    /** 
     * @brief       AO's polymorphic event handler function pointer.
     * @param ao    Pointer to the active object instance.
     * @param event Pointer to the incoming event message packet.
     * @return      int Protothread state exit code.
     */
    int (*pf_dispatch)(struct mkrt_active_object *ao, mkrt_event_msg_t *event);
    /* Per-AO lock-free event queue.                      */
    mkrt_queue_t        queue;   
    /* Inline queue buffer.                               */                 
    mkrt_event_msg_t    queue_storage[MKRT_CFG_AO_QUEUE_CAPACITY]; 
    /* Absolute tick deadline for MK_PT_DELAY.            */
    uint32_t            delay_deadline;     
} mkrt_active_object_t;

/**
 * @brief   Software timer control block.
 * @details Stored in a static array managed by the timer service.
 */
typedef struct mkrt_timer
{
    /* AO to receive the expiry event.              */
    uint8_t  target_id;     
    /* Event signal sent on expiry.                 */
    uint8_t  signal;   
    /* Reload value for repeat timers (ms).         */     
    uint32_t period_ms;    
    /* Absolute tick when the timer expires.        */ 
    uint32_t target_tick;   
    /* true  = periodic (auto-reload).              */
    /* false = one-shot (stops after firing).       */
    bool     repeat;        
    /* true  = timer is running.                    */                        
    bool     active;        
} mkrt_timer_t;

/**
 * @brief   Memory pool control block.
 * @details Stored in a static array managed by the memory service.
 */
typedef struct mkrt_pool
{
    /* Start address of the pool.                   */
    void*    start_addr;   
    /* End address of the pool.                     */     
    void*    end_addr;     
    /* First free block in the pool.                */     
    void*    first_list;        
    /* Size of each block in the pool.              */
    uint32_t single_block_size; 
    /* Total number of blocks in the pool.          */
    uint32_t total_blocks;   
    /* Number of free blocks in the pool.           */   
    uint32_t free_blocks;      
    /* MKRT_POOL_MAGIC = pool is initialized.       */
    uint32_t inited;           
} mkrt_pool_t;


//******************************** Defines  *********************************//


#ifdef __cplusplus
}
#endif


#endif /* MKRT_TYPES_H */


/************************ (C) COPYRIGHT 2026 suyan *********END OF FILE*******/
