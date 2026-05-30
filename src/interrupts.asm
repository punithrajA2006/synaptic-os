[bits 32]

extern keyboard_callback
extern timer_callback      ; NEW: Tell Assembly our C timer function exists

global keyboard_handler
global timer_handler       ; NEW: Make this available to C

; --- KEYBOARD HANDLER (Slot 33) ---
keyboard_handler:
    pushad              
    cld                 
    call keyboard_callback 
    popad               
    iretd               

; --- TIMER HANDLER (Slot 32) ---
timer_handler:
    pushad
    cld
    call timer_callback    ; Jump to the C clock code
    popad
    iretd