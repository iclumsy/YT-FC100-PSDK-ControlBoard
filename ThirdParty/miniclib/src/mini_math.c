#include "math.h"

double sqrt(double value)
{
    double estimate;
    unsigned int iteration;

    if (value <= 0.0) {
        return 0.0;
    }

    estimate = value > 1.0 ? value : 1.0;
    for (iteration = 0U; iteration < 12U; ++iteration) {
        estimate = 0.5 * (estimate + (value / estimate));
    }

    return estimate;
}
