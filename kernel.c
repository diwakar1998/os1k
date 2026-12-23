#include "kernel.h"
#include "common.h"

typedef unsigned char uint8_t;
typedef unsigned int uint32_t;
typedef uint32_t size_t;

extern char __bss[], __bss_end[], __stack_top[]; // Get the pointers of the respective sections
extern char __free_ram[], __free_ram_end[];      // Allocator plays here
extern char __kernel_base[];
extern char _binary_shell_bin_start[], _binary_shell_bin_size[];

struct process *current_proc;   // Process that is currently running
struct process *idle_proc;      // Idle process


/*

// Not used without opensbi

struct sbiret sbi_call(long arg0, long arg1, long arg2, long arg3, long arg4,
                       long arg5, long fid, long eid) {
    register long a0 __asm__("a0") = arg0;  // Args used for the 
    register long a1 __asm__("a1") = arg1;  // function call
    register long a2 __asm__("a2") = arg2;
    register long a3 __asm__("a3") = arg3;
    register long a4 __asm__("a4") = arg4;
    register long a5 __asm__("a5") = arg5;
    register long a6 __asm__("a6") = fid;   // Function ID
    register long a7 __asm__("a7") = eid;   // Extension ID

    __asm__ __volatile__("ecall"
                         : "=r"(a0), "=r"(a1)   // Outputs regs will contain error, value
                         : "r"(a0), "r"(a1), "r"(a2), "r"(a3), "r"(a4), "r"(a5),
                           "r"(a6), "r"(a7)     // Args supplied to the func, a0,a1 will get 
                         : "memory");           // overwritten while other are preserved

    return (struct sbiret){.error = a0, .value = a1};
}
*/

#define UART0 0x10000000u
#define UART_DATA (*(volatile uint8_t *)(UART0 + 0))
#define UART_LSR  (*(volatile uint8_t *)(UART0 + 5))

void putchar(char ch) { while (!(UART_LSR & 0x20)) ; UART_DATA = ch; }
long getchar(void)
{
    if (UART_LSR & 0x01) {
        char ch = UART_DATA;
        putchar(ch);       // Echo received character
        return ch;
    }

    return -1;
}

void handle_syscall(struct trap_frame *f) {
    switch (f->a3) {
        case SYS_EXIT:
            printf("process %d exited\n", current_proc->pid);
            current_proc->state = PROC_EXITED;
            yield();
            PANIC("Wont hit here\n");
            break;
        case SYS_GETCHAR:
            while (1) {
                long ch = getchar();
                if(ch >= 0) {
                    f->a0 = ch;
                    break;
                }
            }
            yield();
            break;
        case SYS_PUTCHAR:
            putchar(f->a0);
            break;
        default:
            PANIC("unexpected syscall a3=%x\n", f->a3);
    }
}

void handle_trap(struct trap_frame *f) {
    uint32_t scause = READ_CSR(scause);
    uint32_t stval = READ_CSR(stval);
    uint32_t user_pc = READ_CSR(sepc);
    if (scause == SCAUSE_ECALL) { // Supervisor call made in U mode
        handle_syscall(f);
        user_pc += 4;
    } else {
        PANIC("unexpected trap scause=%x, stval=%x, sepc=%x\n", scause, stval, user_pc);
    }

    WRITE_CSR(sepc, user_pc);
}

__attribute__((naked))
__attribute__((aligned(4)))
void kernel_trap_entry(void) {
    __asm__ __volatile__(
                            // Save registers in stack
        // Retrieve the kernel stack of running process from sscratch
        "csrrw sp, sscratch, sp\n"

        "addi sp, sp, -4 * 31\n"
        "sw ra,  4 * 0(sp)\n"
        "sw gp,  4 * 1(sp)\n"
        "sw tp,  4 * 2(sp)\n"
        "sw t0,  4 * 3(sp)\n"
        "sw t1,  4 * 4(sp)\n"
        "sw t2,  4 * 5(sp)\n"
        "sw t3,  4 * 6(sp)\n"
        "sw t4,  4 * 7(sp)\n"
        "sw t5,  4 * 8(sp)\n"
        "sw t6,  4 * 9(sp)\n"
        "sw a0,  4 * 10(sp)\n"
        "sw a1,  4 * 11(sp)\n"
        "sw a2,  4 * 12(sp)\n"
        "sw a3,  4 * 13(sp)\n"
        "sw a4,  4 * 14(sp)\n"
        "sw a5,  4 * 15(sp)\n"
        "sw a6,  4 * 16(sp)\n"
        "sw a7,  4 * 17(sp)\n"
        "sw s0,  4 * 18(sp)\n"
        "sw s1,  4 * 19(sp)\n"
        "sw s2,  4 * 20(sp)\n"
        "sw s3,  4 * 21(sp)\n"
        "sw s4,  4 * 22(sp)\n"
        "sw s5,  4 * 23(sp)\n"
        "sw s6,  4 * 24(sp)\n"
        "sw s7,  4 * 25(sp)\n"
        "sw s8,  4 * 26(sp)\n"
        "sw s9,  4 * 27(sp)\n"
        "sw s10, 4 * 28(sp)\n"
        "sw s11, 4 * 29(sp)\n"

        // Retrieve and save the sp at the time of exception
        "csrr a0, sscratch\n"
        "sw a0, 4 * 30(sp)\n"

        // Reset the kernel stack.
        "addi a0, sp, 4 * 31\n"
        "csrw sscratch, a0\n"

        "mv a0, sp\n"       // Setting Arguments to be passed to handle_trap
        "call handle_trap\n"
                            // Restore the registers from the stack
        "lw ra,  4 * 0(sp)\n"
        "lw gp,  4 * 1(sp)\n"
        "lw tp,  4 * 2(sp)\n"
        "lw t0,  4 * 3(sp)\n"
        "lw t1,  4 * 4(sp)\n"
        "lw t2,  4 * 5(sp)\n"
        "lw t3,  4 * 6(sp)\n"
        "lw t4,  4 * 7(sp)\n"
        "lw t5,  4 * 8(sp)\n"
        "lw t6,  4 * 9(sp)\n"
        "lw a0,  4 * 10(sp)\n"
        "lw a1,  4 * 11(sp)\n"
        "lw a2,  4 * 12(sp)\n"
        "lw a3,  4 * 13(sp)\n"
        "lw a4,  4 * 14(sp)\n"
        "lw a5,  4 * 15(sp)\n"
        "lw a6,  4 * 16(sp)\n"
        "lw a7,  4 * 17(sp)\n"
        "lw s0,  4 * 18(sp)\n"
        "lw s1,  4 * 19(sp)\n"
        "lw s2,  4 * 20(sp)\n"
        "lw s3,  4 * 21(sp)\n"
        "lw s4,  4 * 22(sp)\n"
        "lw s5,  4 * 23(sp)\n"
        "lw s6,  4 * 24(sp)\n"
        "lw s7,  4 * 25(sp)\n"
        "lw s8,  4 * 26(sp)\n"
        "lw s9,  4 * 27(sp)\n"
        "lw s10, 4 * 28(sp)\n"
        "lw s11, 4 * 29(sp)\n"
        "lw sp,  4 * 30(sp)\n"
        "sret\n"                // Read the sepc register and jumps to the address
    );
}

// Simple Bump Allocator
paddr_t alloc_pages(uint32_t n) {
    static paddr_t next_paddr = (paddr_t) __free_ram;
    paddr_t paddr = next_paddr;
    next_paddr += n * PAGE_SIZE;

    if (next_paddr > (paddr_t) __free_ram_end)
        PANIC("Out of Memory\n");

    memset((void *) paddr, 0, n * PAGE_SIZE);
    return paddr;
}

__attribute__((naked)) void switch_context(uint32_t *prev_sp,
                                           uint32_t *next_sp) {
    __asm__ __volatile__(
        // Save callee-saved registers onto the current process's stack.
        "addi sp, sp, -13 * 4\n" // Allocate stack space for 13 4-byte registers
        "sw ra,  0  * 4(sp)\n"   // Save callee-saved registers only
        "sw s0,  1  * 4(sp)\n"
        "sw s1,  2  * 4(sp)\n"
        "sw s2,  3  * 4(sp)\n"
        "sw s3,  4  * 4(sp)\n"
        "sw s4,  5  * 4(sp)\n"
        "sw s5,  6  * 4(sp)\n"
        "sw s6,  7  * 4(sp)\n"
        "sw s7,  8  * 4(sp)\n"
        "sw s8,  9  * 4(sp)\n"
        "sw s9,  10 * 4(sp)\n"
        "sw s10, 11 * 4(sp)\n"
        "sw s11, 12 * 4(sp)\n"

        // Switch the stack pointer.  
        "sw sp, (a0)\n"         // *prev_sp = sp; 
        "lw sp, (a1)\n"         // Switch stack pointer (sp) here

        // Restore callee-saved registers from the next process's stack.
        "lw ra,  0  * 4(sp)\n"  // Restore callee-saved registers only
        "lw s0,  1  * 4(sp)\n"
        "lw s1,  2  * 4(sp)\n"
        "lw s2,  3  * 4(sp)\n"
        "lw s3,  4  * 4(sp)\n"
        "lw s4,  5  * 4(sp)\n"
        "lw s5,  6  * 4(sp)\n"
        "lw s6,  7  * 4(sp)\n"
        "lw s7,  8  * 4(sp)\n"
        "lw s8,  9  * 4(sp)\n"
        "lw s9,  10 * 4(sp)\n"
        "lw s10, 11 * 4(sp)\n"
        "lw s11, 12 * 4(sp)\n"
        "addi sp, sp, 13 * 4\n"  // We've popped 13 4-byte registers from the stack
        "ret\n"
    );
}

/*
 * Sv32 Two-Level Page Table Translation (32-bit vaddr -> 34-bit paddr):
 *
 *   vaddr: [ VPN[1] (10 bits) | VPN[0] (10 bits) | Offset (12 bits) ]
 *   PTE:   [ PPN[1] (12 bits) | PPN[0] (10 bits) | RSW (2b) | Flags (8b) ]
 *            \________ 22-bit PPN _______/                    (D A G U X W R V)
 *
 *   1. satp holds the root PPN of the Level-1 table (table1, 1024 x 4B = 4 KB).
 *   2. table1[VPN[1]] holds the PPN of the Level-2 table (table0, 4 KB).
 *      (Used only to locate table0 in RAM, then discarded.)
 *   3. table0[VPN[0]] holds the PPN of the target 4 KB physical RAM page
 *      plus permission flags (R/W/X/U/V) in the bottom 10 bits.
 *   4. Final paddr = (table0_PPN << 12) | Offset.
 *
 * Note: PPN = paddr / PAGE_SIZE (strips the bottom 12 zero bits since pages
 * are 4 KB-aligned), shifted left by 10 (<< 10) to leave room for RSW + flags.
 */

void map_page(uint32_t *table1, uint32_t vaddr, paddr_t paddr, uint32_t flags) {
    if (!is_aligned(vaddr, PAGE_SIZE))
        PANIC("unaligned vaddr %x", vaddr);

    if (!is_aligned(paddr, PAGE_SIZE))
        PANIC("unaligned paddr %x", paddr);

    uint32_t vpn1 = (vaddr >> 22) & 0x3ff;
    if ((table1[vpn1] & PAGE_V) == 0) {
        // Create the non-existent 2nd level page table
        uint32_t pt_paddr = alloc_pages(1);
        table1[vpn1] = ((pt_paddr / PAGE_SIZE) << 10) | PAGE_V;
    }

    // Set the 2nd level page table entry to map the physical page
    uint32_t vpn0 = (vaddr >> 12) & 0x3ff;
    uint32_t *table0 = (uint32_t *) ((table1[vpn1] >> 10) * PAGE_SIZE);
    table0[vpn0] = ((paddr / PAGE_SIZE) << 10) | flags | PAGE_V;
}

__attribute__((naked)) void user_entry(void) {
    __asm__ __volatile__(
        "csrw sepc, %[sepc]        \n"
        "csrw sstatus, %[sstatus]  \n"
        "sret                      \n"
        :
        : [sepc] "r" (USER_BASE),
          [sstatus] "r" (SSTATUS_SPIE)
    );
}

struct process procs[PROCS_MAX]; // All process control structures

struct process *create_process(const void *image, size_t image_size) {
    // Find unused process structs and use that for the newly created process
    struct process *proc = NULL;
    int i;
    for (i = 0; i < PROCS_MAX; i++) {
        if( procs[i].state == PROC_UNUSED) { proc = &procs[i]; break; }
    }

    if (!proc) PANIC("No free process slots\n");

    // Clean regs for the newly created process
    // Switch context will save the regs in the respective process stacks
    uint32_t *sp = (uint32_t *) &proc->stack[sizeof(proc->stack)];
    *--sp = 0;                      // s11
    *--sp = 0;                      // s10
    *--sp = 0;                      // s9
    *--sp = 0;                      // s8
    *--sp = 0;                      // s7
    *--sp = 0;                      // s6
    *--sp = 0;                      // s5
    *--sp = 0;                      // s4
    *--sp = 0;                      // s3
    *--sp = 0;                      // s2
    *--sp = 0;                      // s1
    *--sp = 0;                      // s0
    *--sp = (uint32_t) user_entry;  // ra // Process executable i.e task to be done by process

    uint32_t *kernel_page_table = (uint32_t *) alloc_pages(1);

    // Map kernel pages
    for (paddr_t paddr = (paddr_t) __kernel_base;
        paddr < (paddr_t) __free_ram_end;
        paddr += PAGE_SIZE) {
        map_page(kernel_page_table, paddr, paddr, PAGE_R | PAGE_W | PAGE_X);
    }

    // Map UART MMIO region
    map_page(kernel_page_table,UART0,UART0,PAGE_R | PAGE_W);

    // Map user pages i.e copy the raw user bytes embedded in kernel bin
    // into the user pages 
    for (uint32_t off = 0; off < image_size; off += PAGE_SIZE) {
        paddr_t user_page = alloc_pages(1);

        //Handle case where the data to be copied is smaller than the page size
        size_t remaining = image_size - off;
        size_t copy_size = PAGE_SIZE <= remaining ? PAGE_SIZE : remaining;

        // Fill and map the page
        memcpy((void *) user_page, image + off, copy_size);
        map_page(kernel_page_table , USER_BASE + off, user_page,
                PAGE_U | PAGE_R | PAGE_W | PAGE_X); // Adding user flag to the page
    }
    // Initialize fields.
    proc->pid = i + 1;
    proc->state = PROC_RUNNABLE;
    proc->sp = (uint32_t) sp;
    proc->page_table = kernel_page_table;
    return proc;
}

void delay(void) {
    for (int i = 0; i < 30000000; i++) {
        __asm__ __volatile__("nop"); // do nothing
    }
}

void yield(void) {
    // Search for a runnable process
    struct process *next = idle_proc;
    for (int i = 0; i < PROCS_MAX; i++) {
        struct process *proc = &procs[(current_proc->pid + i) % PROCS_MAX];
        if (proc->state == PROC_RUNNABLE && proc->pid > 0) {
            next = proc;
            break;
        }
    }
    // If there's no runnable process other than the current one return and continue 
    // processing
    if (next == current_proc) return;

    // Saving the stack pointer of next proc(this is what will be running now)
    __asm__ __volatile__(
        "csrw sscratch, %[sscratch]\n"
        :
        : [sscratch] "r" ((uint32_t) &next->stack[sizeof(next->stack)])
    );

    // Context Switch
    struct process *prev = current_proc;
    current_proc = next;

    // Save next proc pagetable 
    __asm__ __volatile__(
        "sfence.vma\n"
        "csrw satp, %[satp]\n"
        "sfence.vma\n"
        "csrw sscratch, %[sscratch]\n"
        :
        // Don't forget the trailing comma!
        : [satp] "r" (SATP_SV32 | ((uint32_t) next->page_table / PAGE_SIZE)),
          [sscratch] "r" ((uint32_t) &next->stack[sizeof(next->stack)])
    );
    switch_context(&prev->sp, &next->sp);
}

__attribute__((aligned(4))) void m_trap(void) {
    printf("M trap: mcause=%x mepc=%x mtval=%x\n",
           READ_CSR(mcause), READ_CSR(mepc), READ_CSR(mtval));
    for (;;);
}

void start(void) {
    WRITE_CSR(mtvec, (uint32_t) m_trap);
    uint32_t x = READ_CSR(mstatus);
    x &= ~(3u << 11); x |= (1u << 11);          // previous mode = supervisor
    WRITE_CSR(mstatus, x);
    WRITE_CSR(mepc, (uint32_t) kernel_main);
    WRITE_CSR(satp, 0);
    WRITE_CSR(medeleg, 0xffff);
    WRITE_CSR(mideleg, 0xffff);
    WRITE_CSR(mcounteren, READ_CSR(mcounteren) | 2);   // S-mode may read time
    WRITE_CSR(0x31a, READ_CSR(0x31a) | (1u << 31));    // menvcfgh.STCE, for Stage 3
    WRITE_CSR(pmpaddr0, 0xffffffff);
    WRITE_CSR(pmpcfg0, 0xf);                           // TOR, read/write/execute
    __asm__ __volatile__("mret");
}

void loop(){
    
}

void kernel_main(void) {
    //Initializing bss section with 0
    memset(__bss, 0, (size_t) __bss_end - (size_t) __bss);

    printf("\n\n");

    WRITE_CSR(stvec, (uint32_t) kernel_trap_entry);

    idle_proc = create_process(NULL, 0);
    idle_proc->pid = 0; //IDLE process proc id
    current_proc = idle_proc;

    create_process(_binary_shell_bin_start, (size_t) _binary_shell_bin_size);
    yield();
    PANIC("Switched to idle process");
}

__attribute__((section(".text.boot")))
__attribute__((naked))
void boot(void) {
    __asm__ __volatile__(
        "mv sp, %[stack_top]\n" // Set the stack pointer
        "j start\n"       // Jump to the kernel main function
        :
        : [stack_top] "r" (__stack_top) // Pass the stack top address as %[stack_top]
    );
}
