#include "../include/kernel.h"
#include "../include/common.h"

extern char __bss[], __bss_end[], __stack_top[];

// ---- User programs embedded in the kernel image ----------------------------
// One entry per program. Must match USER_NAMES in the Makefile.
#define USER_PROGRAMS(X) \
    X(shell)             \
    X(process_a)         \
    X(process_b)         \
    X(process_c)         \
    X(process_d)

// Expansion 1: declare the start and end symbols objcopy generates.
#define DECLARE_USER_PROG(n) \
    extern char _binary_##n##_bin_start[], _binary_##n##_bin_end[];
USER_PROGRAMS(DECLARE_USER_PROG)

struct user_prog {
    const char *name;
    const char *start;
    const char *end;
};

// Expansion 2: the name-to-image table.
#define USER_PROG_ENTRY(n) \
    { #n, _binary_##n##_bin_start, _binary_##n##_bin_end },
static const struct user_prog user_progs[] = { USER_PROGRAMS(USER_PROG_ENTRY) };

#ifndef ARRAY_LEN
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))
#endif

static struct process *create_user_process(const char *name) {
    for (size_t i = 0; i < ARRAY_LEN(user_progs); i++) {
        if (strcmp(user_progs[i].name, name) == 0) {
            size_t size = (size_t) (user_progs[i].end - user_progs[i].start);
            return create_process(user_progs[i].start, size);
        }
    }
    PANIC("unknown user program: %s\n", name);
}

static void create_user_processes(const char **names, int count) {
    for (int i = 0; i < count; i++)
        create_user_process(names[i]);
}

// ---- Boot -------------------------------------------------------------------
void kernel_main(void) {
    memset(__bss, 0, (size_t) __bss_end - (size_t) __bss);

    printf("\n\n");

    WRITE_CSR(stvec, (uint32_t) kernel_trap_entry);
    sstc_timer_init();

    idle_proc = create_process(NULL, 0);
    idle_proc->pid = 0;
    current_proc = idle_proc;

    const char *boot_procs[] = { "process_a", "process_b" , "process_c", "process_d"};   // your char* array
    create_user_processes(boot_procs, ARRAY_LEN(boot_procs));

    for (;;) {
        __asm__ __volatile__("wfi");
        yield();
    }
}