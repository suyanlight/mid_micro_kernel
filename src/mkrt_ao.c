/******************************************************************************
 * @file      mkrt_ao.c
 * @brief     Active Object (AO) Base Class Implementation.
 *****************************************************************************/

#include "mkrt_ao.h"
#include "mkrt_port.h"
#include "mkrt_conf.h"

/* Fallback assertion macro */
#ifndef MKRT_ASSERT
#if (MKRT_CFG_USE_ASSERT > 0)
#define MKRT_ASSERT(expr) do { if (!(expr)) { while(1){} } } while(0)
#else
#define MKRT_ASSERT(expr) (void)(expr)
#endif
#endif

/**
 * @brief Initialize an Active Object instance.
 */
mkrt_status_t mkrt_ao_init(mkrt_active_object_t *ao, uint8_t id, 
                           int (*dispatch)(mkrt_active_object_t *, 
                                           mkrt_event_msg_t *))
{
    /* 1. Safe checks */
    if ((MKRT_NULL == ao) || (MKRT_NULL == dispatch))
    {
        return MKRT_ERR_PARAM;
    }

    /* 2. Setup AO fundamental attributes */
    ao->active_object_id = id;
    ao->pf_dispatch      = dispatch;
    ao->delay_deadline   = 0;
    
    /* Initialize protothread state (0 means PT_INIT) */
    /* ao->pt_state = 0; (Assuming mkrt_pt_t is an integer type) */

    /* 3. Initialize the lock-free queue embedded in the AO */
    uint32_t q_capacity = MKRT_CFG_AO_QUEUE_CAPACITY;
    return mkrt_queue_init(&ao->queue, ao->queue_storage, q_capacity);
}

/**
 * @brief Post an event to the Active Object's exclusive queue.
 */
mkrt_status_t mkrt_ao_post(mkrt_active_object_t *ao, 
                           const mkrt_event_msg_t *event,
                           mkrt_context_t ctx)
{
    if ((MKRT_NULL == ao) || (MKRT_NULL == event))
    {
        return MKRT_ERR_PARAM;
    }

#if (MKRT_CFG_USE_STRICT_MEM_CHECK > 0)
    /* 
     * 🛡️ STRICT MEMORY CHECK (Anti-Dangling Pointer)
     * Heuristic: If the event pointer is too close to the current stack 
     * frame's local variables, it's highly likely a stack allocation. 
     * Posting stack memory across threads/AOs is fatal!
     */
    uint32_t  dummy_local;
    uintptr_t local_addr = (uintptr_t)&dummy_local;
    uintptr_t evt_addr   = (uintptr_t)event;
    uintptr_t diff;
    
    diff = (local_addr > evt_addr) ? (local_addr - evt_addr) : 
                                     (evt_addr - local_addr);
                                     
    /* If the address distance is within 4KB, consider it a stack variable */
    if (diff < 4096u)
    {
        /* HALT: User attempted to post a local stack variable! */
        MKRT_ASSERT(0);
        return MKRT_ERR_PARAM;
    }
#endif

    /* Safely push into the AO's ring buffer */
    return mkrt_queue_enqueue(&ao->queue, event, ctx);
}

/**
 * @brief Let the Active Object process one event from its queue.
 */
mkrt_status_t mkrt_ao_dispatch_once(mkrt_active_object_t *ao)
{
    if (MKRT_NULL == ao)
    {
        return MKRT_ERR_PARAM;
    }

    mkrt_event_msg_t event_copy;
    mkrt_status_t    res;

    /* 1. Try to pull an event from the lock-free queue */
    res = mkrt_queue_dequeue(&ao->queue, &event_copy);
    
    /* 2. If an event exists, hand it over to the brain (callback) */
    if (MKRT_OK == res)
    {
        if (ao->pf_dispatch != MKRT_NULL)
        {
            /* Trigger the Polymorphic State Machine */
            (void)ao->pf_dispatch(ao, &event_copy);
            
            /* 
             * NOTE: If the event payload contained pointers from the 
             * MSG_POOL, they should be freed inside pf_dispatch.
             */
        }
    }

    return res;
}
