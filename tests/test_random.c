#include "core/random.h"
#include "core/log.h"

#include <stdio.h>

static int g_failures = 0;

static void expect(int condition, const char *what) {
    if(!condition) {
        gauss_log_error("CHECK FAILED: %s", what);
        g_failures = g_failures + 1;
        return;
    }
    printf("  ok: %s\n", what);
    return;
}

int main(void) {
    gauss_status_t s = GAUSS_ERR;
    uint64_t v = 0;
    int i = 0;
    int seen[100];
    int distinct = 0;
    int in_range = 1;
    int arr[100];
    int count[100];
    int moved = 0;
    int is_perm = 1;

    printf("[random_below]\n");
    for(i = 0 ; i < 100 ; i++) {
        seen[i] = 0;
    }
    for(i = 0 ; i < 20000 ; i++) {
        s = gauss_random_below(100, &v);
        if(s != GAUSS_OK || v >= 100) {
            in_range = 0;
            break;
        }
        seen[v] = 1;
    }
    expect(in_range, "random_below(100) always in [0,100)");
    for(i = 0 ; i < 100 ; i++) {
        distinct = distinct + seen[i];
    }
    expect(distinct >= 80, "random_below(100) covers a wide spread");

    s = gauss_random_below(1, &v);
    expect(s == GAUSS_OK && v == 0, "random_below(1) = 0");
    s = gauss_random_below(0, &v);
    expect(s == GAUSS_ERR_BAD_ARG, "random_below(0) rejected");

    printf("[random_between]\n");
    in_range = 1;
    for(i = 0 ; i < 5000 ; i++) {
        s = gauss_random_between(10, 20, &v);
        if(s != GAUSS_OK || v < 10 || v > 20) {
            in_range = 0;
            break;
        }
    }
    expect(in_range, "random_between(10,20) always in [10,20]");

    s = gauss_random_between(42, 42, &v);
    expect(s == GAUSS_OK && v == 42, "random_between(42,42) = 42");
    s = gauss_random_between(20, 10, &v);
    expect(s == GAUSS_ERR_BAD_ARG, "random_between with lo>hi rejected");
    s = gauss_random_between(0, 0xffffffffffffffffull, &v);
    expect(s == GAUSS_OK, "random_between over the full range works");

    printf("[shuffle]\n");
    for(i = 0 ; i < 100 ; i++) {
        arr[i] = i;
        count[i] = 0;
    }
    s = gauss_shuffle(arr, 100, sizeof(arr[0]));
    expect(s == GAUSS_OK, "shuffle ok");
    for(i = 0 ; i < 100 ; i++) {
        if(arr[i] < 0 || arr[i] >= 100) {
            is_perm = 0;
            break;
        }
        count[arr[i]] = count[arr[i]] + 1;
        if(arr[i] != i) {
            moved = 1;
        }
    }
    for(i = 0 ; i < 100 ; i++) {
        if(count[i] != 1) {
            is_perm = 0;
        }
    }
    expect(is_perm, "shuffle yields a permutation (multiset preserved)");
    expect(moved, "shuffle actually permuted the array");

    s = gauss_shuffle(NULL, 0, sizeof(int));
    expect(s == GAUSS_OK, "shuffle of 0 elements is a no-op");

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }
    printf("\nPASSED\n");
    return 0;
}
