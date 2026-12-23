/* Entry named boot */
ENTRY(boot)

SECTIONS {
    /*  0x80000000 – Beginning of RAM
        OpenSBI firmware region
        Firmware executes in M-mode and provides the SBI interface to the supervisor-mode kernel.

        0x80200000 – Kernel entry
        S-mode kernel
        OpenSBI transfers control to the operating-system kernel here.
    */
    . = 0x80000000;
    __kernel_base = .;

    .text :{
        KEEP(*(.text.boot));
        *(.text .text.*); /* Load all the text sections here */
    }

    .rodata : ALIGN(4) {
        *(.rodata .rodata.*);
    }

    .data : ALIGN(4){
        *(.data .data.*);
    }

    .bss : ALIGN(4) {
        __bss = .;
        *(.bss .bss.* .sbss .sbss.*);
        __bss_end = .;
    }

    . = ALIGN(4);
    . += 128 * 1024; /* 128kb */
    __stack_top = .;

    /* Memory which will be handled by allocator*/
    . = ALIGN(4096);       /* 4KB  aligned */
    __free_ram = .;
    . += 64 * 1024 * 1024; /* 64MB */
    __free_ram_end =.;
}