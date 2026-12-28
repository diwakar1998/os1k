#include "../include/user.h"

void main(void) {
    printf("In process D\n");
    int count = 0;
    while (1) {
        printf("D\n");
        // delay();
        count++;
        if(count == 200) exit();
    }
}