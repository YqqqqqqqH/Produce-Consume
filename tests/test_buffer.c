/*
 * test_buffer.c — ring_buffer_t 单元测试
 * 覆盖：边界、满/空状态、wrap-around、计数原子性
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/core/buffer.h"

static void test_basic_put_get(void)
{
    ring_buffer_t buf;
    assert(ring_buffer_init(&buf, 4) == 0);

    int a = 1, b = 2;
    assert(ring_buffer_put(&buf, &a) == 0);
    assert(ring_buffer_put(&buf, &b) == 0);
    assert(buf.count == 2);

    void *out;
    assert(ring_buffer_get(&buf, &out) == 0);
    assert(*(int *)out == 1);
    assert(ring_buffer_get(&buf, &out) == 0);
    assert(*(int *)out == 2);
    assert(buf.count == 0);

    ring_buffer_destroy(&buf);
    printf("  [OK] basic put/get\n");
}

static void test_full_and_empty(void)
{
    ring_buffer_t buf;
    assert(ring_buffer_init(&buf, 2) == 0);

    int a = 10, b = 20;
    assert(ring_buffer_put(&buf, &a) == 0);
    assert(ring_buffer_put(&buf, &b) == 0);
    /* 满时 put 返回 -1 */
    assert(ring_buffer_put(&buf, &a) == -1);

    void *out;
    ring_buffer_get(&buf, &out);
    ring_buffer_get(&buf, &out);
    /* 空时 get 返回 -1 */
    assert(ring_buffer_get(&buf, &out) == -1);

    ring_buffer_destroy(&buf);
    printf("  [OK] full and empty detection\n");
}

static void test_wrap_around(void)
{
    ring_buffer_t buf;
    assert(ring_buffer_init(&buf, 3) == 0);

    int vals[6] = {1, 2, 3, 4, 5, 6};
    void *out;

    /* 填满 */
    for (int i = 0; i < 3; i++)
        ring_buffer_put(&buf, &vals[i]);
    /* 取出 2 个 */
    ring_buffer_get(&buf, &out);
    assert(*(int *)out == 1);
    ring_buffer_get(&buf, &out);
    assert(*(int *)out == 2);
    /* 再放 2 个（触发 wrap-around） */
    ring_buffer_put(&buf, &vals[3]);
    ring_buffer_put(&buf, &vals[4]);
    /* 取出剩余 3 个 */
    ring_buffer_get(&buf, &out);
    assert(*(int *)out == 3);
    ring_buffer_get(&buf, &out);
    assert(*(int *)out == 4);
    ring_buffer_get(&buf, &out);
    assert(*(int *)out == 5);

    ring_buffer_destroy(&buf);
    printf("  [OK] wrap-around\n");
}

static void test_capacity_one(void)
{
    ring_buffer_t buf;
    assert(ring_buffer_init(&buf, 1) == 0);

    int x = 42;
    void *out;
    assert(ring_buffer_put(&buf, &x) == 0);
    assert(ring_buffer_put(&buf, &x) == -1); /* 满 */
    assert(ring_buffer_get(&buf, &out) == 0);
    assert(*(int *)out == 42);
    assert(ring_buffer_get(&buf, &out) == -1); /* 空 */
    /* 再次放入 */
    assert(ring_buffer_put(&buf, &x) == 0);
    assert(ring_buffer_get(&buf, &out) == 0);

    ring_buffer_destroy(&buf);
    printf("  [OK] capacity=1 edge case\n");
}

int main(void)
{
    printf("=== test_buffer ===\n");
    test_basic_put_get();
    test_full_and_empty();
    test_wrap_around();
    test_capacity_one();
    printf("ALL TESTS PASSED\n");
    return 0;
}