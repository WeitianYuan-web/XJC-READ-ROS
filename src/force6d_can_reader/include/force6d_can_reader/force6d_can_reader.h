#ifndef FORCE6D_CAN_READER_H
#define FORCE6D_CAN_READER_H

#include <string>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <unistd.h>
#include <cstring>
#include <cstdint>

namespace force6d_can_reader {

struct ForceTorqueData {
    double fx, fy, fz;  // Force (N)
    double mx, my, mz;  // Torque (N*m)
    bool force_valid;
    bool torque_valid;
    
    ForceTorqueData() : fx(0), fy(0), fz(0), mx(0), my(0), mz(0), 
                        force_valid(false), torque_valid(false) {}
};

class Force6dCANReader {
public:
    Force6dCANReader(const std::string& can_interface = "can0");
    ~Force6dCANReader();
    
    bool initialize();
    bool readCANFrame(ForceTorqueData& data);
    void close();
    
private:
    std::string can_interface_;
    int socket_fd_;
    static const uint32_t FORCE6D_CAN_ID = 0x71;  // force6d CAN ID
    static const uint8_t FORCE_FRAME_HEADER = 0x01;
    static const uint8_t TORQUE_FRAME_HEADER = 0x02;
    
    int16_t parseInt16LittleEndian(const uint8_t* data, int offset);
    void parseForceFrame(const uint8_t* data, ForceTorqueData& result);
    void parseTorqueFrame(const uint8_t* data, ForceTorqueData& result);
};

} // namespace force6d_can_reader

#endif // FORCE6D_CAN_READER_H

