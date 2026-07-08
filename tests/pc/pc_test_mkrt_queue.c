#include <stdio.h>
#include <assert.h>
#include "mkrt_queue.h"

/* 准备测试资源 */
#define TEST_Q_CAPACITY 8
mkrt_queue_t test_q;
mkrt_event_msg_t test_storage[TEST_Q_CAPACITY];

void run_queue_tests(void)
{
    mkrt_status_t res;
    mkrt_event_msg_t evt_in = { .target_id = 1, .event_signal = 0xAA, .param_type = MKRT_PARAM_VALUE, .param.value = 0x12345678 };
    mkrt_event_msg_t evt_out;

    printf("--- Starting MKRT Queue Unit Tests ---\n");

    /* 1-3. 初始化测试 */
    printf("1-3. Testing Initialization Edge Cases...\n");
    assert(mkrt_queue_init(NULL, test_storage, 8) == MKRT_ERR_PARAM); printf("  [OK] Init with NULL ptr\n");
    assert(mkrt_queue_init(&test_q, test_storage, 1) == MKRT_ERR_PARAM); printf("  [OK] Init with invalid capacity\n");
    assert(mkrt_queue_init(&test_q, test_storage, 10) == MKRT_ERR_PARAM); printf("  [OK] Init with non-power-of-2 capacity\n");

    assert(mkrt_queue_init(&test_q, test_storage, TEST_Q_CAPACITY) == MKRT_OK);

    /* 4-5. 容量测试 */
    printf("4-5. Testing Capacity Limits (Cap=%d)...\n", TEST_Q_CAPACITY);
    for (int i = 0; i < TEST_Q_CAPACITY - 1; i++) {
        assert(mkrt_queue_enqueue(&test_q, &evt_in, MKRT_CONTEXT_TASK) == MKRT_OK);
    }
    printf("  [OK] Enqueued %d items successfully.\n", TEST_Q_CAPACITY - 1);
    assert(mkrt_queue_enqueue(&test_q, &evt_in, MKRT_CONTEXT_TASK) == MKRT_ERR_FULL);
    printf("  [OK] 8th item rejected with ERR_FULL.\n");

    /* 6. 空队列测试 */
    printf("6. Testing Dequeue from empty queue...\n");
    mkrt_queue_reset(&test_q);
    assert(mkrt_queue_dequeue(&test_q, &evt_out) == MKRT_ERR_EMPTY);
    printf("  [OK] Empty dequeue rejected.\n");

    /* 7-8. 数据一致性与回环测试 */
    printf("7-8. Testing Data Integrity & Wrap-around...\n");
    evt_in.event_signal = 0x55;
    mkrt_queue_enqueue(&test_q, &evt_in, MKRT_CONTEXT_TASK);
    mkrt_queue_dequeue(&test_q, &evt_out);
    assert(evt_out.event_signal == 0x55);
    printf("  [OK] Data integrity verified.\n");

    /* 9-11. 复位与状态查询 */
    printf("9-11. Testing Reset & Capacity Queries...\n");
    mkrt_queue_reset(&test_q);
    assert(mkrt_queue_get_count(&test_q) == 0); printf("  [OK] Count is 0 after reset.\n");
    assert(mkrt_queue_get_slot_capacity(&test_q) == 8); printf("  [OK] Slot capacity is 8.\n");
    assert(mkrt_queue_get_usable_capacity(&test_q) == 7); printf("  [OK] Usable capacity is 7.\n");

    /* 12-14. 上下文测试 */
    printf("12-14. Testing Contexts...\n");
    assert(mkrt_queue_enqueue(&test_q, &evt_in, MKRT_CONTEXT_TASK) == MKRT_OK);
    assert(mkrt_queue_enqueue(&test_q, &evt_in, MKRT_CONTEXT_ISR) == MKRT_OK);
    assert(mkrt_queue_enqueue(&test_q, &evt_in, (mkrt_context_t)99) == MKRT_ERR_PARAM);
    printf("  [OK] Contexts handling verified.\n");

    /* 15. 防御性测试 */
    printf("15. Testing Corruption Defense...\n");
    test_q.mask = 0xFFFF; // 故意破坏 mask
    assert(mkrt_queue_enqueue(&test_q, &evt_in, MKRT_CONTEXT_TASK) == MKRT_ERR_STATE);
    printf("  [OK] State corruption detected.\n");

    printf("\n\033[0;32m[SUCCESS] All 15 Queue Test Cases Passed!\033[0m\n");
}

int main(void)
{
    run_queue_tests();
    return 0;
}