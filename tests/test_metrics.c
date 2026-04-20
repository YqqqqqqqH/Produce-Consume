/*
 * test_metrics.c — metrics 模块单元测试
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "../src/metrics/metrics.h"

static void test_percentile(void)
{
    metrics_t m;
    assert(metrics_init(&m, 1000) == 0);

    /* 注入已知延迟：1000 个样本，1~1000 ns */
    for (int i = 1; i <= 1000; i++)
    {
        /* 直接写入（绕过时间戳，用于确定性测试） */
        m.latency_samples[m.sample_count++] = (uint64_t)i;
    }

    uint64_t p50 = metrics_percentile(&m, 0.50);
    uint64_t p99 = metrics_percentile(&m, 0.99);

    /* P50 应在 [499, 502] 范围内 */
    assert(p50 >= 499 && p50 <= 502 && "P50 out of range");
    /* P99 应在 [989, 1000] 范围内 */
    assert(p99 >= 989 && p99 <= 1000 && "P99 out of range");

    metrics_destroy(&m);
    printf("  [OK] percentile calculation\n");
}

static void test_csv_export(void)
{
    metrics_t m;
    assert(metrics_init(&m, 100) == 0);

    m.produced = 500;
    m.consumed = 498;
    for (int i = 0; i < 10; i++)
        m.latency_samples[m.sample_count++] = (uint64_t)(i * 1000);

    const char *path = "/tmp/test_out.csv";
    assert(metrics_export_csv(&m, path, "test_run_001", 10.0) == 0);

    /* 验证文件可读且包含表头 */
    FILE *f = fopen(path, "r");
    assert(f != NULL);
    char line[256];
    fgets(line, sizeof(line), f);
    assert(strstr(line, "run_id") != NULL && "missing CSV header");
    fgets(line, sizeof(line), f);
    assert(strstr(line, "test_run_001") != NULL && "missing data row");
    fclose(f);

    metrics_destroy(&m);
    printf("  [OK] CSV export\n");
}

int main(void)
{
    printf("=== test_metrics ===\n");
    test_percentile();
    test_csv_export();
    printf("ALL TESTS PASSED\n");
    return 0;
}