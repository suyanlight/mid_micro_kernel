#ifndef MKRT_DEF_H_
#define MKRT_DEF_H_

#ifdef __cplusplus
extern "C" {
#endif


//******************************* Includes **********************************//

/* 0.come from C standard library headers. */
/** If you are not using standard C library variable types, 
 * please replace the corresponding files.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>


//******************************* Includes **********************************//


/**
 * @brief   Micro-kernel version.
 */
#define MKRT_VERSION_MAJOR        2u
#define MKRT_VERSION_MINOR        1u
#define MKRT_VERSION_PATCH        0u
#define MKRT_VERSION_STRING       "2.1.0"

#define MKRT_VERSION_CODE          \
    ((MKRT_VERSION_MAJOR << 16) |  \
     (MKRT_VERSION_MINOR << 8)  |  \
     (MKRT_VERSION_PATCH))

/**
 * @brief   Scheduler modes.
 * @details Used to select the scheduler implementation.
 */
#define MKRT_SCHED_QUEUE          0u
#define MKRT_SCHED_BITMAP         1u

/**
 * @brief   Global status return codes for micro-kernel operations.
 * @details Used by various kernel APIs to indicate success or 
 *          specific failure reasons.
 */
typedef enum
{
    /* Operation completed successfully.                    */
    MKRT_OK = 0,

    /* Invalid parameter passed to the function.            */
    MKRT_ERR_PARAM,
    /* Object is in an invalid state for this operation.    */
    MKRT_ERR_STATE,
    /* Module or object has not been initialized.           */
    MKRT_ERR_NOT_INIT,
    /* Object or resource is currently not ready.           */
    MKRT_ERR_NOT_READY,
    /* Requested item or ID was not found.                  */
    MKRT_ERR_NOT_FOUND,
    /* Item or ID is already registered/exists.             */
    MKRT_ERR_ALREADY_EXISTS,

    /* Resource is full (e.g., table, message pool).        */
    MKRT_ERR_FULL,
    /* Resource is empty.                                   */
    MKRT_ERR_EMPTY,
    /* Insufficient memory (dynamic or static pool).        */
    MKRT_ERR_NO_MEM,
    /* Operation timed out before completion.               */
    MKRT_ERR_TIMEOUT,

    /* Requested operation or feature is not supported.     */
    MKRT_ERR_NOT_SUPPORTED,
    /* Caller does not have ownership of the resource.      */
    MKRT_ERR_OWNER,
    /* Severe internal kernel error or assertion failure.   */
    MKRT_ERR_INTERNAL
} mkrt_status_t;

/**
 * @brief   Execution context identifiers.
 * @details Used to distinguish whether the kernel API is being invoked 
 *          from a normal thread/main loop or an Interrupt Service Routine.
 */
typedef enum
{
    /* Executing in a standard task or main loop context.   */
    MKRT_CONTEXT_TASK = 0,
    /* Executing inside an Interrupt Service Routine (ISR). */
    MKRT_CONTEXT_ISR
} mkrt_context_t;

/* ========================================================================== */
/* User config + default config                                               */
/* ========================================================================== */

/*
 * -DMKRT_USER_CONF=\"project_mkrt_conf.h\"
 */
#ifdef MKRT_USER_CONF
#include MKRT_USER_CONF
#endif

#include "mkrt_conf_default.h"

/* ========================================================================== */
/* Config check                                                               */
/* ========================================================================== */

#if ((MKRT_CFG_AO_QUEUE_CAPACITY & (MKRT_CFG_AO_QUEUE_CAPACITY - 1u)) != 0u)
#error "MKRT_CFG_AO_QUEUE_CAPACITY must be power of 2"
#endif

#if (MKRT_CFG_AO_QUEUE_CAPACITY < 2u)
#error "MKRT_CFG_AO_QUEUE_CAPACITY must be >= 2"
#endif

#if (MKRT_CFG_SCHEDULER_MODE == MKRT_SCHED_BITMAP)
#if (MKRT_CFG_AO_MAX > 32u)
#error "MKRT_CFG_AO_MAX must be <= 32 in bitmap scheduler mode"
#endif
#endif

#if ((MKRT_CFG_SCHEDULER_MODE != MKRT_SCHED_QUEUE) && \
     (MKRT_CFG_SCHEDULER_MODE != MKRT_SCHED_BITMAP))
#error "Invalid MKRT_CFG_SCHEDULER_MODE"
#endif

/* ========================================================================== */
/* Common macros                                                              */
/* ========================================================================== */

#define MKRT_NULL                        ((void *)0)
#define MKRT_UNUSED(x)                   ((void)(x))
#define MKRT_ARRAY_SIZE(arr)             (sizeof(arr) / sizeof((arr)[0]))

#define MKRT_MIN(a, b)                   (((a) < (b)) ? (a) : (b))
#define MKRT_MAX(a, b)                   (((a) > (b)) ? (a) : (b))

#define MKRT_ALIGN_UP(x, align)          \
    (((x) + ((align) - 1u)) & ~((align) - 1u))

#ifndef MKRT_INLINE
#define MKRT_INLINE                      static inline
#endif

#define MKRT_POOL_MAGIC  0xFBFB0101

/* ========================================================================== */
/* Assert                                                                     */
/* ========================================================================== */

#if (MKRT_CFG_USE_ASSERT > 0)

void mkrt_assert_fail(const char *expr,
                      const char *file,
                      uint32_t line);

#define MKRT_ASSERT(expr)                                           \
    do                                                              \
    {                                                               \
        if (!(expr))                                                \
        {                                                           \
            mkrt_assert_fail(#expr, __FILE__, (uint32_t)__LINE__);  \
        }                                                           \
    } while (0)

#else

#define MKRT_ASSERT(expr)              ((void)0)

#endif

#ifdef __cplusplus
}
#endif

#endif /* MKRT_DEF_H_ */