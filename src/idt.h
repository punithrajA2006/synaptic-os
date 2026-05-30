#ifndef IDT_H
#define IDT_H

#include <stdint.h>

// This defines exactly what one "row" in the IDT looks like
struct idt_entry {
    uint16_t base_lo;   // Lower 16 bits of the address to jump to
    uint16_t sel;       // Kernel segment selector
    uint8_t  always0;   // This MUST always be zero
    uint8_t  flags;     // Tells the CPU "this is an interrupt gate"
    uint16_t base_hi;   // Upper 16 bits of the address to jump to
} __attribute__((packed));

// A pointer to the entire table, which we will give to the CPU
struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

#endif