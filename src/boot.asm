[bits 16]
[org 0x7c00]

start:
    ; 1. Load the Kernel from the Disk into RAM (Address 0x1000)
    mov ah, 0x02        ; BIOS Read Sector function
    mov al, 15          ; Read 15 sectors of data (plenty of room for our tiny C file)
    mov ch, 0x00        ; Cylinder 0
    mov dh, 0x00        ; Head 0
    mov cl, 0x02        ; Start at Sector 2 (Sector 1 is this bootloader)
    mov bx, 0x1000      ; Put the loaded code into RAM at memory address 0x1000
    int 0x13            ; Trigger BIOS disk interrupt!

    ; 2. Switch to 32-bit Protected Mode
    cli                     
    lgdt [gdt_descriptor]   
    mov eax, cr0            
    or eax, 0x1             
    mov cr0, eax            
    jmp CODE_SEG:init_pm    

gdt_start:
gdt_null:
    dd 0x0
    dd 0x0
gdt_code:
    dw 0xffff
    dw 0x0
    db 0x0
    db 10011010b
    db 11001111b
    db 0x0
gdt_data:
    dw 0xffff
    dw 0x0
    db 0x0
    db 10010010b
    db 11001111b
    db 0x0
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

[bits 32]
init_pm:
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ebp, 0x90000
    mov esp, ebp

    ; 3. Jump to the C code we loaded into RAM!
    call 0x1000         

halt:
    hlt
    jmp halt

times 510-($-$$) db 0
dw 0xaa55