/******************************************************************************
 * @file      mkrt_queue.c
 * @brief     Lock-free Ring Buffer Queue Implementation (with Canary)
 *****************************************************************************/

//******************************* Includes **********************************//

#include <string.h>
#include "mkrt_queue.h"
#include "mkrt_def.h"
#include "mkrt_port.h"

//******************************* Defines ***********************************//

/* Magic word for memory corruption detection */
#if (MKRT_CFG_USE_QUEUE_CANARY > 0)
#define MKRT_QUEUE_CANARY_MAGIC  0xDEADBEEFu
#endif

/* Fallback assertion macro if not defined by port layer */
#ifndef MKRT_ASSERT
#define MKRT_ASSERT(expr) \
    do { if (!(expr)) { while(1) {} } } while(0)
#endif


//******************************* Defines ***********************************//


//******************************* Implementation ****************************//

/**
 * @brief   Internal helper: Check queue structure integrity and canary.
 * @param[in]  q  Pointer to the queue control block.
 * @retval true   Queue is valid and intact.
 * @retval false  Queue is invalid or memory is corrupted.
 */
static bool mkrt_queue_is_valid(const mkrt_queue_t *q)
{
    /* 1. Basic null check */
    if ((MKRT_NULL == q) || (MKRT_NULL == q->buffer))
    {
        return false;
    }

    /* 2. Capacity must be >= 2 */
    if (q->capacity < 2u)
    {
        return false;
    }

    /* 3. Capacity must be a power of 2 */
    if ((q->capacity & (q->capacity - 1u)) != 0u)
    {
        return false;
    }

    /* 4. Mask match check */
    if (q->mask != (q->capacity - 1u))
    {
        return false;
    }

    /* 5. Index bounds check */
    if ((q->rd_idx > q->mask) || (q->wr_idx > q->mask))
    {
        return false;
    }

#if (MKRT_CFG_USE_QUEUE_CANARY > 0)
    /* 6. Canary check (Memory Overflow Detection) */
    uint32_t *head_canary = (uint32_t *)(q->buffer - 1);
    uint32_t *tail_canary = (uint32_t *)(q->buffer + q->capacity);
    
    if ((*head_canary != MKRT_QUEUE_CANARY_MAGIC) || 
        (*tail_canary != MKRT_QUEUE_CANARY_MAGIC))
    {
        /* Canary killed! Queue buffer overflow detected. 
         * Trigger system-level assertion to freeze the CPU. */
        MKRT_ASSERT(0);
        return false;
    }
#endif

    return true;
}

/**
 * @brief   Internal helper: Check if queue is empty (Unlocked).
 * @param[in]  q  Pointer to the queue.
 * @retval true   Queue is empty.
 * @retval false  Queue is not empty.
 */
static bool mkrt_queue_is_empty_unlocked(const mkrt_queue_t *q)
{
    return (q->rd_idx == q->wr_idx);
}

/**
 * @brief   Internal helper: Check if queue is full (Unlocked).
 * @param[in]  q  Pointer to the queue.
 * @retval true   Queue is full.
 * @retval false  Queue is not full.
 */
static bool mkrt_queue_is_full_unlocked(const mkrt_queue_t *q)
{
    uint32_t next_wr = (q->wr_idx + 1u) & q->mask;
    return (next_wr == q->rd_idx);
}

/**
 * @brief   Internal helper: Get current item count (Unlocked).
 * @param[in]  q  Pointer to the queue.
 * @return uint32_t Number of items in the queue.
 */
static uint32_t mkrt_queue_get_count_unlocked(const mkrt_queue_t *q)
{
    return (q->wr_idx - q->rd_idx) & q->mask;
}

/**
 * @brief Initialize the ring buffer queue.
 * @note  If CANARY is enabled, storage array MUST be size (capacity + 2).
 * 
 * @param[in]  q         Pointer to the queue control block.
 * @param[in]  storage   User allocated array for queue storage.
 * @param[in]  capacity  Maximum number of items (must be power of 2).
 * @retval MKRT_OK         Initialize successfully.
 * @retval MKRT_ERR_PARAM  Invalid parameters.
 */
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

    /* 2. Setup storage and Canary protection */
#if (MKRT_CFG_USE_QUEUE_CANARY > 0)
    /* Shift buffer by 1 slot to leave room for head canary */
    q->buffer = storage + 1; 

    /* Write magic word to head and tail boundary */
    uint32_t *head_canary = (uint32_t *)(q->buffer - 1);
    uint32_t *tail_canary = (uint32_t *)(q->buffer + capacity);
    *head_canary = MKRT_QUEUE_CANARY_MAGIC;
    *tail_canary = MKRT_QUEUE_CANARY_MAGIC;
#else
    q->buffer = storage;
#endif

    /* 3. Initialize queue state */
    q->wr_idx   = 0;
    q->rd_idx   = 0;
    q->capacity = capacity;
    q->mask     = capacity - 1u;

    /* 4. Clear actual physical usable storage */
    (void)memset(q->buffer, 0, sizeof(mkrt_event_msg_t) * capacity);

    return MKRT_OK;
}

/**
 * @brief Reset the queue to an empty state safely.
 * 
 * @param[in]  q  Pointer to the queue control block.
 * @retval MKRT_OK         Reset successfully.
 * @retval MKRT_ERR_PARAM  Invalid parameters.
 * @retval MKRT_ERR_STATE  Queue is corrupted.
 */
mkrt_status_t mkrt_queue_reset(mkrt_queue_t *q)
{
    /* 1. Safety checks */
    if (false == mkrt_queue_is_valid(q))
    {
        return MKRT_ERR_STATE;
    }

    /* 2. Reset under critical section */
    uint32_t irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);
    
    q->wr_idx = 0;
    q->rd_idx = 0;
    (void)memset(q->buffer, 0, sizeof(mkrt_event_msg_t) * q->capacity);

#if (MKRT_CFG_USE_QUEUE_CANARY > 0)
    /* Restore canary just in case they were altered legitimately */
    uint32_t *head = (uint32_t *)(q->buffer - 1);
    uint32_t *tail = (uint32_t *)(q->buffer + q->capacity);
    *head = MKRT_QUEUE_CANARY_MAGIC;
    *tail = MKRT_QUEUE_CANARY_MAGIC;
#endif

    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK, irq_status);

    return MKRT_OK;
}

/**
 * @brief Enqueue an event message into the ring buffer.
 * 
 * @param[in]  q    Pointer to the queue control block.
 * @param[in]  evt  Pointer to the event message to push.
 * @param[in]  ctx  Calling context (TASK or ISR).
 * @retval MKRT_OK         Enqueue successfully.
 * @retval MKRT_ERR_PARAM  Invalid parameters.
 * @retval MKRT_ERR_STATE  Queue is corrupted.
 * @retval MKRT_ERR_FULL   Queue is full.
 */
mkrt_status_t mkrt_queue_enqueue(mkrt_queue_t           *q,
                                 const mkrt_event_msg_t *evt,
                                 mkrt_context_t          ctx)
{
    /* 1. Safe checks (This implicitly checks the Canary) */
    if ((MKRT_NULL == q) || (MKRT_NULL == evt))
    {
        return MKRT_ERR_PARAM;
    }
    if ((ctx != MKRT_CONTEXT_TASK) && (ctx != MKRT_CONTEXT_ISR))
    {
        return MKRT_ERR_PARAM;
    }
    if (false == mkrt_queue_is_valid(q))
    {
        return MKRT_ERR_STATE;
    }

    uint32_t next_wr;
    uint32_t irq_status;

    /* 2. Enter critical section to protect queue indices */
    irq_status = MKRT_PORT_ENTER_CRITICAL(ctx);

    next_wr = (q->wr_idx + 1u) & q->mask;

    if (next_wr == q->rd_idx)
    {
        MKRT_PORT_EXIT_CRITICAL(ctx, irq_status);
        return MKRT_ERR_FULL;
    }

    /* 3. Write event payload */
    q->buffer[q->wr_idx] = *evt;
    q->wr_idx = next_wr;

    MKRT_PORT_EXIT_CRITICAL(ctx, irq_status);

    return MKRT_OK;
}

/**
 * @brief Dequeue an event message from the ring buffer.
 * 
 * @param[in]  q    Pointer to the queue control block.
 * @param[out] evt  Pointer to receive the event data.
 * @retval MKRT_OK         Dequeue successfully.
 * @retval MKRT_ERR_PARAM  Invalid parameters.
 * @retval MKRT_ERR_STATE  Queue is corrupted.
 * @retval MKRT_ERR_EMPTY  Queue is empty.
 */
mkrt_status_t mkrt_queue_dequeue(mkrt_queue_t     *q,
                                 mkrt_event_msg_t *evt)
{
    /* 1. Safe checks (This implicitly checks the Canary) */
    if ((MKRT_NULL == q) || (MKRT_NULL == evt))
    {
        return MKRT_ERR_PARAM;
    }
    if (false == mkrt_queue_is_valid(q)) 
    {
        return MKRT_ERR_STATE;
    }

    uint32_t old_rd;
    uint32_t irq_status;
    
    /* 2. Lock and check if empty */
    irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);
    
    if (mkrt_queue_is_empty_unlocked(q))
    {
        MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK, irq_status);
        return MKRT_ERR_EMPTY;
    }

    /* 3. Read event payload */
    old_rd = q->rd_idx;
    *evt   = q->buffer[old_rd];

    /* Optional security clearance of physical memory */
#if (MKRT_CFG_QUEUE_CLEAR_ON_DEQUEUE > 0)
    (void)memset(&q->buffer[old_rd], 0, sizeof(mkrt_event_msg_t));
#endif

    /* 4. Move read index forward */
    q->rd_idx = (old_rd + 1u) & q->mask;
    
    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK, irq_status);

    return MKRT_OK;
}

/**
 * @brief Check if the queue is empty.
 * @param[in] q Pointer to the queue.
 * @return bool true if empty, false otherwise.
 */
bool mkrt_queue_is_empty(const mkrt_queue_t *q)
{
    bool empty;
    uint32_t irq_status;

    if (false == mkrt_queue_is_valid(q))
    {
        return true; /* Defensive fallback */
    }

    irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);
    empty = mkrt_queue_is_empty_unlocked(q);
    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK, irq_status);

    return empty;
}

/**
 * @brief Check if the queue is full.
 * @param[in] q Pointer to the queue.
 * @return bool true if full, false otherwise.
 */
bool mkrt_queue_is_full(const mkrt_queue_t *q)
{
    bool full;
    uint32_t irq_status;

    if (false == mkrt_queue_is_valid(q))
    {
        return true; /* Defensive fallback */
    }

    irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);
    full = mkrt_queue_is_full_unlocked(q);
    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK, irq_status);

    return full;
}

/**
 * @brief Get the number of items currently in the queue.
 * @param[in] q Pointer to the queue.
 * @return uint32_t Current item count.
 */
uint32_t mkrt_queue_get_count(const mkrt_queue_t *q)
{
    uint32_t count;
    uint32_t irq_status;

    if (false == mkrt_queue_is_valid(q))
    {
        return 0u; 
    }

    irq_status = MKRT_PORT_ENTER_CRITICAL(MKRT_CONTEXT_TASK);
    count = mkrt_queue_get_count_unlocked(q);
    MKRT_PORT_EXIT_CRITICAL(MKRT_CONTEXT_TASK, irq_status);

    return count;
}

/**
 * @brief Get total physical slot capacity of the queue.
 * @param[in] q Pointer to the queue.
 * @return uint32_t Total physical capacity.
 */
uint32_t mkrt_queue_get_slot_capacity(const mkrt_queue_t *q)
{
    if (false == mkrt_queue_is_valid(q))
    {
        return 0u; 
    }

    return q->capacity;
}

/**
 * @brief Get the maximum usable item capacity (capacity - 1).
 * @param[in] q Pointer to the queue.
 * @return uint32_t Maximum usable capacity.
 */
uint32_t mkrt_queue_get_usable_capacity(const mkrt_queue_t *q)
{
    if (false == mkrt_queue_is_valid(q))
    {
        return 0u; 
    }

    return (q->capacity - 1u);
}


//******************************* Implementation ****************************//


/************************ (C) COPYRIGHT 2026 suyan *********END OF FILE*******/
