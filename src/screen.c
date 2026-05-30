#include "screen.h"

int cursor_row = 0;
int cursor_col = 0;

// NEW: We restrict the terminal to rows 0-23. Row 24 is reserved for the OS Taskbar!
#define WORKSPACE_ROWS 24 

void clear_screen() {
    char* video_memory = (char*) VIDEO_ADDRESS;

    // 1. Clear the main terminal workspace (Black background)
    for (int i = 0; i < MAX_COLS * WORKSPACE_ROWS; i++) {
        video_memory[i * 2] = ' ';                
        video_memory[i * 2 + 1] = WHITE_ON_BLACK; 
    }
    
    // 2. Draw a solid Blue Taskbar at the bottom (Row 24)
    for (int i = MAX_COLS * WORKSPACE_ROWS; i < MAX_COLS * MAX_ROWS; i++) {
        video_memory[i * 2] = ' ';                
        video_memory[i * 2 + 1] = 0x1F; // White text, Blue background
    }
    
    cursor_row = 0;
    cursor_col = 0;
}

void scroll() {
    char* video_memory = (char*) VIDEO_ADDRESS;
    
    // Move everything up, but ONLY inside the workspace. The Taskbar is safe!
    for (int i = 1; i < WORKSPACE_ROWS; i++) {
        int current_offset = i * MAX_COLS * 2;
        int prev_offset = (i - 1) * MAX_COLS * 2;
        for (int j = 0; j < MAX_COLS * 2; j++) {
            video_memory[prev_offset + j] = video_memory[current_offset + j];
        }
    }
    
    // Blank out the last workspace row (Row 23)
    int last_row_offset = (WORKSPACE_ROWS - 1) * MAX_COLS * 2;
    for (int j = 0; j < MAX_COLS * 2; j += 2) {
        video_memory[last_row_offset + j] = ' ';
        video_memory[last_row_offset + j + 1] = WHITE_ON_BLACK;
    }
    
    cursor_row = WORKSPACE_ROWS - 1;
}

void print(char* message) {
    char* video_memory = (char*) VIDEO_ADDRESS;
    int i = 0;

    while (message[i] != 0) {
        if (message[i] == '\n') {
            cursor_row++;
            cursor_col = 0;
        } else {
            int offset = (cursor_row * MAX_COLS + cursor_col) * 2;
            video_memory[offset] = message[i];
            video_memory[offset + 1] = WHITE_ON_BLACK;
            cursor_col++;
        }

        if (cursor_col >= MAX_COLS) {
            cursor_col = 0;
            cursor_row++;
        }
        
        // Check if we hit the bottom of the WORKSPACE, not the whole screen!
        if (cursor_row >= WORKSPACE_ROWS) {
            scroll();
        }
        i++;
    }
}

void print_char(char character) {
    if (character == '\b') {
        if (cursor_col > 0) {
            cursor_col--; 
        } 
        char* video_memory = (char*) VIDEO_ADDRESS;
        int offset = (cursor_row * MAX_COLS + cursor_col) * 2;
        video_memory[offset] = ' ';
        video_memory[offset + 1] = WHITE_ON_BLACK;
        return;
    }

    char str[2] = {character, '\0'};
    print(str);
}