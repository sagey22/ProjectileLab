#include "physics.h"

#include <cmath>

namespace physics {

namespace {
const double PI = 3.14159265358979323846;
const double MAX_SPEED = 10000.0;    // m/s
const double MAX_HEIGHT = 100000.0;  // m
const double MAX_GRAVITY = 1000.0;   // m/s^2

double toRadians(double deg) { return deg * PI / 180.0; }
double toDegrees(double rad) { return rad * 180.0 / PI; }
}  // namespace

std::vector<FieldError> validateFields(const ProjectileInput& in) {
    std::vector<FieldError> errors;

    const bool speedOk = std::isfinite(in.v0) && in.v0 >= 0.0 && in.v0 <= MAX_SPEED;
    const bool angleOk = std::isfinite(in.angleDeg) && in.angleDeg >= -90.0 && in.angleDeg <= 90.0;
    const bool heightOk = std::isfinite(in.h0) && in.h0 >= 0.0 && in.h0 <= MAX_HEIGHT;
    const bool gravityOk = std::isfinite(in.g) && in.g > 0.0 && in.g <= MAX_GRAVITY;

    if (!speedOk) errors.push_back({"v0", "Initial speed must be between 0 and 10000 m/s."});
    if (!angleOk) errors.push_back({"angle", "Launch angle must be between -90 and 90 degrees."});
    if (!heightOk) errors.push_back({"h0", "Initial height must be between 0 and 100000 m."});
    if (!gravityOk) errors.push_back({"g", "Gravity must be greater than 0 and at most 1000 m/s^2."});

    if (speedOk && heightOk && in.v0 == 0.0 && in.h0 == 0.0) {
        errors.push_back({"v0", "The projectile would not move: use a speed above 0 or a height above 0."});
    } else if (speedOk && angleOk && heightOk && in.v0 > 0.0 && in.h0 == 0.0 && in.angleDeg <= 0.0) {
        errors.push_back({"angle", "From ground level the angle must be above 0 degrees."});
    }
    return errors;
}

bool validate(const ProjectileInput& in, std::string& error) {
    std::vector<FieldError> errors = validateFields(in);
    if (errors.empty()) return true;
    error = errors.front().message;
    return false;
}

ProjectileResult calculate(const ProjectileInput& in) {
    ProjectileResult r;
    const double a = toRadians(in.angleDeg);

    r.vx = in.v0 * std::cos(a);
    r.vy0 = in.v0 * std::sin(a);

    // Landing: y(t) = h0 + vy0*t - (1/2) g t^2 = 0, take the positive root.
    const double discriminant = r.vy0 * r.vy0 + 2.0 * in.g * in.h0;
    r.timeOfFlight = (r.vy0 + std::sqrt(discriminant)) / in.g;

    // Highest point: the projectile only rises if vy0 > 0.
    if (r.vy0 > 0.0) {
        r.timeToMaxHeight = r.vy0 / in.g;
        r.maxHeight = in.h0 + (r.vy0 * r.vy0) / (2.0 * in.g);
    } else {
        r.timeToMaxHeight = 0.0;
        r.maxHeight = in.h0;
    }

    r.range = r.vx * r.timeOfFlight;
    r.landingX = r.range;
    r.landingY = 0.0;

    r.finalVx = r.vx;
    r.finalVy = r.vy0 - in.g * r.timeOfFlight;
    r.finalSpeed = std::sqrt(r.finalVx * r.finalVx + r.finalVy * r.finalVy);
    r.finalAngleDeg = toDegrees(std::atan2(std::fabs(r.finalVy), std::fabs(r.finalVx)));

    return r;
}

std::vector<TrajectoryPoint> generateTrajectory(const ProjectileInput& in,
                                                const ProjectileResult& res,
                                                int numPoints) {
    std::vector<TrajectoryPoint> points;
    if (numPoints < 2) numPoints = 2;
    points.reserve(numPoints);

    for (int i = 0; i < numPoints; ++i) {
        const double t = res.timeOfFlight * i / (numPoints - 1);
        double y = in.h0 + res.vy0 * t - 0.5 * in.g * t * t;
        if (i == numPoints - 1) y = 0.0;  // remove tiny rounding error at landing
        points.push_back({t, res.vx * t, y});
    }
    return points;
}

}  // namespace physics