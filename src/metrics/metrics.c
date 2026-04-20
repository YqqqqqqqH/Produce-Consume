/* metrics.c - Metrics collection stub implementations. */

#include "metrics.h"

int metrics_init(metrics_t *m, int max_samples)
{
    return 0;
}

void metrics_record(metrics_t *m, uint64_t latency_ns)
{
    return;
}

uint64_t metrics_percentile(metrics_t *m, double pct)
{
    return 0;
}

int metrics_export_csv(metrics_t *m, const char *path, const char *run_id, double duration_s)
{
    return 0;
}

void metrics_destroy(metrics_t *m)
{
    return;
}
