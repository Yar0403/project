#ifndef PHYSICS_H
#define PHYSICS_H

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

extern Bob bob1;
extern Bob bob2;

extern double y[4];
extern double sim_time;

int round_to_int(double x);
double normalize_angle(double a);
double gravity_at(double h);
Bob make_bob(double h, double l0, double angle, double vol);
void update_rods();
void motion(double s[4], double d[4]);
void physics_step();
void reset_pendulum();

#endif
