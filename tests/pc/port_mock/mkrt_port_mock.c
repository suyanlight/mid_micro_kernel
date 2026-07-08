#include <stdint.h>
#include "mkrt_types.h"
typedef uint32_t mkrt_port_irq_state_t;
uint32_t mkrt_port_get_tick(void) { return 0; }
uint32_t mkrt_port_get_sp(void)   { return 0; }
void     mkrt_port_idle(void)     { }
// mkrt_port_irq_state_t mkrt_port_enter_critical(mkrt_context_t ctx);
// void mkrt_port_exit_critical(mkrt_context_t        ctx,
//                              mkrt_port_irq_state_t state    );
/* 接收参数，但在 PC 单线程测试下直接忽略即可 */
mkrt_port_irq_state_t mkrt_port_enter_critical(mkrt_context_t ctx) { 
    (void)ctx; 
    return 0; 
}

void mkrt_port_exit_critical(mkrt_context_t ctx, mkrt_port_irq_state_t status) { 
    (void)ctx; 
    (void)status; 
}

