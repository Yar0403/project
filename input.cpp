#include <iostream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <cctype>
#include <chrono>
#include <thread>

#include "params.h"
#include "physics.h"
#include "render.h"
#include "input.h"

using namespace std;

void restore_terminal() {
    system("stty sane");
}

void raw_terminal() {
    system("stty -icanon -echo -isig min 0 time 0");
}

int read_key() {
    char ch;
    if (!cin.get(ch)) {
        cin.clear();
        return -1;
    }
    if (ch != 27) {
        return (unsigned char)ch;
    }
    if (!cin.get(ch)) {
        cin.clear();
        return 27;
    }
    while (cin.get(ch)) {
    }
    cin.clear();
    return 0;
}

void apply_parameter(int idx, double val) {
    p[idx] = val;

    if (idx == P_M1 || idx == P_RHO_B1) {
        p[P_VOL1] = p[P_M1] / p[P_RHO_B1];
    }
    else if (idx == P_VOL1) {
        p[P_RHO_B1] = p[P_M1] / p[P_VOL1];
    }

    if (idx == P_M2 || idx == P_RHO_B2) {
        p[P_VOL2] = p[P_M2] / p[P_RHO_B2];
    }
    else if (idx == P_VOL2) {
        p[P_RHO_B2] = p[P_M2] / p[P_VOL2];
    }

    if (idx == P_N)
    {
        reset_pendulum();
    }
    else if (idx == P_SUSP)
    {
        y[2 * bob_count()] = 0.0;
        y[2 * bob_count() + 1] = 0.0;
        update_rods();
    }
}

void stop_input(const char msg[]) {
    mode = MODE_NORMAL;
    input_text.clear();
    error_text.clear();
    if (msg[0] != '\0') {
        show_message(msg);
    }
}

static void move_bound(double delta) {
    double v = p[P_BOUND] + delta;
    if (v >= info[P_BOUND].min && v <= info[P_BOUND].max) {
        p[P_BOUND] = v;
    }
}

static void handle_normal(int c) {
    if (c == '+' || c == '=') {
        move_bound(0.1);
        return;
    }
    if (c == '-' || c == '_') {
        move_bound(-0.1);
        return;
    }

    c = toupper(c);
    if (c == 'Q') {
        running = false;
    }
    else if (c == 'P') {
        paused = !paused;
    }
    else if (c == 'R') {
        reset_pendulum();
        show_message("Углы сброшены.");
    }
    else {
        for (int n = 0; n < PARAM_COUNT; n++) {
            if (c == info[n].key) {
                selected = n;
                mode = MODE_INPUT;
                input_text.clear();
                error_text.clear();
                message_frames = 0;
                break;
            }
        }
    }
}

static void check_input() {
    if (input_text.find_first_of("0123456789") == string::npos) {
        error_text = "Введите число, например 12.5";
        return;
    }
    double val = atof(input_text.c_str());
    if (val < info[selected].min || val > info[selected].max) {
        ostringstream msg;
        msg << "Вне диапазона: нужно от " << info[selected].min
            << " до " << info[selected].max;
        error_text = msg.str();
        return;
    }
    if (selected == P_N || selected == P_SUSP) {
        val = round_to_int(val);
    }
    if (selected == P_RHO_E1 && val > p[P_RHO_E2]) {
        ostringstream msg;
        msg << "Не больше плотности среды 2: " << p[P_RHO_E2];
        error_text = msg.str();
        return;
    }
    if (selected == P_RHO_E2 && val < p[P_RHO_E1]) {
        ostringstream msg;
        msg << "Не меньше плотности среды 1: " << p[P_RHO_E1];
        error_text = msg.str();
        return;
    }
    new_value = val;
    error_text.clear();
    mode = MODE_CONFIRM;
}

static void handle_input(int c) {
    if (c == 27) {
        stop_input("Отменено.");
    }
    else if (c == 8 || c == 127) {
        if (!input_text.empty()) {
            input_text.pop_back();
        }
        error_text.clear();
    }
    else if (c == 13 || c == 10) {
        check_input();
    }
    else if (string("0123456789.,-+eE").find((char)c) != string::npos && input_text.size() < 20) {
        input_text += (c == ',') ? '.' : (char)c;
        error_text.clear();
    }
}

static void handle_confirm(int c) {
    if (c == 13 || c == 10 || tolower(c) == 'y') {
        apply_parameter(selected, new_value);
        stop_input("Применено.");
    }
    else if (c == 27 || tolower(c) == 'n') {
        stop_input("Отменено.");
    }
}

void handle_key(int c) {
    if (c <= 0) {
        return;
    }
    if (c == 3) {
        running = false;
        return;
    }

    if (mode == MODE_NORMAL) {
        handle_normal(c);
    }
    else if (mode == MODE_INPUT) {
        handle_input(c);
    }
    else {
        handle_confirm(c);
    }
}

double get_time() {
    return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();
}

void sleep_ms(double ms) {
    this_thread::sleep_for(chrono::duration<double, milli>(ms));
}
