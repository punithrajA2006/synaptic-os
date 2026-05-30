#include "screen.h"

// Forward declaration of our hardware function
unsigned char inb(unsigned short port);

// The Keyboard Translation Map
const char kbd_US[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',   
  '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',   
    0,  'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',   
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',   0,
    '*', 0,  ' '
};

void main() {
    clear_screen();
    print("Synaptic OS Terminal\n");
    print("====================\n\n");
    print("> ");

    // 1. Flush the hardware buffer
    while (inb(0x64) & 0x01) {
        inb(0x60);
    }

    unsigned char last_scancode = 0;

    // 2. The Infinite Kernel Loop
    while(1) {
        if (inb(0x64) & 0x01) {
            unsigned char scancode = inb(0x60);
            
            if (scancode != last_scancode) {
                // If it's a key press (not a release)
                if (scancode < 0x80) {
                    
                    // Translate the raw electrical code to an English letter!
                    char ascii = kbd_US[scancode];
                    
                    if (ascii != 0) {
                        print_char(ascii);
                    }
                }
                last_scancode = scancode;
            }
        }
    }
}

// The raw hardware reading function, safely hidden at the bottom
unsigned char inb(unsigned short port) {
    unsigned char result;
    __asm__ volatile("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}