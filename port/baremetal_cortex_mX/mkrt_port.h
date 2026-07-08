/******************************************************************************
 * @file      mkrt_port.h
 * @brief     Hardware Abstraction Port Layer (Pure Interface)
 *
 * @details   This header defines the OS abstraction layer. 
 * It is completely decoupled from any specific MCU vendor's HAL or CMSIS.
 * ONLY standard C types are permitted in this file.
 *
 * @author    suyan
 * @date      2026-07-08
 * @version   2.1.1
 *****************************************************************************/
#ifndef MKRT_PORT_H
#define MKRT_PORT_H

#ifdef __cplusplus
extern "C" {
#endif

//******************************* Includes **********************************//


#include <stdint.h>
#include "mkrt_def.h"

//*************************** Function Prototypes ***************************//

typedef uint32_t mkrt_port_irq_state_t;
uint32_t mkrt_port_get_tick(void);
uint32_t mkrt_port_get_sp(void);
void     mkrt_port_idle(void);
mkrt_port_irq_state_t mkrt_port_enter_critical(mkrt_context_t ctx);
void mkrt_port_exit_critical(mkrt_context_t        ctx,
                             mkrt_port_irq_state_t state    );

//******************************** Defines  *********************************//

#define MKRT_PORT_GET_TICK()            mkrt_port_get_tick()
#define MKRT_PORT_GET_SP()              mkrt_port_get_sp()
#define MKRT_PORT_IDLE()                mkrt_port_idle()
#define MKRT_PORT_ENTER_CRITICAL(ctx)        mkrt_port_enter_critical(ctx)
#define MKRT_PORT_EXIT_CRITICAL(ctx, state)  mkrt_port_exit_critical((ctx), (state))

#ifdef __cplusplus
}
#endif

#endif /* MKRT_PORT_H */
