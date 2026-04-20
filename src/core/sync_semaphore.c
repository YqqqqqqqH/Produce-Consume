/* sync_semaphore.c - 基于 POSIX 信号量的同步实现。 */

#include "sync.h"
#include <errno.h>
#include <semaphore.h>
#include <stdlib.h>

typedef struct
{
    sem_t empty;
    sem_t full;
    sem_t mutex;
} semaphore_ctx_t;

static void semaphore_wait(sem_t *sem)
{
    while (sem_wait(sem) == -1 && errno == EINTR)
    {
    }
}

static int semaphore_init(void *ctx, int buf_size)
{
    semaphore_ctx_t *semaphore_ctx = ctx;

    if (semaphore_ctx == NULL)
    {
        return -1;
    }

    if (sem_init(&semaphore_ctx->empty, 0, (unsigned int)buf_size) != 0)
    {
        return -1;
    }

    if (sem_init(&semaphore_ctx->full, 0, 0) != 0)
    {
        sem_destroy(&semaphore_ctx->empty);
        return -1;
    }

    if (sem_init(&semaphore_ctx->mutex, 0, 1) != 0)
    {
        sem_destroy(&semaphore_ctx->full);
        sem_destroy(&semaphore_ctx->empty);
        return -1;
    }

    return 0;
}

static void semaphore_producer_enter(void *ctx)
{
    semaphore_ctx_t *semaphore_ctx = ctx;

    if (semaphore_ctx == NULL)
    {
        return;
    }

    semaphore_wait(&semaphore_ctx->empty);
    semaphore_wait(&semaphore_ctx->mutex);
}

static void semaphore_producer_exit(void *ctx)
{
    semaphore_ctx_t *semaphore_ctx = ctx;

    if (semaphore_ctx == NULL)
    {
        return;
    }

    sem_post(&semaphore_ctx->mutex);
    sem_post(&semaphore_ctx->full);
}

static void semaphore_consumer_enter(void *ctx)
{
    semaphore_ctx_t *semaphore_ctx = ctx;

    if (semaphore_ctx == NULL)
    {
        return;
    }

    semaphore_wait(&semaphore_ctx->full);
    semaphore_wait(&semaphore_ctx->mutex);
}

static void semaphore_consumer_exit(void *ctx)
{
    semaphore_ctx_t *semaphore_ctx = ctx;

    if (semaphore_ctx == NULL)
    {
        return;
    }

    sem_post(&semaphore_ctx->mutex);
    sem_post(&semaphore_ctx->empty);
}

static void semaphore_destroy(void *ctx)
{
    semaphore_ctx_t *semaphore_ctx = ctx;

    if (semaphore_ctx == NULL)
    {
        return;
    }

    sem_destroy(&semaphore_ctx->mutex);
    sem_destroy(&semaphore_ctx->full);
    sem_destroy(&semaphore_ctx->empty);
    free(semaphore_ctx);
}

sync_ops_t sync_semaphore_create(void)
{
    sync_ops_t ops = {
        .ctx = calloc(1, sizeof(semaphore_ctx_t)),
        .init = semaphore_init,
        .producer_enter = semaphore_producer_enter,
        .producer_exit = semaphore_producer_exit,
        .consumer_enter = semaphore_consumer_enter,
        .consumer_exit = semaphore_consumer_exit,
        .destroy = semaphore_destroy,
    };

    return ops;
}
