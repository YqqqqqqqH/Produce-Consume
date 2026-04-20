#ifndef SRC_METRICS_METRICS_H
#define SRC_METRICS_METRICS_H

#include <stdint.h>

typedef struct
{
    uint64_t produced;
    uint64_t consumed;
    uint64_t total_latency_ns;
    uint64_t *latency_samples;
    int sample_count;
    int sample_capacity;
} metrics_t;

int metrics_init(metrics_t *m, int max_samples);
void metrics_record(metrics_t *m, uint64_t latency_ns);
uint64_t metrics_percentile(metrics_t *m, double pct);
int metrics_export_csv(metrics_t* m, const char* path, const char* run_id, double duration_s);
int reporter_export_summary(metrics_t *m, const char *path);
void metrics_destroy(metrics_t *m);

#endif
