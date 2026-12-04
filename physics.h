#ifndef PHYSICS_H
#define PHYSICS_H

const int NMAX = 10;

struct Bob {
    double len;
    double temp;
    double height;
    double g;
    double mu;
    double rho_env;
    double fa;
    double wind;
    double sub;
    int medium;
};

extern Bob bobs[NMAX];

extern double y[2 * NMAX + 2];
extern double sim_time;

int round_to_int(double x);
double normalize_angle(double a);
double gravity_at(double h);
int bob_count();
bool is_elastic();
double support_z();
double max_deflection();
Bob make_bob(double h, double l0, double angle, double vol);
void update_rods();
void motion(double s[], double d[]);
void physics_step();
void reset_pendulum();

#endif
