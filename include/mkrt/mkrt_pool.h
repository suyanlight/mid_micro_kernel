/******************************************************************************
 * @file      mkrt_pool.h
 * @brief     Fixed-Size Memory Pool (O(1) Allocation)
 *
 * @details   Provides thread/ISR safe, zero-fragmentation memory allocation.
 *            Uses an intrusive singly-linked list to track free blocks, 
 *            meaning NO overhead RAM is required for block management.
 *****************************************************************************/
#ifndef MKRT_POOL_H
#define MKRT_POOL_H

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
#include "mkrt_types.h"


//******************************* Includes **********************************//


//****************************** Declaring **********************************//

/**
 * @brief Initialize a memory pool.
 * 
 * @param pool        Pointer to the pool control block.
 * @param buffer      Statically allocated memory array by the user.
 * @param buffer_size Total size of the buffer in bytes.
 * @param block_size  Desired size of a single block in bytes.
 * @return mkrt_status_t MKRT_OK on success, or an error code.
 */
mkrt_status_t mkrt_pool_init(mkrt_pool_t *pool, void *buffer, 
                             uint32_t buffer_size, uint32_t block_size);

/**
 * @brief Allocate a memory block (O(1) fast allocation).
 * 
 * @param pool  Pointer to the pool control block.
 * @param block [out] Double pointer to receive the allocated block 
 *              address.
 * @param ctx   Calling context.
 * @return mkrt_status_t MKRT_OK (success), MKRT_ERR_PARAM (invalid 
 *         parameter), or MKRT_ERR_EMPTY (pool is empty).
 */
mkrt_status_t mkrt_pool_alloc(mkrt_pool_t *pool, void **block, 
                              mkrt_context_t ctx);

/**
 * @brief Free a memory block (O(1) fast free).
 * 
 * @param pool  Pointer to the pool control block.
 * @param block Pointer to the memory block to be returned.
 * @param ctx   Calling context.
 * @return mkrt_status_t MKRT_OK (success), or MKRT_ERR_PARAM 
 *         (invalid parameter).
 */
mkrt_status_t mkrt_pool_free(mkrt_pool_t *pool, void *block, 
                             mkrt_context_t ctx);

/**
 * @brief Get the current number of free blocks.
 * 
 * @param pool Pointer to the pool control block.
 * @param ctx  Calling context.
 * @return uint32_t Number of currently available free blocks.
 */
uint32_t mkrt_pool_get_free_count(mkrt_pool_t *pool, mkrt_context_t ctx);


//****************************** Declaring **********************************//


#ifdef __cplusplus
}
#endif


#endif /* MKRT_POOL_H */


/************************ (C) COPYRIGHT 2026 suyan *********END OF FILE*******/