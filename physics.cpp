#include <cmath>

#include "params.h"
#include "physics.h"

using namespace std;

const double WIND_DEPTH = 1.0;

Bob bob1;
Bob bob2;

double y[4];
double sim_time = 0.0;

int round_to_int(double x)
{
    if (x >= 0.0)
    {
        return (int)(x + 0.5);
    }
    else
    {
        return (int)(x - 0.5);
    }
}

double normalize_angle(double a)
{
    a = fmod(a, 2.0 * PI);
    if (a > PI)
    {
        a -= 2.0 * PI;
    }
    if (a < -PI)
    {
        a += 2.0 * PI;
    }
    return a;
}

double gravity_at(double h)
{
    double r = EARTH_RADIUS / (EARTH_RADIUS + h);
    return p[P_G] * r * r;
}

Bob make_bob(double h, double l0, double angle, double vol)
{
    Bob b;
    b.len = l0;
    b.temp = BASE_TEMP;
    b.height = h;

    for (int i = 0; i < 5; i++)
    {
        b.height = h - b.len * cos(angle);

        double h_m = b.height;
        if (h_m > 11000.0)
        {
            h_m = 11000.0;
        }

        double t = p[P_TEMP] - (p[P_GRAD] / 1000.0) * h_m;
        if (t < 1.0)
        {
            b.temp = 1.0;
        }
        else
        {
            b.temp = t;
        }

        b.len = l0 * (1.0 + p[P_EXPAND] * (b.temp - BASE_TEMP));
    }

    b.g = gravity_at(b.height);

    double bound_abs_h = p[P_HEIGHT] + p[P_BOUND];

    if (b.height >= bound_abs_h)
    {
        b.medium = 1;
        b.drag = p[P_DRAG1];
        b.rho_env = p[P_RHO_E1];
        b.wind = p[P_WIND];
    }
    else
    {
        b.medium = 2;
        b.drag = p[P_DRAG2];
        b.rho_env = p[P_RHO_E2];

        double drag_sum = p[P_DRAG1] + p[P_DRAG2];
        double share = 0.0;
        if (drag_sum > 0.0)
        {
            share = p[P_DRAG1] / drag_sum;
        }
        double depth = bound_abs_h - b.height;
        b.wind = p[P_WIND] * share * exp(-depth / WIND_DEPTH);
    }

    b.fa = b.rho_env * b.g * vol;
    return b;
}

void update_rods()
{
    bob1 = make_bob(p[P_HEIGHT], p[P_L1], y[0], p[P_VOL1]);
    bob2 = make_bob(bob1.height, p[P_L2], y[2], p[P_VOL2]);
}

void motion(double s[4], double d[4])
{
    double a1 = s[0];
    double w1 = s[1];
    double a2 = s[2];
    double w2 = s[3];

    Bob b1 = make_bob(p[P_HEIGHT], p[P_L1], a1, p[P_VOL1]);
    Bob b2 = make_bob(b1.height, p[P_L2], a2, p[P_VOL2]);

    double m1 = p[P_M1];
    double m2 = p[P_M2];
    double L1 = b1.len;
    double L2 = b2.len;
    double sd = sin(a1 - a2);
    double cd = cos(a1 - a2);

    double G1 = m1 * b1.g - b1.fa;
    double G2 = m2 * b2.g - b2.fa;

    double vx1 = L1 * w1 * cos(a1);
    double vx2 = vx1 + L2 * w2 * cos(a2);

    double S1 = 1.209 * pow(p[P_VOL1], 2.0 / 3.0);
    double S2 = 1.209 * pow(p[P_VOL2], 2.0 / 3.0);

    double Fw1 = 0.0;
    double Fw2 = 0.0;
    if (b1.wind != 0.0) {
        double u1 = b1.wind - vx1;
        Fw1 = b1.drag * b1.wind + 0.5 * 0.47 * b1.rho_env * S1 * u1 * fabs(u1);
    }
    if (b2.wind != 0.0) {
        double u2 = b2.wind - vx2;
        Fw2 = b2.drag * b2.wind + 0.5 * 0.47 * b2.rho_env * S2 * u2 * fabs(u2);
    }

    double M11 = (m1 + m2) * L1 * L1;
    double M12 = m2 * L1 * L2 * cd;
    double M22 = m2 * L2 * L2;

    double r1 = -m2 * L1 * L2 * w2 * w2 * sd
        - (G1 + G2) * L1 * sin(a1)
        - L1 * ((b1.drag + b2.drag) * L1 * w1 + b2.drag * L2 * w2 * cd)
        + (Fw1 + Fw2) * L1 * cos(a1);

    double r2 = m2 * L1 * L2 * w1 * w1 * sd
        - G2 * L2 * sin(a2)
        - b2.drag * L2 * (L1 * w1 * cd + L2 * w2)
        + Fw2 * L2 * cos(a2);

    double det = M11 * M22 - M12 * M12;
    d[0] = w1;
    d[1] = (r1 * M22 - r2 * M12) / det;
    d[2] = w2;
    d[3] = (M11 * r2 - M12 * r1) / det;
}

void physics_step()
{
    double d[4];
    motion(y, d);

    y[1] = y[1] + d[1] * DT;
    y[3] = y[3] + d[3] * DT;

    y[0] = y[0] + y[1] * DT;
    y[2] = y[2] + y[3] * DT;

    y[0] = normalize_angle(y[0]);
    y[2] = normalize_angle(y[2]);
    update_rods();
}

void reset_pendulum()
{
    y[0] = 2.0944;
    y[1] = 0.0;
    y[2] = -0.1745;
    y[3] = 0.0;
    sim_time = 0.0;
    update_rods();
}
