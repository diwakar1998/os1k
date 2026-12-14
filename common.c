#include "common.h"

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
                case 's': // Prints a Null terminated string
                    const char *s = va_arg(vargs, const char *);
                    while(*s) putchar(*s++);
                    break;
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