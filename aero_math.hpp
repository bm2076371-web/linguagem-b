#pragma once
#include <cmath>

struct Vec3 { double x, y, z; };
inline Vec3 vadd(Vec3 a, Vec3 b) { return {a.x+b.x, a.y+b.y, a.z+b.z}; }
inline Vec3 vsub(Vec3 a, Vec3 b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
inline Vec3 vmul(Vec3 a, double s) { return {a.x*s, a.y*s, a.z*s}; }
inline double vmag(Vec3 a) { return std::sqrt(a.x*a.x + a.y*a.y + a.z*a.z); }
inline double clamp_val(double v, double lo, double hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline double pid_step(double target, double current, double& last_err, double kp, double kd, double dt) {
    if (!(dt > 0.000001)) dt = 0.01;
    double err = target - current;
    if (last_err == 0.0) last_err = err;
    double deriv = (err - last_err) / dt;
    last_err = err;
    return clamp_val((err * kp) + (deriv * kd), -50.0, 50.0);
}

inline double fuel_burn(double mass, double dry_mass, double thrust, double isp, double dt) {
    if (mass <= dry_mass || thrust <= 0.0) return dry_mass;
    double m_dot = thrust / (isp * 9.80665);
    double next_m = mass - (m_dot * dt);
    return next_m < dry_mass ? dry_mass : next_m;
}

inline double kalman_step(double est, double& err_est, double meas, double err_meas, double q) {
    double gain = err_est / (err_est + err_meas);
    double curr = est + gain * (meas - est);
    err_est = (1.0 - gain) * err_est + std::fabs(est - curr) * q;
    return curr;
}

inline double air_density(double alt) {
    if (alt < 0.0) alt = 0.0;
    return 1.225 * std::exp(-alt / 8500.0);
}

inline double max_q(double alt, double vel) {
    return 0.5 * air_density(alt) * (vel * vel);
}

inline double delta_v(double isp, double mass, double dry_mass) {
    if (mass <= dry_mass || dry_mass <= 0.0) return 0.0;
    return isp * 9.80665 * std::log(mass / dry_mass);
}

inline double tvc_gimbal(double pid_cmd, double max_deg) {
    return clamp_val(pid_cmd, -max_deg, max_deg);
}
