/*
 * Exercises: narrowing conversion at an API boundary.
 *
 * `big` is a 64-bit `long long`. The callee `consume_int` takes a 32-bit
 * `int`, so the call site introduces an implicit IntegralCast that drops
 * the top half of the value. Any source value outside int's range is
 * silently corrupted before the callee even runs.
 *
 * Expected:
 *   - One report with category "narrowing conversion" and context
 *     "API boundary (function argument)".
 *   - Score 5, label MEDIUM.
 */

int consume_int(int x);

int main(void) {
    long long big = 5000000000LL;
    return consume_int(big);
}

int consume_int(int x) {
    return x;
}
