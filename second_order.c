#include <math.h>
#include "second_order.h"

#define PI 3.14159265358979323846
#define CRITICAL_BAND 1e-6
#define MAX_PERIODS 8.0

double second_order_step(double zeta, double wn, double t) {
    if (fabs(zeta - 1) < CRITICAL_BAND) return 1 - exp(-wn * t) * (1 + wn * t);

    if (zeta < 1) {
        double root = sqrt(1 - zeta * zeta);
        double wd = wn * root;
        return 1 - exp(-zeta * wn * t) * (cos(wd * t) + zeta / root * sin(wd * t));
    }

    double root = sqrt(zeta * zeta - 1);
    double slow = -wn / (zeta + root);
    double fast = -wn * (zeta + root);
    return 1 + (fast * exp(slow * t) - slow * exp(fast * t)) / (slow - fast);
}

double second_order_release(double zeta, double wn, double t) {
    return 1 - second_order_step(zeta, wn, t);
}

double second_order_settling(double zeta, double wn) {
    if (zeta <= 1) return 4.0 / (zeta * wn);
    return 4.0 * (zeta + sqrt(zeta * zeta - 1)) / wn;
}

double second_order_window(double zeta, double wn) {
    double longest = MAX_PERIODS * 2 * PI / wn;
    if (zeta <= 0) return longest;
    double window = 1.25 * second_order_settling(zeta, wn);
    return (zeta < 1 && window > longest) ? longest : window;
}
