/*
 * Exercises: sign change in a comparison context.
 *
 * The expression `s < u` forces the signed `s` to be implicitly converted
 * to `unsigned int` so the two sides share a type. A negative `s` is then
 * compared as a very large positive number, producing the wrong branch.
 *
 * Expected:
 *   - One report with category "sign change" and context "Comparison".
 *   - Score 6, label MEDIUM.
 */

int check(int s, unsigned int u) {
    if (s < u) {
        return 1;
    }
    return 0;
}

int main(void) {
    return check(-1, 1u);
}
