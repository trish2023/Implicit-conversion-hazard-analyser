// Exercises: multiple implicit conversions of varying risk.
//
// This file is the integration test promised in the PRD's TEST CASES
// section. It contains conversions that span the full risk range so we
// can confirm two things:
//   1) Only conversions scoring >= 5 appear in the report.
//   2) The summary line counts every detected conversion (not just the
//      reported ones).
//
// Expected reported conversions (score >= 5):
//   - CRITICAL: sign change in array subscript   (arr[neg + idx])
//   - HIGH:     float-to-int in loop increment   (n = n + step)
//   - MEDIUM:   sign change in comparison        (s < u)
//   - MEDIUM:   narrowing at API boundary        (consume_int(big))
//   - MEDIUM:   enum-to-int in switch            (switch (level + 0))
//
// Expected filtered-out conversions (score < 5, counted in total only):
//   - float-to-int in a logging call             (log_value(pi))
//   - narrowing in plain arithmetic              (short small = n + 1)

#include <cstdio>

enum Level { LOW, MEDIUM_LEVEL, HIGH };

int arr[100];
int consume_int(int x);
void log_value(int code);

int main() {
    int neg = -1;
    unsigned int idx = 5u;
    long long big = 5000000000LL;
    float pi = 3.14f;
    int n = 0;
    float step = 1.5f;
    int s = -1;
    unsigned int u = 1u;

    // CRITICAL: sign change inside an array subscript.
    arr[idx + neg] = 0;

    // HIGH: float-to-int in the for-loop increment (loop bound context).
    for (n = 0; n < 100; n = n + step) {
        arr[0] += 1;
    }

    // MEDIUM: narrowing at an API boundary.
    int trimmed = consume_int(big);

    // MEDIUM: sign change in a comparison.
    if (s < u) {
        trimmed = 1;
    }

    // MEDIUM: enum-to-int inside a switch condition.
    Level level = HIGH;
    int result = 0;
    switch (level + 0) {
    case 0:
        result = 0;
        break;
    case 1:
        result = 1;
        break;
    case 2:
        result = 2;
        break;
    default:
        result = -1;
        break;
    }

    // LOW: float-to-int in a logging call (filtered out, but still
    // contributes to the "total found" count in the summary).
    log_value(pi);

    // LOW: narrowing in a plain arithmetic / assignment context.
    short small = n + 1;

    return trimmed + result + (int)small;
}

int consume_int(int x) {
    return x;
}

void log_value(int code) {
    (void)code;
}
