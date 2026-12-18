with open("bpp2_gen.hpp", "r") as f:
    code = f.read()

old_pid = """inline double pid_step(double target, double current, double& last_err, double kp, double kd, double dt) {
    double err = target - current;
    double deriv = (err - last_err) / dt;
    last_err = err;
    return (err * kp) + (deriv * kd);
}"""

new_pid = """inline double pid_step(double target, double current, double& last_err, double kp, double kd, double dt) {
    if (dt <= 0.000001) dt = 0.000001;
    double err = target - current;
    if (last_err == 0.0) last_err = err;
    double deriv = (err - last_err) / dt;
    last_err = err;
    return clamp_val((err * kp) + (deriv * kd), -50.0, 50.0);
}"""

with open("bpp2_gen.hpp", "w") as f:
    f.write(code.replace(old_pid, new_pid))
