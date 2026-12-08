#pragma once

#include <string>
#include <vector>

// All values use SI units: meters, seconds, m/s, m/s^2, degrees for angles.
// Ideal projectile motion: no air resistance, constant gravity.

namespace physics {

struct ProjectileInput {
    double v0 = 0.0;         // initial speed (m/s)
    double angleDeg = 0.0;   // launch angle above horizontal (degrees, negative = downward)
    double h0 = 0.0;         // initial height above the landing level (m)
    double g = 9.80;         // gravitational acceleration (m/s^2)
};

struct ProjectileResult {
    double vx = 0.0;             // horizontal velocity component (m/s), constant
    double vy0 = 0.0;            // initial vertical velocity component (m/s)
    double timeOfFlight = 0.0;   // time until the projectile reaches y = 0 (s)
    double timeToMaxHeight = 0.0;// time at which the highest point is reached (s)
    double maxHeight = 0.0;      // highest point above y = 0 (m)
    double range = 0.0;          // horizontal distance traveled (m)
    double landingX = 0.0;       // x position at landing (m)
    double landingY = 0.0;       // y position at landing (m), always 0
    double finalVx = 0.0;        // horizontal velocity at landing (m/s)
    double finalVy = 0.0;        // vertical velocity at landing (m/s), negative = downward
    double finalSpeed = 0.0;     // speed at landing (m/s)
    double finalAngleDeg = 0.0;  // angle below the horizontal at landing (degrees)
};

struct TrajectoryPoint {
    double t;
    double x;
    double y;
};

// Returns true if the input is valid. Otherwise returns false and fills `error`.
bool validate(const ProjectileInput& in, std::string& error);

// A validation message tied to one input field ("v0", "angle", "h0" or "g").
struct FieldError {
    std::string field;
    std::string message;
};

// Checks every input and returns one message per invalid field (empty = valid).
std::vector<FieldError> validateFields(const ProjectileInput& in);

// Solves the projectile motion equations. Call validate() first.
ProjectileResult calculate(const ProjectileInput& in);

// Returns `numPoints` evenly spaced points from launch to landing (inclusive).
std::vector<TrajectoryPoint> generateTrajectory(const ProjectileInput& in,
                                                const ProjectileResult& res,
                                                int numPoints = 100);

}  // namespace physics