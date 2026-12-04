#include <iostream>
#include <iomanip>
#include <string>
#include <cmath>

#include "params.h"
#include "physics.h"
#include "render.h"

using namespace std;

const int SEP_W = 110;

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

    int n = bob_count();
    double total = 0.0;
    for (int i = 0; i < n; i++)
    {
        total += bobs[i].len;
    }

    double zmax = max_deflection();
    double z = support_z();
    if (z > zmax)
    {
        z = zmax;
    }
    if (z < -zmax)
    {
        z = -zmax;
    }

    double rows_per_m = (GRID_H / 2.0 - 1.0) / (total + zmax);
    double rows_for_width = (GRID_W / 2.0 - 1.0) / (2.0 * total);
    if (rows_for_width < rows_per_m)
    {
        rows_per_m = rows_for_width;
    }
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

    int r_top = cy - round_to_int(z * rows_per_m);
    if (is_elastic())
    {
        int r_from = (r_top < cy) ? r_top : cy;
        int r_to = (r_top < cy) ? cy : r_top;
        for (int r = r_from; r <= r_to; r++)
        {
            put_char(cx - 3, r, '.');
        }
    }

    int col[NMAX + 1];
    int row[NMAX + 1];
    col[0] = cx;
    row[0] = r_top;
    double px = 0.0;
    double py = z;
    for (int i = 0; i < n; i++)
    {
        px += bobs[i].len * sin(y[2 * i]);
        py -= bobs[i].len * cos(y[2 * i]);
        col[i + 1] = cx + round_to_int(px * cols_per_m);
        row[i + 1] = cy - round_to_int(py * rows_per_m);
        draw_line(col[i], row[i], col[i + 1], row[i + 1], '*');
    }

    put_char(col[0], row[0], '+');
    for (int i = 1; i <= n; i++)
    {
        put_char(col[i], row[i], (i == n) ? '@' : 'O');
    }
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

static string pad(const string& s, int width)
{
    int len = 0;
    for (unsigned char c : s)
    {
        if ((c & 0xC0) != 0x80)
        {
            len++;
        }
    }
    return s + string(width > len ? width - len : 0, ' ');
}

void calc_row(const char label[], char kind, int prec, double v1, double v2)
{
    cout << ' ' << pad(label, 20) << ' ';
    if (kind == 'e')
    {
        cout << scientific << showpos;
    }
    else
    {
        cout << fixed;
    }
    cout << setprecision(prec) << setw(11) << v1;
    cout << "  ";
    cout << setw(11) << v2;
    cout << defaultfloat << noshowpos << setprecision(6);
}

void print_right_part(int row)
{
    if (row == 0) {
        cout << "   ПАРАМЕТРЫ            значение  ед.";
    }
    else if (row >= 1 && row <= PARAM_SHOWN)
    {
        int n = row - 1;
        char marker = ' ';
        if (mode != MODE_NORMAL && n == selected)
        {
            marker = '>';
        }
        cout << marker << info[n].key << ' ' << pad(info[n].name, 18) << ' '
            << setw(10) << p[n] << "  " << info[n].unit;
    }
    else
    {
        int calc_line = row - PARAM_SHOWN;
        const Bob& first = bobs[0];
        const Bob& last = bobs[bob_count() - 1];
        if (calc_line == 1)      cout << " РАСЧЁТ                    Груз 1       Груз N";
        else if (calc_line == 2) calc_row("Среда", 'f', 0, (double)first.medium, (double)last.medium);
        else if (calc_line == 3) calc_row("Сила Архимеда, Н", 'f', 4, first.fa, last.fa);
        else if (calc_line == 4) calc_row("Длина, м", 'f', 6, first.len, last.len);
        else if (calc_line == 5) calc_row("Удлинение", 'e', 3, first.len / p[P_L1] - 1.0, last.len / (bob_count() == 1 ? p[P_L1] : p[P_L2]) - 1.0);
        else if (calc_line == 6) calc_row("Температура, К", 'f', 2, first.temp, last.temp);
        else if (calc_line == 7) calc_row("Высота, м", 'f', 2, first.height, last.height);
        else if (calc_line == 8) calc_row("g, м/с^2", 'f', 5, first.g, last.g);
        else if (calc_line == 9) calc_row("Угол, град", 'f', 1, y[0] * 180.0 / PI, y[2 * (bob_count() - 1)] * 180.0 / PI);
        else if (calc_line == 10) calc_row("Ветер, м/с", 'f', 3, first.wind, last.wind);
        else if (calc_line == 11) calc_row("Погружён, %", 'f', 0, first.sub * 100.0, last.sub * 100.0);
        else if (calc_line == 12) cout << ' ' << pad("Смещ. подвеса, м", 20) << ' ' << fixed << setprecision(4) << setw(11) << support_z() << defaultfloat << setprecision(6);
    }
}

void print_header(const char tail[])
{
    cout << " МАЯТНИК   t = " << fixed << setprecision(2) << sim_time
        << " с   Граница сред: " << showpos << p[P_BOUND] << noshowpos
        << " м   Ветер: " << showpos << setprecision(1) << p[P_WIND] << noshowpos
        << " м/с   Грузов: " << bob_count() << "   Подвес: " << (is_elastic() ? "упругий" : "жёсткий")
        << tail << "\033[K\n";
    cout << defaultfloat << setprecision(6);
}

static void print_grid_row(int r)
{
    for (int c = 0; c < GRID_W; c++)
    {
        char ch = grid[r][c];
        if (ch == '.')
        {
            cout << "\033[31m.\033[0m";
        }
        else if (ch == 'O' || ch == '@')
        {
            cout << "\033[32m" << ch << "\033[0m";
        }
        else
        {
            cout << ch;
        }
    }
}

void draw_screen()
{
    place_pendulum_on_grid();

    cout << "\033[H";

    if (paused) {
        print_header("   [ПАУЗА]");
    }
    else {
        print_header("");
    }

    for (int r = 0; r < GRID_H; r++) {
        print_grid_row(r);
        cout << " | ";
        print_right_part(r);
        cout << "\033[K\n";
    }

    cout << string(SEP_W, '-') << "\033[K\n";

    cout << " Граница двух сред: [+] поднять   [-] опустить\033[K\n";
    cout << " [P] пауза   [R] сброс   [S] подвес   [N] число грузов   [Q] выход\033[K\n";

    if (mode == MODE_NORMAL) {
        cout << ' ';
        if (message_frames > 0) {
            cout << message_text;
        }
        cout << "\033[K\n\033[K";
    }
    else if (mode == MODE_INPUT) {
        cout << " Ввод: " << info[selected].name << ", " << info[selected].unit
            << "   от " << info[selected].min << " до " << info[selected].max << "\033[K\n";
        cout << " Значение: " << input_text << "_   " << error_text << "\033[K";
    }
    else {
        cout << " Применить: " << info[selected].name << " = " << new_value << ' '
            << info[selected].unit << " ?\033[K\n\033[K";
    }

    cout.flush();
}
