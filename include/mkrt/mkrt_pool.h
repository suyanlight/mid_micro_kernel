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

#include "mkrt_def.h"
#include <stdint.h>
#include <stddef.h>

/* 内存池控制块 */
typedef struct mkrt_pool {
    void*    first_list;           /* 指向当前链表中第一个空闲块的指针 */
    uint32_t single_block_size;    /* 每个内存块的实际大小（经过对齐后的真实大小） */
    uint32_t total_blocks;         /* 该池子最多能容纳的块数量 */
    uint32_t free_blocks;          /* 当前剩余空闲块数量 */
} mkrt_pool_t;

/**
 * @brief 初始化内存池
 * 
 * @param pool         池控制块指针
 * @param buffer       用户静态分配的一整块内存数组
 * @param buffer_size  这块 buffer 的总字节数
 * @param block_size   用户期望的单个块大小
 * @return mkrt_status_t MKRT_OK 或错误码
 */
mkrt_status_t mkrt_pool_init(mkrt_pool_t *pool, void *buffer, uint32_t buffer_size, uint32_t block_size);

/**
 * @brief 申请一个内存块 (O(1) 极速分配)
 * 
 * @param pool   池控制块指针
 * @param block  [输出参数] 用于接收分配到的内存块地址的二级指针
 * @param ctx    调用上下文
 * @return mkrt_status_t MKRT_OK(成功), MKRT_ERR_PARAM(参数错误), MKRT_ERR_EMPTY(池已空)
 */
mkrt_status_t mkrt_pool_alloc(mkrt_pool_t *pool, void **block, mkrt_context_t ctx);

/**
 * @brief 释放一个内存块 (O(1) 极速释放)
 * 
 * @param pool   池控制块指针
 * @param block  需要归还的内存块指针
 * @param ctx    调用上下文
 * @return mkrt_status_t MKRT_OK(成功), MKRT_ERR_PARAM(参数错误)
 */
mkrt_status_t mkrt_pool_free(mkrt_pool_t *pool, void *block, mkrt_context_t ctx);

/**
 * @brief 获取当前剩余空闲块数量
 */
uint32_t mkrt_pool_get_free_count(mkrt_pool_t *pool);

#ifdef __cplusplus
}
#endif

#endif /* MKRT_POOL_H */