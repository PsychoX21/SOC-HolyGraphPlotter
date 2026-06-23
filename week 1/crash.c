#include <stdio.h>
#include <string.h>
#include <stdlib.h>

char *buf; // Uninitialized global pointer (defaults to NULL)

int sum_to_n(int num) {
    int sum = 0;
    for (int i = 1; i <= num; i++) {
        sum += i;
    }
    return sum;
}

void printSum() {
    char line[10];
    printf("Enter a number: ");
    if (fgets(line, sizeof(line), stdin) != NULL) {
        // Strip newline character
        line[strcspn(line, "\n")] = '\0';
    }
    
    // CRASH: buf is NULL, writing to it causes Segmentation Fault / Access Violation
    sprintf(buf, "sum=%d", sum_to_n(atoi(line)));
    printf("%s\n", buf);
}

int main(void) {
    printSum();
    return 0;
}
