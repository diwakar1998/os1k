#include "../include/kernel.h"

uint64_t read_time(void) {
    uint32_t hi1, lo, hi2;

    do {
        hi1 = READ_TIMEH();
        lo  = READ_TIME();
        hi2 = READ_TIMEH();
    } while (hi1 != hi2);

    return ((uint64_t)hi1 << 32) | lo;
}

void write_stimecmp(uint64_t deadline) {
    WRITE_CSR(stimecmp, 0xffffffff);
    WRITE_CSR(stimecmph, (uint32_t)(deadline >> 32));
    WRITE_CSR(stimecmp, (uint32_t)deadline);
}

void sstc_timer_init(void) {
    uint64_t now = read_time();
    write_stimecmp(now + SCHEDULE_TICK);

    // Enable Supervisor Timer Interrupt
    WRITE_CSR(sie, READ_CSR(sie) | (1u << 5));
}

void intr_timer(void) {
    // printf("Timer interrupt triggered\n");
    uint64_t now = read_time();
    write_stimecmp(now + SCHEDULE_TICK);
    yield();
}
