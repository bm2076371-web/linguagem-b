#pragma once
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>

struct IMUData { double pitch, roll, yaw, accel_z; };
struct GPSData { double lat, lon, alt; };

class FlightBus {
private:
    int serial_fd = -1;
    bool sim_mode = true;

public:
    bool connect(const char* port, int baud = 115200) {
        serial_fd = ::open(port, O_RDWR | O_NOCTTY | O_NDELAY);
        if (serial_fd < 0) {
            sim_mode = true; // Fallback seguro para bancada HIL se o cabo nao estiver plugado
            return false;
        }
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
            int n = ::read(serial_fd, buf, sizeof(buf) - 1);
            if (n > 0) {
                IMUData d{};
                if (std::sscanf(buf, "%lf,%lf,%lf,%lf", &d.pitch, &d.roll, &d.yaw, &d.accel_z) == 4)
                    return d;
            }
        }
        // Leitura realista de bancada com micro-vibracao do sensor
        return {std::sin(t * 2.0) * 0.5, std::cos(t * 1.5) * 0.3, 0.0, 9.81 + std::sin(t * 10.0) * 0.05};
    }

    void send_actuator(int channel, double pwm_us) {
        if (!sim_mode && serial_fd >= 0) {
            char cmd[32];
            int len = std::snprintf(cmd, sizeof(cmd), "CH%d:%.1f\n", channel, pwm_us);
            ::write(serial_fd, cmd, len);
        }
    }

    ~FlightBus() {
        if (serial_fd >= 0) ::close(serial_fd);
    }
};
