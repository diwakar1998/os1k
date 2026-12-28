#include "../include/common.h"

void putchar(char ch);

void printf(const char *fmt, ...) {
    va_list vargs;
    va_start(vargs, fmt);
    
    while (*fmt) {
        if(*fmt == '%') {
            fmt++; // Skip the '%'
            switch (*fmt) { // Read next char
                case '\0' : // '%' at the end of fmt string
                    putchar('%');
                    goto end;
                case '%': // Prints '%'
                    putchar('%');
                    break;
                case 's': { // Prints a Null terminated string
                    const char *s = va_arg(vargs, const char *);
                    while(*s) putchar(*s++);
                    break;
                }
                case 'd': { // Prints a integer in decimal 
                    int value = va_arg(vargs, int);

                    if(value < 0) {
                        putchar('-');
                        value = -value;
                    }

                    // looping to find out what is the highest 
                    // power of 10 present in the value
                    int divisor = 1;
                    while (value / divisor > 9) {
                        divisor *= 10;
                    }
                    
                    // Extracts number individually and print them
                    while (divisor > 0) {
                        putchar('0' + value / divisor);
                        value %= divisor;
                        divisor /= 10;
                    }

                    break;
                }
                case 'x' : { // Prints a integer in hexadecimal
                    int value = va_arg(vargs, int);
                    for (int i = 7; i >= 0; i--){ // Looping through 4 bytes 
                    // 8 characters hence 0-7
                        int nibble = (value >> (i * 4)) & 0xf;
                        putchar("0123456789abcdef"[nibble]); 
                    }
                    break;
                }
            }
        } else {
            putchar(*fmt);
        }

        fmt++;
    }

end:
    va_end(vargs);
}

void *memset(void *buf, char c, size_t n) {
    uint8_t *_buf = (uint8_t *) buf;
    while (n--) *_buf++ = c;
    return buf;
}

void *memcpy(void *dst, const void *src, size_t n) {
    uint8_t *_dst = (uint8_t *) dst;
    const uint8_t *_src = (const uint8_t *) src;
    while (n--) *_dst++ = *_src++;
    return dst;
}

char *strcpy(char *dst, const char *src){
    uint8_t *_dst = (uint8_t *) dst;
    const uint8_t *_src = (const uint8_t *) src;
    while (*src) *_dst++ = *_src++;
    *_dst = '\0';
    return dst;
}

int strcmp(const char *s1, const char *s2){
    while (*s1 && *s2) {
        if(*s1 != *s2) break;
        s1++; s2++;
    }
    return *(unsigned char *)s1 - *(unsigned char *)s2;
}

void delay(void) {
    for (int i = 0; i < 30000000; i++) {
        __asm__ __volatile__("nop");
    }
}
