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

static double ball_radius(double vol)
{
    return pow(3.0 * vol / (4.0 * PI), 1.0 / 3.0);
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
    double delta = b.height - bound_abs_h;
    double r = ball_radius(vol);

    b.medium = 2;
    if (delta >= 0.0)
    {
        b.medium = 1;
    }

    b.sub = 0.0;
    if (delta <= -r)
    {
        b.sub = 1.0;
    }
    else if (delta < r)
    {
        double t = r - delta;
        b.sub = t * t * (3.0 * r - t) / (4.0 * r * r * r);
    }

    double mu_sum = p[P_DRAG1] + p[P_DRAG2];
    double share = 0.0;
    if (mu_sum > 0.0)
    {
        share = p[P_DRAG1] / mu_sum;
    }
    double depth = -delta;
    if (depth < 0.0)
    {
        depth = 0.0;
    }
    double wind1 = p[P_WIND];
    double wind2 = p[P_WIND] * share * exp(-depth / WIND_DEPTH);

    double up = 1.0 - b.sub;
    b.rho_env = up * p[P_RHO_E1] + b.sub * p[P_RHO_E2];
    b.mu = up * p[P_DRAG1] + b.sub * p[P_DRAG2];
    if (b.rho_env > 0.0)
    {
        b.wind = (up * p[P_RHO_E1] * wind1 + b.sub * p[P_RHO_E2] * wind2) / b.rho_env;
    }
    else
    {
        b.wind = up * wind1 + b.sub * wind2;
    }

    b.fa = b.rho_env * b.g * vol;
    return b;
}

void update_rods()
{
    bob1 = make_bob(p[P_HEIGHT], p[P_L1], y[0], p[P_VOL1]);
    bob2 = make_bob(bob1.height, p[P_L2], y[2], p[P_VOL2]);
}

static double drag_k(const Bob& b, double vol, double mass, double ux, double uy)
{
    double r = ball_radius(vol);
    double dia = 2.0 * r;
    double area = PI * r * r;
    double speed = sqrt(ux * ux + uy * uy);

    double k = 3.0 * PI * b.mu * dia;

    if (speed > 0.0 && b.rho_env > 0.0)
    {
        double cd = 0.4;
        if (b.mu > 0.0)
        {
            double re = b.rho_env * speed * dia / b.mu;
            cd += 6.0 / (1.0 + sqrt(re));
        }
        k += 0.5 * b.rho_env * area * speed * cd;
    }

    double k_max = 0.5 * mass / DT;
    if (k > k_max)
    {
        k = k_max;
    }
    return k;
}

void motion(double s[4], double d[4])
{
    double a1 = s[0];
    double w1 = s[1];
    double a2 = s[2];
    double w2 = s[3];

    Bob b1 = make_bob(p[P_HEIGHT], p[P_L1], a1, p[P_VOL1]);
    Bob b2 = make_bob(b1.height, p[P_L2], a2, p[P_VOL2]);

    double me1 = p[P_M1] + 0.5 * b1.rho_env * p[P_VOL1];
    double me2 = p[P_M2] + 0.5 * b2.rho_env * p[P_VOL2];
    double L1 = b1.len;
    double L2 = b2.len;
    double sd = sin(a1 - a2);
    double cd = cos(a1 - a2);

    double G1 = p[P_M1] * b1.g - b1.fa;
    double G2 = p[P_M2] * b2.g - b2.fa;

    double v1x = L1 * w1 * cos(a1);
    double v1y = L1 * w1 * sin(a1);
    double v2x = v1x + L2 * w2 * cos(a2);
    double v2y = v1y + L2 * w2 * sin(a2);

    double k1 = drag_k(b1, p[P_VOL1], me1, v1x - b1.wind, v1y);
    double k2 = drag_k(b2, p[P_VOL2], me2, v2x - b2.wind, v2y);

    double F1x = -k1 * (v1x - b1.wind);
    double F1y = -k1 * v1y;
    double F2x = -k2 * (v2x - b2.wind);
    double F2y = -k2 * v2y;

    double M11 = (me1 + me2) * L1 * L1;
    double M12 = me2 * L1 * L2 * cd;
    double M22 = me2 * L2 * L2;

    double r1 = -me2 * L1 * L2 * w2 * w2 * sd
        - (G1 + G2) * L1 * sin(a1)
        + (F1x + F2x) * L1 * cos(a1)
        + (F1y + F2y) * L1 * sin(a1);

    double r2 = me2 * L1 * L2 * w1 * w1 * sd
        - G2 * L2 * sin(a2)
        + F2x * L2 * cos(a2)
        + F2y * L2 * sin(a2);

    double det = M11 * M22 - M12 * M12;
    d[0] = w1;
    d[1] = (r1 * M22 - r2 * M12) / det;
    d[2] = w2;
    d[3] = (M11 * r2 - M12 * r1) / det;
}

static void rk4_step(double h)
{
    double k1[4], k2[4], k3[4], k4[4], t[4];

    motion(y, k1);
    for (int i = 0; i < 4; i++)
    {
        t[i] = y[i] + 0.5 * h * k1[i];
    }
    motion(t, k2);
    for (int i = 0; i < 4; i++)
    {
        t[i] = y[i] + 0.5 * h * k2[i];
    }
    motion(t, k3);
    for (int i = 0; i < 4; i++)
    {
        t[i] = y[i] + h * k3[i];
    }
    motion(t, k4);

    for (int i = 0; i < 4; i++)
    {
        y[i] = y[i] + h / 6.0 * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }
}

void physics_step()
{
    double w = fabs(y[1]);
    if (fabs(y[3]) > w)
    {
        w = fabs(y[3]);
    }

    int n = 1 + (int)(w * DT / 0.05);
    if (n > 50)
    {
        n = 50;
    }

    for (int i = 0; i < n; i++)
    {
        rk4_step(DT / n);
    }

    if (!isfinite(y[0] + y[1] + y[2] + y[3]) || fabs(y[1]) > 1e5 || fabs(y[3]) > 1e5)
    {
        reset_pendulum();
        return;
    }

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
