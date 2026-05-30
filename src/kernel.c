#include "screen.h"
#include "idt.h"

// 1. FORWARD DECLARATIONS
unsigned char inb(unsigned short port);
void outb(unsigned short port, unsigned char data);
void outw(unsigned short port, unsigned short data); 
extern void keyboard_handler(); 
extern void timer_handler();     
void keyboard_callback();
void timer_callback();           
void set_idt_gate(int n, uint32_t handler);
void init_timer(uint32_t frequency); 
int strcmp(char* s1, char* s2);
void print_int(int n);
void sleep(int ms);
void set_workspace_theme(uint8_t color_code);

// 2. GLOBAL VARIABLES
struct idt_entry idt[256];
struct idt_ptr idtp;
char key_buffer[256];
int buffer_index = 0;

// THE MASTER FIXES: Volatile clock and the Alarm Flag
volatile uint32_t system_ticks = 0; 
int shutdown_pending = 0; 

const char kbd_US[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',   
  '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',   
    0,  'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',   
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',   0,
    '*', 0,  ' '
};

// 3. ENTRY POINT
void main() {
    clear_screen();
    print("Synaptic OS Core Online\n");
    print("=======================\n\n");

    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20); 
    outb(0xA1, 0x28); 
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
    outb(0x21, 0xFC); 
    outb(0xA1, 0xFF); 

    idtp.limit = (sizeof(struct idt_entry) * 256) - 1;
    idtp.base = (uint32_t) &idt;

    set_idt_gate(32, (uint32_t)timer_handler);    
    set_idt_gate(33, (uint32_t)keyboard_handler); 

    __asm__ volatile("lidtl (%0)" : : "r" (&idtp));

    init_timer(100);
    __asm__ volatile("sti");

    print("> ");

    // --- THE DEFERRED WORK LOOP ---
    while(1) {
        if (shutdown_pending == 1) {
            sleep(80); // Wait 0.8 seconds
            print("Shutting down Synaptic OS...\n");
            sleep(120); // Wait 1.2 seconds
            outw(0x604, 0x2000); // Trigger ACPI kill switch!
        }
        __asm__ volatile("hlt"); 
    }
}

// 4. HELPER FUNCTIONS
void sleep(int ms) {
    uint32_t target_ticks = system_ticks + (ms / 10);
    while (system_ticks < target_ticks) {
        __asm__ volatile("hlt");
    }
}

void set_workspace_theme(uint8_t color_code) {
    char* video_memory = (char*) 0xb8000;
    for (int i = 0; i < 1920; i++) {
        video_memory[i * 2 + 1] = color_code;
    }
}

void timer_callback() {
    system_ticks++; 
    
    if (system_ticks % 100 == 0) {
        int uptime = system_ticks / 100;
        char* video_memory = (char*) 0xb8000;
        int taskbar_offset = (24 * 80) * 2; 
        
        char* branding = " Synaptic OS | E7470 Core ";
        int b = 0;
        while(branding[b] != 0) {
            video_memory[taskbar_offset + (b * 2)] = branding[b]; 
            b++;
        }

        int clock_offset = taskbar_offset + (65 * 2);
        char* label = "UPTIME: ";
        int i = 0;
        while(label[i] != 0) {
            video_memory[clock_offset + (i * 2)] = label[i];
            i++;
        }
        
        int temp = uptime;
        char buffer[10];
        int num_len = 0;
        if (temp == 0) { buffer[num_len++] = '0'; }
        while(temp > 0) { buffer[num_len++] = (temp % 10) + '0'; temp /= 10; }
        
        for (int j = num_len - 1; j >= 0; j--) {
            video_memory[clock_offset + (i * 2)] = buffer[j];
            i++;
        }
        video_memory[clock_offset + (i * 2)] = 's';
        i++;
        while (i < 15) {
            video_memory[clock_offset + (i * 2)] = ' ';
            i++;
        }
    }
    outb(0x20, 0x20); 
}

void init_timer(uint32_t freq) {
    uint32_t divisor = 1193180 / freq;
    outb(0x43, 0x36);
    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));
}

void print_int(int n) {
    if (n == 0) { print_char('0'); return; }
    char buffer[50];
    int i = 0;
    while (n > 0) { buffer[i++] = (n % 10) + '0'; n /= 10; }
    for (int j = i - 1; j >= 0; j--) { print_char(buffer[j]); }
}

void keyboard_callback() {
    unsigned char scancode = inb(0x60); 
    
    if (scancode < 0x80) { 
        char ascii = kbd_US[scancode];
        if (ascii != 0) {
            if (ascii == '\n') {
                print_char('\n');
                key_buffer[buffer_index] = '\0'; 
                
                if (strcmp(key_buffer, "time") == 0) {
                    print("System Uptime: ");
                    print_int(system_ticks / 100); 
                    print(" seconds\n");
                } 
                else if (strcmp(key_buffer, "matrix") == 0) {
                    set_workspace_theme(0x02); 
                    print("Matrix protocol initiated.\n");
                } 
                else if (strcmp(key_buffer, "alert") == 0) {
                    set_workspace_theme(0x0C); 
                    print("RED ALERT.\n");
                } 
                else if (strcmp(key_buffer, "clear") == 0) {
                    set_workspace_theme(0x0F); 
                    clear_screen();
                } 
                // --- THE ALARM TRIGGER ---
                else if (strcmp(key_buffer, "shutdown") == 0) {
                    print("\nSaving session...\n");
                    shutdown_pending = 1; 
                } 
                // -------------------------
                else if (buffer_index > 0) {
                    print("Unknown command. Try 'matrix', 'alert', 'clear', or 'shutdown'.\n");
                }
                
                buffer_index = 0;
                print("> ");
            } else if (ascii == '\b') {
                if (buffer_index > 0) {
                    buffer_index--;
                    print_char('\b');
                }
            } else {
                if (buffer_index < 255) {
                    key_buffer[buffer_index] = ascii;
                    buffer_index++;
                    print_char(ascii);
                }
            }
        }
    }
    outb(0x20, 0x20); 
}

void set_idt_gate(int n, uint32_t handler) {
    idt[n].base_lo = handler & 0xFFFF;
    idt[n].sel = 0x08; 
    idt[n].always0 = 0;
    idt[n].flags = 0x8E; 
    idt[n].base_hi = (handler >> 16) & 0xFFFF;
}

unsigned char inb(unsigned short port) {
    unsigned char result;
    __asm__ volatile("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

void outb(unsigned short port, unsigned char data) {
    __asm__ volatile("outb %0, %1" : : "a"(data), "Nd"(port));
}

void outw(unsigned short port, unsigned short data) {
    __asm__ volatile("outw %0, %1" : : "a"(data), "Nd"(port));
}

int strcmp(char* s1, char* s2) {
    int i = 0;
    while (s1[i] == s2[i]) {
        if (s1[i] == '\0') return 0; 
        i++;
    }
    return s1[i] - s2[i]; 
}