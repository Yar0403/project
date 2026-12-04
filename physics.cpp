#include <cmath>
#include <algorithm>

#include "params.h"
#include "physics.h"

using namespace std;

const double WIND_DEPTH = 1.0;
const double SUSP_ZETA = 0.01;

Bob bobs[NMAX];

double y[2 * NMAX + 2];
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

static double bob_mass(int i)
{
    return (i == 0) ? p[P_M1] : p[P_M2];
}

static double bob_len0(int i)
{
    return (i == 0) ? p[P_L1] : p[P_L2];
}

static double bob_vol(int i)
{
    return (i == 0) ? p[P_VOL1] : p[P_VOL2];
}

int bob_count()
{
    int n = round_to_int(p[P_N]);
    if (n < 1)
    {
        n = 1;
    }
    if (n > NMAX)
    {
        n = NMAX;
    }
    return n;
}

bool is_elastic()
{
    return p[P_SUSP] > 0.5;
}

double support_z()
{
    if (!is_elastic())
    {
        return 0.0;
    }
    return y[2 * bob_count()];
}

double max_deflection()
{
    if (!is_elastic())
    {
        return 0.0;
    }
    double mass_sum = 0.0;
    double total = 0.0;
    for (int i = 0; i < bob_count(); i++)
    {
        mass_sum += bob_mass(i);
        total += bob_len0(i);
    }
    double zmax = 3.0 * mass_sum * p[P_G] / p[P_SK];
    if (zmax > total)
    {
        zmax = total;
    }
    return zmax;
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
    int n = bob_count();
    double h = p[P_HEIGHT] + support_z();
    for (int i = 0; i < n; i++)
    {
        bobs[i] = make_bob(h, bob_len0(i), y[2 * i], bob_vol(i));
        h = bobs[i].height;
    }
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

static void solve_system(double A[][NMAX + 2], int m, double x[])
{
    for (int c = 0; c < m; c++)
    {
        int best = c;
        for (int r = c + 1; r < m; r++)
        {
            if (fabs(A[r][c]) > fabs(A[best][c]))
            {
                best = r;
            }
        }
        if (best != c)
        {
            for (int k = c; k <= m; k++)
            {
                swap(A[c][k], A[best][k]);
            }
        }
        for (int r = c + 1; r < m; r++)
        {
            double f = A[r][c] / A[c][c];
            for (int k = c; k <= m; k++)
            {
                A[r][k] -= f * A[c][k];
            }
        }
    }
    for (int r = m - 1; r >= 0; r--)
    {
        double sum = A[r][m];
        for (int k = r + 1; k < m; k++)
        {
            sum -= A[r][k] * x[k];
        }
        x[r] = sum / A[r][r];
    }
}

void motion(double s[], double d[])
{
    int n = bob_count();
    bool el = is_elastic();
    int m = n + (el ? 1 : 0);

    double z = 0.0;
    double zd = 0.0;
    if (el)
    {
        z = s[2 * n];
        zd = s[2 * n + 1];
    }

    Bob b[NMAX];
    double me[NMAX], L[NMAX], sn[NMAX], cs[NMAX], w[NMAX];
    double Px[NMAX], Py[NMAX];

    double h = p[P_HEIGHT] + z;
    double vx = 0.0;
    double vy = zd;
    double ax = 0.0;
    double ay = 0.0;
    double mass_sum = 0.0;

    for (int i = 0; i < n; i++)
    {
        double a = s[2 * i];
        w[i] = s[2 * i + 1];
        b[i] = make_bob(h, bob_len0(i), a, bob_vol(i));
        h = b[i].height;

        me[i] = bob_mass(i) + 0.5 * b[i].rho_env * bob_vol(i);
        L[i] = b[i].len;
        sn[i] = sin(a);
        cs[i] = cos(a);
        mass_sum += bob_mass(i);

        vx += L[i] * cs[i] * w[i];
        vy += L[i] * sn[i] * w[i];
        ax -= L[i] * sn[i] * w[i] * w[i];
        ay += L[i] * cs[i] * w[i] * w[i];

        double k = drag_k(b[i], bob_vol(i), me[i], vx - b[i].wind, vy);
        double Fx = -k * (vx - b[i].wind);
        double Fy = -k * vy - (bob_mass(i) * b[i].g - b[i].fa);

        Px[i] = Fx - me[i] * ax;
        Py[i] = Fy - me[i] * ay;
    }

    double Sx[NMAX], Sy[NMAX], Ms[NMAX];
    double sx = 0.0;
    double sy = 0.0;
    double sm = 0.0;
    for (int i = n - 1; i >= 0; i--)
    {
        sx += Px[i];
        sy += Py[i];
        sm += me[i];
        Sx[i] = sx;
        Sy[i] = sy;
        Ms[i] = sm;
    }

    double A[NMAX + 1][NMAX + 2];
    for (int j = 0; j < n; j++)
    {
        for (int k = 0; k < n; k++)
        {
            int top = (j > k) ? j : k;
            A[j][k] = Ms[top] * L[j] * L[k] * (cs[j] * cs[k] + sn[j] * sn[k]);
        }
        A[j][m] = L[j] * (cs[j] * Sx[j] + sn[j] * Sy[j]);
    }

    if (el)
    {
        double m0 = p[P_SM];
        double ks = p[P_SK];
        double cdamp = 2.0 * SUSP_ZETA * sqrt(ks * (m0 + Ms[0]));
        double g_s = gravity_at(p[P_HEIGHT] + z);
        double fs = -m0 * g_s + (m0 + mass_sum) * p[P_G] - ks * z - cdamp * zd;

        for (int j = 0; j < n; j++)
        {
            A[j][n] = Ms[j] * L[j] * sn[j];
            A[n][j] = A[j][n];
        }
        A[n][n] = m0 + Ms[0];
        A[n][m] = Sy[0] + fs;
    }

    double x[NMAX + 1];
    solve_system(A, m, x);

    for (int i = 0; i < n; i++)
    {
        d[2 * i] = w[i];
        d[2 * i + 1] = x[i];
    }
    d[2 * n] = 0.0;
    d[2 * n + 1] = 0.0;
    if (el)
    {
        d[2 * n] = zd;
        d[2 * n + 1] = x[n];
    }
}

static void rk4_step(double h)
{
    int sz = 2 * bob_count() + 2;
    double k1[2 * NMAX + 2], k2[2 * NMAX + 2], k3[2 * NMAX + 2], k4[2 * NMAX + 2], t[2 * NMAX + 2];

    motion(y, k1);
    for (int i = 0; i < sz; i++)
    {
        t[i] = y[i] + 0.5 * h * k1[i];
    }
    motion(t, k2);
    for (int i = 0; i < sz; i++)
    {
        t[i] = y[i] + 0.5 * h * k2[i];
    }
    motion(t, k3);
    for (int i = 0; i < sz; i++)
    {
        t[i] = y[i] + h * k3[i];
    }
    motion(t, k4);

    for (int i = 0; i < sz; i++)
    {
        y[i] = y[i] + h / 6.0 * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }
}

void physics_step()
{
    int cnt = bob_count();
    int sz = 2 * cnt + 2;

    double w = 0.0;
    for (int i = 0; i < cnt; i++)
    {
        if (fabs(y[2 * i + 1]) > w)
        {
            w = fabs(y[2 * i + 1]);
        }
    }
    if (is_elastic())
    {
        double ws = sqrt(p[P_SK] / p[P_SM]);
        if (ws > w)
        {
            w = ws;
        }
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

    for (int i = 0; i < sz; i++)
    {
        if (!isfinite(y[i]) || (i % 2 == 1 && fabs(y[i]) > 1e5))
        {
            reset_pendulum();
            return;
        }
    }

    for (int i = 0; i < cnt; i++)
    {
        y[2 * i] = normalize_angle(y[2 * i]);
    }
    update_rods();
}

void reset_pendulum()
{
    for (int i = 0; i < 2 * NMAX + 2; i++)
    {
        y[i] = 0.0;
    }
    y[0] = 2.0944;
    for (int i = 1; i < NMAX; i++)
    {
        y[2 * i] = (i % 2 == 1) ? -0.1745 : 0.1745;
    }
    sim_time = 0.0;
    update_rods();
}
