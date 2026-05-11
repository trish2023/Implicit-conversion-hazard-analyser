// Exercises: enum-to-int conversion in a switch context.
//
// `level + 0` promotes the enum operand to `int` so the addition can be
// performed in int. The result is then used as the switch condition. The
// analyzer must spot the enum-to-int cast sitting inside the switch
// condition and flag the loss of exhaustiveness checking.
//
// Expected:
//   - One report with category "enum-to-integer" and context
//     "Switch statement".
//   - Score 5, label MEDIUM.

enum Level { LOW, MEDIUM, HIGH };

int main() {
    Level level = HIGH;
    switch (level + 0) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 3;
    default:
        return 0;
    }
}
