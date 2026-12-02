#ifndef RENDER_H
#define RENDER_H

#include <string>

const int MODE_NORMAL = 0;
const int MODE_INPUT = 1;
const int MODE_CONFIRM = 2;

extern int mode;
extern int selected;
extern int message_frames;
extern bool paused;
extern bool running;

extern std::string input_text;
extern std::string error_text;
extern std::string message_text;
extern double new_value;

void put_char(int col, int row, char c);
void draw_line(int x0, int y0, int x1, int y1, char c);
void place_pendulum_on_grid();
void show_message(const char text[]);
void calc_row(const char label[], char kind, int prec, double v1, double v2);
void print_right_part(int row);
void print_header(const char tail[]);
void draw_screen();

#endif
