#include "../include/user.h"

void main(void) {
    printf("In process B\n");
    while (1) {
        printf("B\n");
        delay();
    }
}