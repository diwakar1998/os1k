#include "../include/kernel.h"
#include "../include/common.h"

extern char __bss[], __bss_end[], __stack_top[]; // Get the pointers of the respective sections
extern char _binary_shell_bin_start[], _binary_shell_bin_size[];

void kernel_main(void) {
    memset(__bss, 0, (size_t) __bss_end - (size_t) __bss);

    printf("\n\n");

    WRITE_CSR(stvec, (uint32_t) kernel_trap_entry);
    sstc_timer_init();

    idle_proc = create_process(NULL, 0);
    idle_proc->pid = 0;
    current_proc = idle_proc;

    create_process(_binary_shell_bin_start, (size_t) _binary_shell_bin_size);
    for (;;) {
        __asm__ __volatile__("wfi");
        yield();
    }
}
