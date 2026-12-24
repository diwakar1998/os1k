#pragma once
#include "../include/common.h"

#define SATP_SV32 (1u << 31)
#define PAGE_V    (1 << 0)   // "Valid" bit (entry is enabled)
#define PAGE_R    (1 << 1)   // Readable
#define PAGE_W    (1 << 2)   // Writable
#define PAGE_X    (1 << 3)   // Executable
#define PAGE_U    (1 << 4)   // User (accessible in user mode)

#define PROCS_MAX     8      // Max processes that are runnable
#define PROC_UNUSED   0      // Unused PCB (Process Control Block)
#define PROC_RUNNABLE 1      // Runnable Process
#define PROC_EXITED   2      // Dead Process

#define USER_BASE    0x1000000
#define UART0        0x10000000u
#define SSTATUS_SPIE (1 << 5)

#define SCAUSE_ECALL 8
#define INTR_TIMER   5

#define TIME_BASE_FREQ 10000000ULL // QEMU virt timebase is typically 10 MHz (10,000,000)
#define SCHEDULE_TIME  50          // Value in ms
#define SCHEDULE_TICK  ((SCHEDULE_TIME * TIME_BASE_FREQ) / 1000)

struct sbiret {
    long error;
    long value;
};

struct trap_frame {
    uint32_t ra;
    uint32_t gp;
    uint32_t tp;
    uint32_t t0;
    uint32_t t1;
    uint32_t t2;
    uint32_t t3;
    uint32_t t4;
    uint32_t t5;
    uint32_t t6;
    uint32_t a0;
    uint32_t a1;
    uint32_t a2;
    uint32_t a3;
    uint32_t a4;
    uint32_t a5;
    uint32_t a6;
    uint32_t a7;
    uint32_t s0;
    uint32_t s1;
    uint32_t s2;
    uint32_t s3;
    uint32_t s4;
    uint32_t s5;
    uint32_t s6;
    uint32_t s7;
    uint32_t s8;
    uint32_t s9;
    uint32_t s10;
    uint32_t s11;
    uint32_t sp;
} __attribute__((packed));

struct process {
    int pid;                // Process ID
    int state;              // Process state: PROC_UNUSED or PROC_RUNNABLE
    vaddr_t sp;             // Stack Pointer
    uint32_t *page_table;   // Page table 1 pointer
    uint8_t stack[8192];    // Kernel Stack
};

extern struct process procs[PROCS_MAX];
extern struct process *current_proc;
extern struct process *idle_proc;

#define READ_CSR(reg)                                                          \
    ({                                                                         \
        unsigned long __tmp;                                                   \
        __asm__ __volatile__("csrr %0, " #reg : "=r"(__tmp));                  \
        __tmp;                                                                 \
    })

#define WRITE_CSR(reg, value)                                                  \
    do {                                                                       \
        uint32_t __tmp = (value);                                              \
        __asm__ __volatile__("csrw " #reg ", %0" ::"r"(__tmp));                \
    } while (0)

#define PANIC(fmt, ...)                                                        \
    do {                                                                       \
        printf("PANIC: %s:%d: " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__);  \
        while (1) {}                                                           \
    } while (0)

#define READ_TIME()  READ_CSR(time)
#define READ_TIMEH() READ_CSR(timeh)

// UART I/O
void uart_putchar(char ch);
long uart_getchar(void);

// Trap & Interrupt Handling
void handle_syscall(struct trap_frame *f);
void intr_timer(void);
void handle_interrupt(struct trap_frame *f, uint32_t cause);
void handle_trap(struct trap_frame *f);
void kernel_trap_entry(void);
void m_trap(void);

// Memory & Page Tables
paddr_t alloc_pages(uint32_t n);
void map_page(uint32_t *table1, uint32_t vaddr, paddr_t paddr, uint32_t flags);

// Process & Context Management
void switch_context(uint32_t *prev_sp, uint32_t *next_sp);
void user_entry(void);
struct process *create_process(const void *image, size_t image_size);
void delay(void);
void yield(void);

// Timer (Sstc)
void timer_init(void);
uint64_t read_time(void);
void write_stimecmp(uint64_t deadline);
void sstc_timer_init(void);

// Boot & Kernel Entry
void start(void);
void kernel_main(void);
void boot(void);
