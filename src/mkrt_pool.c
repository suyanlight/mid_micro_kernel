
#include "mkrt_pool.h"
#include "mkrt_port.h"


#define MKRT_ALIGN_UP(size, align) (((size) + (align) - 1) & ~((align) - 1))

mkrt_status_t mkrt_pool_init(mkrt_pool_t* pool, 
                             void*        buffer, 
                             uint32_t     buffer_size, 
                             uint32_t     block_size    )
{
     /* 1.Check parameters. */
    if ( pool        == NULL || 
         buffer      == NULL || 
         buffer_size == 0    ||
         block_size  == 0        )
    {
        return MKRT_ERR_PARAM;
    }

    /**
     * 2.Check buffer size.
     *   Add a section on top of the block memory to store the next address.
     *   Actual size: block_size + sizeof(void*).
     */
    uint32_t align = MKRT_ALIGN_UP(block_size, sizeof(void*));
    if ( buffer_size < align )
    {
        return MKRT_ERR_PARAM;
    }
    /* 3.Check block number. */
    uint32_t block_num = buffer_size / align;
    if ( 0 == block_num )
    {
        return MKRT_ERR_PARAM;
    }

    /* 4.Link the blocks together. */
    uint8_t* current_block = (uint8_t*)buffer;
    for ( uint32_t i = 0; i < block_num - 1; i++ )
    {
       
        void** next_block = (void**)(current_block);
        *next_block = (void*)(current_block + align);
        current_block += align;

    }


    /* 5.Set the last block's next address to NULL. */
    *(void**)current_block = NULL;

    /* 6.Initialize the pool structure. */
    pool->first_list        = buffer; 
    pool->single_block_size = align;
    pool->total_blocks      = block_num;
    pool->free_blocks       = block_num;
 
    return MKRT_OK;
}


mkrt_status_t mkrt_pool_alloc(mkrt_pool_t *pool, void **block, mkrt_context_t ctx)
{
    /* 1.Check parameters. */
    if ( pool == NULL || block == NULL )
    {
        return MKRT_ERR_PARAM;
    }

    /* 2.Check if there is a free block. */
    mkrt_port_irq_state_t irq_state = MKRT_PORT_ENTER_CRITICAL(ctx);
    if ( pool->free_blocks == 0 )
    {
        MKRT_PORT_EXIT_CRITICAL(ctx, irq_state);
        return MKRT_ERR_EMPTY;
    }

    /* 3.Get the first free block. */
    *block = pool->first_list;

    /* 4.Update the first free block. */
    pool->first_list = *(void**)pool->first_list;
    pool->free_blocks--;
    MKRT_PORT_EXIT_CRITICAL(ctx, irq_state);

    return MKRT_OK;
}