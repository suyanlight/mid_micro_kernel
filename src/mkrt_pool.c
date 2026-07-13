/******************************************************************************
 * @file      mkrt_pool.c
 * @brief     定长安全内存池实现
 *****************************************************************************/


 //******************************* Includes **********************************//

 /* 0.come from mkrt library headers.       */
#include "mkrt_pool.h"
#include "mkrt_port.h"


//******************************* Includes **********************************//


//******************************* Implementation ****************************//

/**
 * @brief Check if the given context is valid.
 * @param[in]  ctx  ctx.
 * @retval true  parameter is valid.
 * @retval false parameter is invalid.
 */
static bool mkrt_context_is_valid(mkrt_context_t ctx)
{
    /* 1. check parameter is valid. */
    return ( ( MKRT_CONTEXT_TASK == ctx ) || ( ctx == MKRT_CONTEXT_ISR ) );
}

/**
 * @brief Check if the given pool is valid.
 * @param[in]  pool  pool.
 * @retval true  parameter is valid.
 * @retval false parameter is invalid.
 */
static bool mkrt_pool_is_valid(const mkrt_pool_t *pool)
{
    /* 1. check parameter is valid. */
    if ( MKRT_NULL == pool )
    {
        return false;
    }

    /* 2. check pool initialized. */
    if ( pool->inited != MKRT_POOL_MAGIC )
    {
        return false;
    }

    /* 3. check pool size */
    if ( ( pool->single_block_size < sizeof(void *) ) ||
         ( pool->total_blocks == 0u )                 ||
         ( pool->free_blocks > pool->total_blocks )        )
    {
        return false;
    }

    /* 4. check free_blocks vs list logic */
    /* If there are free blocks, the list must NOT be NULL. */
    if ( ( pool->free_blocks > 0u ) && ( MKRT_NULL == pool->first_list ) )
    {
        return false;
    }
    /* If there are NO free blocks, the list MUST be NULL. */
    if ( ( pool->free_blocks == 0u ) && ( MKRT_NULL != pool->first_list ) )
    {
        return false;
    }

    /* 5. check pool address boundary. */
    if ( ( MKRT_NULL == pool->start_addr )       ||
         ( MKRT_NULL == pool->end_addr )         ||
         ( pool->start_addr >= pool->end_addr )      )
    {
        return false;
    }

    uintptr_t expected_end = (uintptr_t)pool->start_addr +
                             ((uintptr_t)pool->single_block_size *
                              (uintptr_t)pool->total_blocks         );

    if ( (uintptr_t)pool->end_addr != expected_end )
    {
        return false;
    }

    return true;
}

/**
 * @brief Check if a block is already in the free list to prevent Double Free.
 * @note  WARNING: This is an O(N) operation. Use with caution in critical sections.
 * @param[in]  pool   pool.
 * @param[in]  block  block.
 * @retval true  block is already in the free list (Double free detected).
 * @retval false block is not in the free list.
 */
static bool mkrt_pool_is_block_free_unlocked(const mkrt_pool_t *pool,
                                             const void *block)
{
    void *node;
    uint32_t count;

    node = pool->first_list;
    count = 0u;

    /* O(N) Traversal - Security over performance. */
    while ((node != MKRT_NULL) &&
           (count < pool->free_blocks))
    {
        if (node == block)
        {
            return true;
        }

        node = *(void **)node;
        count++;
    }

    return false;
}

/**
 * @brief Initialize the fixed-size memory pool.
 * @param[in]  pool         pool.
 * @param[in]  buffer       buffer.
 * @param[in]  buffer_size  buffer_size.
 * @param[in]  block_size   block_size.
 * @retval MKRT_OK         Initialize successfully.
 * @retval MKRT_ERR_PARAM  Invalid parameters.
 */
mkrt_status_t mkrt_pool_init(mkrt_pool_t* pool, 
                             void*        buffer, 
                             uint32_t     buffer_size, 
                             uint32_t     block_size)
{
    /* 1. check parameters. */
    if ( NULL == pool        || 
         NULL == buffer      || 
         0    == buffer_size || 
         0    == block_size         )
    {
        return MKRT_ERR_PARAM;
    }

    /* check buffer alignment. */
    if (((uintptr_t)buffer % sizeof(void *)) != 0u)
    {
        return MKRT_ERR_PARAM;
    }

    /* 2. calc real block size. */
    uint32_t align = MKRT_ALIGN_UP(block_size, sizeof(void*));
    if ( buffer_size < align )
    {
        return MKRT_ERR_PARAM;
    }
    
    /* 3. calc max blocks. */
    uint32_t block_num = buffer_size / align;
    if ( 0 == block_num )
    {
        return MKRT_ERR_PARAM;
    }

    /* 4. Link the blocks together. */
    uint8_t* current_block = (uint8_t*)buffer;
    for ( uint32_t i = 0; i < block_num - 1; i++ )
    {
        void** next_block = (void**)(current_block);
        *next_block = (void*)(current_block + align);
        current_block += align;
    }

    /* 5. Set the last block's next address to NULL. */
    *(void**)current_block = NULL;

    /* 6. Initialize the pool structure. */
    pool->first_list        = buffer; 
    pool->single_block_size = align;
    pool->total_blocks      = block_num;
    pool->free_blocks       = block_num;
    
    /* 7. record boundary. */
    pool->start_addr        = buffer;
    pool->end_addr          = (void *)((uint8_t *)buffer + (block_num * align));
 
    /* 8. set magic number. */
    pool->inited            = MKRT_POOL_MAGIC;
    
    return MKRT_OK;
}

/**
 * @brief Allocate a block from the memory pool.
 * @param[in]  pool   pool.
 * @param[in]  block  block.
 * @param[in]  ctx    ctx.
 * @retval MKRT_OK         Allocate successfully.
 * @retval MKRT_ERR_PARAM  Invalid parameters.
 * @retval MKRT_ERR_EMPTY  Pool is empty.
 */
mkrt_status_t mkrt_pool_alloc(mkrt_pool_t *pool, void **block, mkrt_context_t ctx)
{
    /* 1. safe check. */
    if ( NULL == block )
    {
        return MKRT_ERR_PARAM;
    }

    *block = MKRT_NULL;

    if ( false == mkrt_pool_is_valid(pool) )
    {
        return MKRT_ERR_PARAM;
    }
    if ( false == mkrt_context_is_valid(ctx) )
    {
        return MKRT_ERR_PARAM;
    }

    /* 2. check if there is a free block. */
    mkrt_port_irq_state_t irq_state = MKRT_PORT_ENTER_CRITICAL(ctx);
    if ( 0 == pool->free_blocks )
    {
        MKRT_PORT_EXIT_CRITICAL(ctx, irq_state);
        return MKRT_ERR_EMPTY;
    }

    /* 3. get the first free block. */
    *block = pool->first_list;

    /* 4. update the first free block. */
    pool->first_list = *(void**)pool->first_list;
    pool->free_blocks--;
    
    MKRT_PORT_EXIT_CRITICAL(ctx, irq_state);

    return MKRT_OK;
}

/**
 * @brief Free a block back to the memory pool.
 * @param[in]  pool   pool.
 * @param[in]  block  block.
 * @param[in]  ctx    ctx.
 * @retval MKRT_OK         Free successfully.
 * @retval MKRT_ERR_PARAM  Invalid parameters or block pointer.
 * @retval MKRT_ERR_STATE  Double free detected.
 */
mkrt_status_t mkrt_pool_free(mkrt_pool_t *pool, void *block, mkrt_context_t ctx)
{
    /* 1. safe check. */
    if ( NULL == block )
    {
        return MKRT_ERR_PARAM;
    }
    if ( false == mkrt_pool_is_valid(pool) )
    {
        return MKRT_ERR_PARAM;
    }
    if ( false == mkrt_context_is_valid(ctx) )
    {
        return MKRT_ERR_PARAM;
    }

    /* 2. boundary & alignment check. */
    uintptr_t p_block = (uintptr_t)block;
    uintptr_t p_start = (uintptr_t)pool->start_addr;
    uintptr_t p_end   = (uintptr_t)pool->end_addr;

    if ( (p_block < p_start) || (p_block >= p_end) )
    {
        return MKRT_ERR_PARAM; 
    }
    
    if ( (p_block - p_start) % pool->single_block_size != 0u )
    {
        return MKRT_ERR_PARAM; 
    }
    
    /* 3. free logic with critical section. */
    mkrt_port_irq_state_t irq_state = MKRT_PORT_ENTER_CRITICAL(ctx);   
    
    if ( pool->free_blocks >= pool->total_blocks )
    {
        MKRT_PORT_EXIT_CRITICAL(ctx, irq_state);
        return MKRT_ERR_PARAM; 
    }
    
#if MKRT_CFG_QUEUE_CLEAR_ON_DEQUEUE == 1u
    /* deep double-free check (O(N) cost). */
    if (mkrt_pool_is_block_free_unlocked(pool, block))
    {
        MKRT_PORT_EXIT_CRITICAL(ctx, irq_state);
        return MKRT_ERR_STATE;
    }
#endif /* MKRT_CFG_QUEUE_CLEAR_ON_DEQUEUE */

    /* 4. insert into list. */
    *(void**)block = pool->first_list;
    pool->first_list = block;
    pool->free_blocks++;
    
    MKRT_PORT_EXIT_CRITICAL(ctx, irq_state);

    return MKRT_OK;
}

/**
 * @brief Get the count of free blocks in the pool.
 * @param[in]  pool  pool.
 * @param[in]  ctx   ctx.
 * @retval count of free blocks.
 */
uint32_t mkrt_pool_get_free_count(mkrt_pool_t *pool, mkrt_context_t ctx)
{
    /* 1. safe check. */
    if ( false == mkrt_pool_is_valid(pool) ) 
    {
        return 0;
    }
    if ( false == mkrt_context_is_valid(ctx) )
    {
        return 0;
    }
    
    /* 2. Get the free block count. */
    mkrt_port_irq_state_t state = MKRT_PORT_ENTER_CRITICAL(ctx);
    uint32_t count = pool->free_blocks;
    MKRT_PORT_EXIT_CRITICAL(ctx, state);
    
    return count;
}


//******************************* Implementation ****************************//


/************************ (C) COPYRIGHT 2026 suyan *********END OF FILE*******/
