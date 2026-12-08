#include <stdio.h>

void readInput() {
    printf("Reading input...\n");
}

int checkPositive(int x) {
    return x > 0;
}

void processPositive() {
    printf("Positive branch\n");
}

void processNegative() {
    printf("Negative branch\n");
}

void calculate(int x) {
    if (checkPositive(x)) {
        processPositive();
    } else {
        processNegative();
    }
}

int main() {
    readInput();
    calculate(5);
    return 0;
}