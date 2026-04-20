#ifndef SRC_CORE_SYNC_H
#define SRC_CORE_SYNC_H

typedef struct
{
    void *ctx;
    int (*init)(void *ctx, int buf_size);
    void (*producer_enter)(void *ctx);
    void (*producer_exit)(void *ctx);
    void (*consumer_enter)(void *ctx);
    void (*consumer_exit)(void *ctx);
    void (*destroy)(void *ctx);
} sync_ops_t;

sync_ops_t sync_semaphore_create(void);
sync_ops_t sync_condvar_create(void);
sync_ops_t sync_lockfree_create(void);

#endif
