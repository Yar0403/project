#include <iostream>
#include <iomanip>
#include <cmath>

#include "params.h"
#include "physics.h"
#include "render.h"

using namespace std;

char grid[GRID_H][GRID_W + 1];

void put_char(int col, int row, char c) {
    if (col >= 0 && col < GRID_W && row >= 0 && row < GRID_H)
    {
        grid[row][col] = c;
    }
}

void draw_line(int x0, int y0, int x1, int y1, char c)
{
    for (int i = 0; i <= 50; i++)
    {
        double part = i / 50.0;
        int x = round_to_int(x0 + (x1 - x0) * part);
        int y = round_to_int(y0 + (y1 - y0) * part);
        put_char(x, y, c);
    }
}

void place_pendulum_on_grid()
{
    for (int r = 0; r < GRID_H; r++)
    {
        for (int c = 0; c < GRID_W; c++)
        {
            grid[r][c] = ' ';
        }
        grid[r][GRID_W] = '\0';
    }

    double rows_per_m = (GRID_H / 2.0 - 1.0) / (bob1.len + bob2.len);
    double cols_per_m = rows_per_m * 2.0;
    int cx = GRID_W / 2;
    int cy = GRID_H / 2;

    int r_bound = cy - round_to_int(p[P_BOUND] * rows_per_m);
    if (r_bound >= 0 && r_bound < GRID_H)
    {
        for (int c = 0; c < GRID_W; c++)
        {
            put_char(c, r_bound, '~');
        }
    }

    double x1 = bob1.len * sin(y[0]);
    double y1 = -bob1.len * cos(y[0]);
    double x2 = x1 + bob2.len * sin(y[2]);
    double y2 = y1 - bob2.len * cos(y[2]);

    int c1 = cx + round_to_int(x1 * cols_per_m);
    int r1 = cy - round_to_int(y1 * rows_per_m);
    int c2 = cx + round_to_int(x2 * cols_per_m);
    int r2 = cy - round_to_int(y2 * rows_per_m);

    draw_line(cx, cy, c1, r1, '*');
    draw_line(c1, r1, c2, r2, '*');
    put_char(cx, cy, '+');
    put_char(c1, r1, 'O');
    put_char(c2, r2, '@');
}

int mode = MODE_NORMAL;
int selected = 0;
int message_frames = 0;
bool paused = false;
bool running = true;

string input_text;
string error_text;
string message_text;
double new_value = 0.0;

void show_message(const char text[]) {
    message_text = text;
    message_frames = 60;
}

void calc_row(const char label[], char kind, int prec, double v1, double v2)
{
    cout << ' ' << label << ' ';
    if (kind == 'e')
    {
        cout << scientific << showpos;
    }
    else
    {
        cout << fixed;
    }
    cout << setprecision(prec) << setw(12) << v1;
    cout << "  ";
    cout << setw(12) << v2;
    cout << "          ";
    cout << defaultfloat << noshowpos << setprecision(6);
}

void print_right_part(int row)
{
    if (row == 0) {
        cout << "ПАРАМЕТРЫ                     значение   ед.     допустимо          ";
    }
    else if (row >= 1 && row <= PARAM_COUNT)
    {
        int n = row - 1;
        char marker = ' ';
        if (mode != MODE_NORMAL && n == selected)
        {
            marker = '>';
        }
        cout << marker << '[' << info[n].key << "] " << info[n].name << ' '
            << setw(10) << p[n] << "  " << info[n].unit
            << "  [" << info[n].min << " .. " << info[n].max << "]        ";
    }
    else
    {
        int calc_line = row - PARAM_COUNT;
        if (calc_line == 1)      cout << "РАСЧЁТ                          Груз 1        Груз 2                ";
        else if (calc_line == 2) calc_row("Среда (1-верх, 2-низ)   ", 'f', 0, (double)bob1.medium, (double)bob2.medium);
        else if (calc_line == 3) calc_row("Сила Архимеда Fa, Н     ", 'f', 4, bob1.fa, bob2.fa);
        else if (calc_line == 4) calc_row("Длина L, м              ", 'f', 6, bob1.len, bob2.len);
        else if (calc_line == 5) calc_row("Удлинение dL/L0         ", 'e', 3, bob1.len / p[P_L1] - 1.0, bob2.len / p[P_L2] - 1.0);
        else if (calc_line == 6) calc_row("Температура, К          ", 'f', 2, bob1.temp, bob2.temp);
        else if (calc_line == 7) calc_row("Высота груза, м         ", 'f', 2, bob1.height, bob2.height);
        else if (calc_line == 8) calc_row("Ускорение g, м/с^2      ", 'f', 5, bob1.g, bob2.g);
        else if (calc_line == 9) calc_row("Угол, град              ", 'f', 1, y[0] * 180.0 / PI, y[2] * 180.0 / PI);
        else if (calc_line == 10) calc_row("Ветер на грузе, м/с     ", 'f', 3, bob1.wind, bob2.wind);
    }
}

void print_header(const char tail[])
{
    cout << " ДВОЙНОЙ МАЯТНИК   t = " << fixed << setprecision(2) << sim_time
        << " с   Граница сред: " << showpos << p[P_BOUND] << noshowpos
        << " м   Ветер: " << showpos << setprecision(1) << p[P_WIND] << noshowpos
        << " м/с" << tail << '\n';
    cout << defaultfloat << setprecision(6);
}

void draw_screen()
{
    place_pendulum_on_grid();

    cout << "\033[H";

    if (paused) {
        print_header("   [ПАУЗА]          ");
    }
    else {
        print_header("                    ");
    }

    for (int r = 0; r < GRID_H; r++) {
        cout << grid[r] << " | ";
        print_right_part(r);
        cout << '\n';
    }

    for (int i = 0; i < 115; i++) {
        cout << '-';
    }
    cout << '\n';

    if (mode == MODE_NORMAL) {
        if (message_frames > 0) {
            cout << ' ' << left << setw(105) << message_text << right << '\n';
        }
        else {
            cout << " Клавиши параметров: T, K, G, H, E, B (граница), V/U (вязкость), D/F (плотность сред), W (ветер), 1-8.   \n";
        }
        cout << " Быстрая регулировка высоты границы двух сред: [+] поднять выше   [-] опустить ниже                      \n";
        cout << " [P] пауза    [R] сброс углов    [Q] выход                                                               \n";
    }
    else if (mode == MODE_INPUT) {
        cout << " Ввод: [" << info[selected].key << "] " << info[selected].name
            << " (" << info[selected].unit << ")   допустимо от "
            << info[selected].min << " до " << info[selected].max
            << "                              \n";
        cout << " Значение: " << input_text << "_   " << left << setw(65) << error_text << right << '\n';
        cout << " [Enter] далее    [Esc] отмена    [Backspace] стереть    (можно писать 1.5e-5)                           \n";
    }
    else {
        cout << " Применить: " << info[selected].name << " = " << new_value << ' '
            << info[selected].unit << " ?                                                \n";
        cout << " [Enter] или [Y] - да      [Esc] или [N] - нет                                                           \n";
        cout << "                                                                                                         \n";
    }

    cout.flush();
}
