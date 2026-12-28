#include "../include/user.h"

void main(void) {
    printf("In process A\n");
    while (1) {
        printf("A\n");
        delay();
    }
}