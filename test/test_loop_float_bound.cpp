// Exercises: float-to-int conversion in a loop bound context.
//
// The compound increment `n = n + step` evaluates `n + step` in floating
// point (because `step` is float) and then stores the result back into
// the int counter `n`. That assignment introduces an implicit
// FloatingToIntegral cast sitting directly in the for-loop's increment
// clause, which the analyzer must flag.
//
// Expected:
//   - One report with category "float-to-integer truncation" and context
//     "Loop bound".
//   - Score 8, label HIGH.

int main() {
    int n = 0;
    float step = 1.5f;
    int sum = 0;
    for (n = 0; n < 100; n = n + step) {
        sum += n;
    }
    return sum;
}
