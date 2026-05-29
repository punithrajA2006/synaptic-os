void main() {
    // 0xB8000 is the exact physical memory address of the graphics card's text buffer
    char* video_memory = (char*) 0xb8000;
    
    // The message we want to print
    char* message = "Synaptic OS Kernel initialized in C!";
    
    int index = 0;
    int video_index = 0;
    
    // Loop through our string until we hit the invisible '0' (end of string)
    while (message[index] != 0) {
        video_memory[video_index] = message[index];       // The Character
        video_memory[video_index + 1] = 0x0A;             // The Color (Light Green on Black)
        
        index++;
        video_index += 2; // Move 2 bytes (1 for char, 1 for color)
    }
    
    // A kernel should never stop running, so we trap it in an infinite loop
    while(1) {}
}