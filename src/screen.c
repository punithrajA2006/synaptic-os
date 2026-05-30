#include "screen.h"

int cursor_row = 0;
int cursor_col = 0;

void clear_screen() {
    char* video_memory = (char*) VIDEO_ADDRESS;
    int screen_size = MAX_COLS * MAX_ROWS;

    for (int i = 0; i < screen_size; i++) {
        video_memory[i * 2] = ' ';                
        video_memory[i * 2 + 1] = WHITE_ON_BLACK; 
    }
    cursor_row = 0;
    cursor_col = 0;
}

// --- NEW SCROLL FUNCTION ---
void scroll() {
    char* video_memory = (char*) VIDEO_ADDRESS;
    
    // 1. Move everything up one row
    for (int i = 1; i < MAX_ROWS; i++) {
        // Calculate the memory offset for the current row and the row above it
        int current_row_offset = i * MAX_COLS * 2;
        int previous_row_offset = (i - 1) * MAX_COLS * 2;
        
        // Copy the entire row of bytes (each column has 2 bytes: char + color)
        for (int j = 0; j < MAX_COLS * 2; j++) {
            video_memory[previous_row_offset + j] = video_memory[current_row_offset + j];
        }
    }
    
    // 2. Clear out the very last row (Row 24)
    int last_row_offset = (MAX_ROWS - 1) * MAX_COLS * 2;
    for (int j = 0; j < MAX_COLS * 2; j += 2) {
        video_memory[last_row_offset + j] = ' ';
        video_memory[last_row_offset + j + 1] = WHITE_ON_BLACK;
    }
    
    // 3. Move the cursor back up to the blank line so we can keep typing
    cursor_row = MAX_ROWS - 1;
}
// ---------------------------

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
        
        // --- NEW CHECK: IF WE HIT THE BOTTOM, SCROLL! ---
        if (cursor_row >= MAX_ROWS) {
            scroll();
        }
        
        i++;
    }
}

void print_char(char character) {
    // We package the single character into a tiny string so our existing code can read it
    char str[2];
    str[0] = character;
    str[1] = '\0';
    print(str);
}