#ifndef INPUT_H
#define INPUT_H

void restore_terminal();
void raw_terminal();
int read_key();
void apply_parameter(int idx, double val);
void stop_input(const char msg[]);
void handle_key(int c);
double get_time();
void sleep_ms(double ms);

#endif
