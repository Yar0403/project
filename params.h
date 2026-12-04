#ifndef PARAMS_H
#define PARAMS_H

const double PI = 3.14159265358979323846;
const double EARTH_RADIUS = 6371000.0;
const double BASE_TEMP = 293.15;
const double DT = 0.001;
const int    GRID_W = 59;
const int    GRID_H = 34;

const int P_TEMP = 0;
const int P_GRAD = 1;
const int P_G = 2;
const int P_HEIGHT = 3;
const int P_EXPAND = 4;
const int P_M1 = 5;
const int P_M2 = 6;
const int P_L1 = 7;
const int P_L2 = 8;
const int P_RHO_B1 = 9;
const int P_RHO_B2 = 10;
const int P_VOL1 = 11;
const int P_VOL2 = 12;
const int P_BOUND = 13;
const int P_DRAG1 = 14;
const int P_DRAG2 = 15;
const int P_RHO_E1 = 16;
const int P_RHO_E2 = 17;
const int P_WIND = 18;
const int P_SK = 19;
const int P_SM = 20;
const int P_SUSP = 21;
const int P_N = 22;
const int PARAM_COUNT = 23;
const int PARAM_SHOWN = 21;

struct ParamInfo {
    char key;
    char name[60];
    char unit[20];
    double min;
    double max;
};

extern ParamInfo info[PARAM_COUNT];
extern double p[PARAM_COUNT];

#endif
