#include "user.h"

void main(void) {
    *((volatile int *) 0x80200002) = 0x1234;
    for (;;);
}
