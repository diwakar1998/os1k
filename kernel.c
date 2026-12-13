typedef unsigned char uint8_t;
typedef unsigned int uint32_t;
typedef uint32_t size_t;

extern char __bss[], __bss_end[], __stack_top[]; // Get the pointers of the respective sections

/*
    Sets the mem pointed by buf with value of c for the span of size n
*/
void *memset(void *buf, char c, size_t n) {
    uint8_t *p = (uint8_t *) buf;
    while (n--){
        *p++ = c;
    }
    return buf;
}

void kernel_main(void) {
    //Initializing bss section with 0
    memset(__bss, 0, (size_t) __bss_end - (size_t) __bss);

    //Idle Loop
    for(;;);
}

__attribute__((section(".text.boot")))
__attribute__((naked))
void boot(void) {
    __asm__ __volatile__(
        "mv sp, %[stack_top]\n" // Set the stack pointer
        "j kernel_main\n"       // Jump to the kernel main function
        :
        : [stack_top] "r" (__stack_top) // Pass the stack top address as %[stack_top]
    );
}

