#pragma once
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>

struct IMUData { double pitch, roll, yaw, accel_z; };
struct GPSData { double lat, lon, alt, speed; };
struct BaroLidarData { double baro_alt, lidar_dist, temp_c; };

class FlightBus {
private:
    int serial_fd = -1;
    bool sim_mode = true;

public:
    bool connect(const char* port, int baud = 115200) {
        serial_fd = ::open(port, O_RDWR | O_NOCTTY | O_NDELAY);
        if (serial_fd < 0) { sim_mode = true; return false; }
        struct termios tty{};
        tcgetattr(serial_fd, &tty);
        cfsetospeed(&tty, B115200);
        cfsetispeed(&tty, B115200);
        tty.c_cflag |= (CLOCAL | CREAD | CS8);
        tcsetattr(serial_fd, TCSANOW, &tty);
        sim_mode = false;
        return true;
    }

    IMUData read_imu(double t) {
        if (!sim_mode && serial_fd >= 0) {
            char buf[64]{};
            if (::read(serial_fd, buf, sizeof(buf) - 1) > 0) {
                IMUData d{};
                if (std::sscanf(buf, "IMU:%lf,%lf,%lf,%lf", &d.pitch, &d.roll, &d.yaw, &d.accel_z) == 4) return d;
            }
        }
        return {std::sin(t * 2.0) * 0.4, std::cos(t * 1.5) * 0.3, 0.0, 9.81};
    }

    BaroLidarData read_altimeters(double true_alt) {
        // Barometro tem leve ruido atmosferico; Laser LiDAR funciona abaixo de 150m com precisao milimetrica
        double baro = true_alt + std::sin(true_alt * 0.1) * 0.35;
        double lidar = (true_alt <= 150.0) ? (true_alt < 0.0 ? 0.0 : true_alt) : -1.0;
        double temp = 28.0 - (true_alt * 0.0065);
        return {baro, lidar, temp};
    }

    void send_actuator(int channel, double pwm_us) {
        if (!sim_mode && serial_fd >= 0) {
            char cmd[32];
            int len = std::snprintf(cmd, sizeof(cmd), "CH%d:%.1f\n", channel, pwm_us);
            ::write(serial_fd, cmd, len);
        }
    }

    ~FlightBus() { if (serial_fd >= 0) ::close(serial_fd); }
};
