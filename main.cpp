#include <iostream>
#include <string>
#include <cstdlib>

#include "params.h"
#include "physics.h"
#include "render.h"
#include "input.h"

using namespace std;

int main() {
    int c;
    int key;
    double pending = 0.0;
    double last_time;
    string line;

    ios::sync_with_stdio(false);

    cout << "Число грузов (1-" << NMAX << "), Enter = " << p[P_N] << ": ";
    cout.flush();
    getline(cin, line);
    if (!line.empty()) {
        int n = atoi(line.c_str());
        if (n < 1) n = 1;
        if (n > NMAX) n = NMAX;
        p[P_N] = n;
    }

    cout << "Подвес: 0 - жёсткий, 1 - упругий, Enter = " << p[P_SUSP] << ": ";
    cout.flush();
    getline(cin, line);
    if (!line.empty()) {
        p[P_SUSP] = (atoi(line.c_str()) > 0) ? 1.0 : 0.0;
    }

    cout << "Окно терминала должно быть не меньше 115 столбцов и 41 строки.\n";
    cout << "Если окно меньше, растяните его мышью.\nКогда будет готово, нажмите Enter...\n";
    cout.flush();

    while (true) {
        c = cin.get();
        if (c == '\n' || c == EOF) {
            break;
        }
    }

    reset_pendulum();
    raw_terminal();
    cout << "\033[2J\033[H";
    cout.flush();

    last_time = get_time();

    while (running) {
        double frame_start = get_time();

        while (true) {
            key = read_key();
            if (key == -1) {
                break;
            }
            handle_key(key);
        }

        double elapsed = frame_start - last_time;
        last_time = frame_start;
        if (elapsed > 0.1) {
            elapsed = 0.1;
        }

        if (!paused) {
            int steps = 0;
            pending = pending + elapsed;
            while (pending >= DT && steps < 5000) {
                physics_step();
                sim_time = sim_time + DT;
                pending = pending - DT;
                steps++;
            }
            if (steps >= 5000) {
                pending = 0.0;
            }
        }

        update_rods();
        draw_screen();
        if (message_frames > 0) {
            message_frames--;
        }

        double used = get_time() - frame_start;
        if (used < 0.033) {
            sleep_ms((0.033 - used) * 1000.0);
        }
    }

    restore_terminal();
    cout << "\033[2J\033[H";
    cout.flush();
    return 0;
}
