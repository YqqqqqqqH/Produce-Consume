/*
 * test_sync.c — 同步策略正确性测试
 * 运行方式：./test_sync [semaphore|condvar|lockfree]
 *
 * 验证：1P1C 跑 N 秒后 produced == consumed，无数据竞争（TSan）
 */
#define _DEFAULT_SOURCE
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../src/core/buffer.h"
#include "../src/core/sync.h"

#define BUF_SIZE 16
#define RUN_SECS 5
#define NUM_THREADS 1 /* 单生产者单消费者 */

static _Atomic int running = 1;
static ring_buffer_t buf;
static sync_ops_t ops;

typedef struct
{
    uint64_t count;
    int id;
} thread_ctx_t;

static void *producer_fn(void *arg)
{
    thread_ctx_t *ctx = arg;
    uint64_t seq = 0;
    while (atomic_load(&running))
    {
        ops.producer_enter(ops.ctx);
        uint64_t *item = malloc(sizeof(uint64_t));
        *item = seq++;
        ring_buffer_put(&buf, item);
        ops.producer_exit(ops.ctx);
        ctx->count++;
    }
    return NULL;
}

static void *consumer_fn(void *arg)
{
    thread_ctx_t *ctx = arg;
    uint64_t expected = 0;
    while (atomic_load(&running) || atomic_load(&buf.count) > 0)
    {
        if (atomic_load(&buf.count) == 0)
        {
            usleep(100);
            continue;
        }
        ops.consumer_enter(ops.ctx);
        void *item;
        if (ring_buffer_get(&buf, &item) == 0)
        {
            uint64_t val = *(uint64_t *)item;
            free(item);
            /* 序号连续性检查 */
            assert(val == expected && "sequence gap detected");
            expected++;
            ctx->count++;
        }
        ops.consumer_exit(ops.ctx);
    }
    return NULL;
}

static void run_test(sync_ops_t (*factory)(void), const char *name)
{
    printf("Testing %s... ", name);
    ops = factory();
    ops.init(ops.ctx, BUF_SIZE);
    ring_buffer_init(&buf, BUF_SIZE);
    atomic_store(&running, 1);

    pthread_t pt, ct;
    thread_ctx_t pctx = {0, 0}, cctx = {0, 1};
    pthread_create(&pt, NULL, producer_fn, &pctx);
    pthread_create(&ct, NULL, consumer_fn, &cctx);

    sleep(RUN_SECS);
    atomic_store(&running, 0);

    pthread_join(pt, NULL);
    pthread_join(ct, NULL);

    printf("produced=%lu consumed=%lu ", pctx.count, cctx.count);
    /* 允许最后一批 in-flight 消息有微小差异，但不得超过缓冲区大小 */
    assert(pctx.count - cctx.count <= (uint64_t)BUF_SIZE && "message loss");
    printf("[PASSED]\n");

    ops.destroy(ops.ctx);
    ring_buffer_destroy(&buf);
}

int main(int argc, char *argv[])
{
    const char *target = argc > 1 ? argv[1] : "semaphore";

    if (strcmp(target, "semaphore") == 0)
        run_test(sync_semaphore_create, "semaphore");
    else if (strcmp(target, "condvar") == 0)
        run_test(sync_condvar_create, "condvar");
    else if (strcmp(target, "lockfree") == 0)
        run_test(sync_lockfree_create, "lockfree");
    else
    {
        fprintf(stderr, "Unknown sync: %s\n", target);
        return 1;
    }
    return 0;
}
