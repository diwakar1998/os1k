#include "../include/kernel.h"

extern char __stack_top[];

__attribute__((aligned(4))) void m_trap(void) {
    printf("M trap: mcause=%x mepc=%x mtval=%x\n",
           READ_CSR(mcause), READ_CSR(mepc), READ_CSR(mtval));
    for (;;);
}

void timer_init(void) {
    // Allow S-mode to access the time counter and stimecmp.
    WRITE_CSR(mcounteren, READ_CSR(mcounteren) | (1u << 1));
    // Enable Sstc for S-mode. Has to be done in M Mode
    WRITE_CSR(menvcfgh, READ_CSR(menvcfgh) | (1 << 31));
}

void start(void) {
    // Set the Machine-mode trap handler.
    WRITE_CSR(mtvec, (uint32_t) m_trap);

    // Set MPP = S-mode so mret transitions into Supervisor mode.
    uint32_t x = READ_CSR(mstatus);
    x &= ~(3u << 11);
    x |= (1u << 11);
    WRITE_CSR(mstatus, x);

    // Set the address where execution resumes after mret.
    WRITE_CSR(mepc, (uint32_t) kernel_main);

    // Disable address translation during initial S-mode execution.
    WRITE_CSR(satp, 0);

    // Delegate supported synchronous exceptions to Supervisor mode.
    WRITE_CSR(medeleg, 0xffff);

    // Delegate supervisor timer interrupts to S-mode.
    WRITE_CSR(mideleg, READ_CSR(mideleg) | (1u << 5));

    // Configure Sstc and allow S-mode to access the timer CSRs.
    timer_init();

    // Configure PMP to allow S-mode access to physical memory.
    WRITE_CSR(pmpaddr0, 0xffffffff);
    WRITE_CSR(pmpcfg0, 0xf);

    // Return from Machine mode and begin executing kernel_main in S-mode.
    __asm__ __volatile__("mret");
}

__attribute__((section(".text.boot")))
__attribute__((naked))
void boot(void) {
    __asm__ __volatile__(
        "mv sp, %[stack_top]\n" // Set the stack pointer
        "j start\n"             // Jump to M-mode setup
        :
        : [stack_top] "r" (__stack_top)
    );
}
