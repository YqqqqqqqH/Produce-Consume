#ifndef SRC_WORKLOAD_WORKLOAD_H
#define SRC_WORKLOAD_WORKLOAD_H

#include <stdint.h>

#include "metrics/metrics.h"

typedef struct
{
    void *(*create_item)(int producer_id, uint64_t seq);
    void (*process_item)(void *item, int consumer_id, metrics_t *m);
    void (*destroy_item)(void *item);
} workload_ops_t;

int workload_msg_queue_init(workload_ops_t *ops);

#endif
