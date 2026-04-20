/* sync_condvar.c - Condition-variable synchronization stub implementations. */

#include "sync.h"

static int stub_init(void *ctx, int buf_size)
{
    (void)ctx;
    (void)buf_size;
    return 0;
}

static void stub_enter(void *ctx)
{
    (void)ctx;
}

static void stub_exit(void *ctx)
{
    (void)ctx;
}

static void stub_destroy(void *ctx)
{
    (void)ctx;
}

sync_ops_t sync_condvar_create(void)
{
    sync_ops_t ops = {
        .ctx = 0,
        .init = stub_init,
        .producer_enter = stub_enter,
        .producer_exit = stub_exit,
        .consumer_enter = stub_enter,
        .consumer_exit = stub_exit,
        .destroy = stub_destroy,
    };

    return ops;
}
