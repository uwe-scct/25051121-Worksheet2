#ifndef INCLUDE_TERMINAL_H
#define INCLUDE_TERMINAL_H

/* Run the shell forever. Needs interrupts + keyboard to be set up first. */
void terminal_run(void);

/* Parse and run one command line (modifies the string). */
void terminal_execute(char *line);

#endif /* INCLUDE_TERMINAL_H */
