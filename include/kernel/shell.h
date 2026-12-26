#ifndef KERNEL_SHELL_H          // Prevent multiple inclusion of shell.h
#define KERNEL_SHELL_H          // Mark KERNEL_SHELL_H as defined

void shell_init(void);          // Clear command buffer and display the initial "TestOS> " prompt
void shell_run(void);           // Infinite loop that waits for keystrokes and runs commands

#endif                          // End of KERNEL_SHELL_H header guard
