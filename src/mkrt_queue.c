/******************************************************************************
 * @file      mkrt_queue.c
 * @brief     Lock-free Ring Buffer Queue Implementation
 * @author    suyan
 * @date      2026-07-09
 *****************************************************************************/

#include <string.h>
#include "mkrt_queue.h"
#include "mkrt_def.h"
#include "mkrt_port.h"

/**
 * @brief   Internal helper: Check queue structure integrity.
 */
static bool mkrt_queue_is_valid(const mkrt_queue_t *q)
{
    /* Check if queue structure is valid */
    if ((q == MKRT_NULL) || (q->buffer == MKRT_NULL))
    {
        return false;
    }

    if (q->capacity < 2u)
    {
        return false;
    }

    /* Capacity must be a power of 2 */
    if ((q->capacity & (q->capacity - 1u)) != 0u)
    {
        return false;
    }

    if (q->mask != (q->capacity - 1u))
    {
        return false;
    }

    if ((q->rd_idx > q->mask) || (q->wr_idx > q->mask))
    {
        return false;
    }

    return true;
}

/**
 * @brief   Internal helper: Check empty state (Unlocked).
 */
static bool mkrt_queue_is_empty_unlocked(const mkrt_queue_t *q)
{
    /* Check if queue is empty */
    return (q->rd_idx == q->wr_idx);
}

static bool mkrt_queue_is_full_unlocked(const mkrt_queue_t *q)
{
    uint32_t next_wr;

    next_wr = (q->wr_idx + 1u) & q->mask;

    return (next_wr == q->rd_idx);
}

static uint32_t mkrt_queue_get_count_unlocked(const mkrt_queue_t *q)
{
    return (q->wr_idx - q->rd_idx) & q->mask;
}

mkrt_status_t mkrt_queue_init(mkrt_queue_t      *q,
                              mkrt_event_msg_t  *storage,
                              uint32_t           capacity)
{
    /* 1. Check parameters */
    if ((MKRT_NULL == q) || (MKRT_NULL == storage))
    {
        return MKRT_ERR_PARAM;
    }
    if (capacity < 2u)
    {
        return MKRT_ERR_PARAM;
    }
    if (0 != (capacity & (capacity - 1u)))
    {
        return MKRT_ERR_PARAM;
    }

    /* 2. Initialize queue control block */
    q->buffer     = storage;
    q->wr_idx     = 0;
    q->rd_idx     = 0;
    q->capacity   = capacity;
    q->mask       = capacity - 1;

    /* 3. Clear physical storage */
    (void)memset(q->buffer, 0, sizeof(mkrt_event_msg_t) * capacity);

    return MKRT_OK;
}

mkrt_status_t mkrt_queue_reset(mkrt_queue_t *q)
{
    /* 1. Check parameters */
    if ((MKRT_NULL == q) || (MKRT_NULL == q->buffer))
    {
        return MKRT_ERR_PARAM;
    }
    if ((q->capacity < 2u) || (q->mask != (q->capacity - 1u)))
    {
        return MKRT_ERR_STATE;
    }

    /* 2. Reset queue under critical protection */   
    uint32_t irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);
    q->wr_idx = 0;
    q->rd_idx = 0;
    (void)memset(q->buffer, 0, sizeof(mkrt_event_msg_t) * q->capacity);
    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK,irq_status);

    return MKRT_OK;
}

mkrt_status_t mkrt_queue_enqueue(mkrt_queue_t           *q,
                                 const mkrt_event_msg_t *evt,
                                 mkrt_context_t          ctx)
{
    /* 1. Check parameters */
    if ((MKRT_NULL == q) || (MKRT_NULL == evt))
    {
        return MKRT_ERR_PARAM;
    }
    if ((ctx != MKRT_CONTEXT_TASK) && (ctx != MKRT_CONTEXT_ISR))
    {
        return MKRT_ERR_PARAM;
    }
    if (false == mkrt_queue_is_valid(q)) /* Fixed: Typo removed */
    {
        return MKRT_ERR_STATE;
    }

    uint32_t next_wr;
    uint32_t irq_status;

    /* 2. Enter critical section */
    /* Note: If MKRT_PORT_ENTER_CRITICAL takes context in your custom 
       port layer, adjust this call accordingly. */
    irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);

    next_wr = (q->wr_idx + 1u) & q->mask;

    if (next_wr == q->rd_idx)
    {
        MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK,irq_status);
        return MKRT_ERR_FULL;
    }

    /* 3. Write event payload */
    q->buffer[q->wr_idx] = *evt;
    q->wr_idx = next_wr;

    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK,irq_status);

    return MKRT_OK;
}

mkrt_status_t mkrt_queue_dequeue(mkrt_queue_t     *q,
                                 mkrt_event_msg_t *evt)
{
    /* 1. Check parameters */
    if ((MKRT_NULL == q) || (MKRT_NULL == evt))
    {
        return MKRT_ERR_PARAM;
    }
    if (false == mkrt_queue_is_valid(q)) /* Fixed */
    {
        return MKRT_ERR_STATE;
    }

    uint32_t old_rd;
    uint32_t irq_status;
    
    /* 2. Check if queue is empty */
    irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);
    if (mkrt_queue_is_empty_unlocked(q))
    {
        MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK,irq_status);
        return MKRT_ERR_EMPTY;
    }

    /* 3. Read event payload */
    old_rd = q->rd_idx;
    *evt   = q->buffer[old_rd];

    /* Optional security clearance */
#ifdef MKRT_CFG_QUEUE_CLEAR_ON_DEQUEUE
#if (MKRT_CFG_QUEUE_CLEAR_ON_DEQUEUE > 0)
    (void)memset(&q->buffer[old_rd], 0, sizeof(mkrt_event_msg_t));
#endif
#endif

    /* 4. Move read index forward */
    q->rd_idx = (old_rd + 1u) & q->mask;
    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK,irq_status);

    return MKRT_OK;
}

bool mkrt_queue_is_empty(const mkrt_queue_t *q)
{
    bool empty;
    uint32_t irq_status;

    if (false == mkrt_queue_is_valid(q))
    {
        /* Fixed: Defensive fallback, block reads if broken */
        return true; 
    }

    irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);
    empty = mkrt_queue_is_empty_unlocked(q);
    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK,irq_status);

    return empty;
}

bool mkrt_queue_is_full(const mkrt_queue_t *q)
{
    bool full;
    uint32_t irq_status;

    if (false == mkrt_queue_is_valid(q))
    {
        /* Fixed: Defensive fallback, block writes if broken */
        return true; 
    }

    irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);
    full    = mkrt_queue_is_full_unlocked(q);
    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK,irq_status);

    return full;
}

uint32_t mkrt_queue_get_count(const mkrt_queue_t *q)
{
    uint32_t count;
    uint32_t irq_status;

    if (false == mkrt_queue_is_valid(q))
    {
        /* Fixed: Defensive fallback */
        return 0u; 
    }

    irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);
    count = mkrt_queue_get_count_unlocked(q);
    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK,irq_status);

    return count;
}

uint32_t mkrt_queue_get_slot_capacity(const mkrt_queue_t *q)
{
    if (false == mkrt_queue_is_valid(q))
    {
        return 0u; /* Fixed */
    }

    return q->capacity;
}

uint32_t mkrt_queue_get_usable_capacity(const mkrt_queue_t *q)
{
    if (false == mkrt_queue_is_valid(q))
    {
        return 0u; /* Fixed */
    }

    if (q->capacity < 2u)
    {
        return 0u;
    }

    return q->capacity - 1u;
}
