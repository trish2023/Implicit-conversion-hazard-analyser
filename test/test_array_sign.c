/*
 * Exercises: sign change in an array-subscript context.
 *
 * `base + neg_offset` has the usual arithmetic conversions applied because
 * `base` is `unsigned int` and `neg_offset` is `int`. `neg_offset` is
 * implicitly converted to `unsigned int`, which turns -3 into UINT_MAX-2.
 * Using that value as a subscript reads memory far outside the array.
 *
 * Expected:
 *   - One report with category "sign change" and context "Array subscript".
 *   - Score 10, label CRITICAL.
 */

int arr[100];

int main(void) {
    int neg_offset = -3;
    unsigned int base = 10u;
    return arr[base + neg_offset];
}
