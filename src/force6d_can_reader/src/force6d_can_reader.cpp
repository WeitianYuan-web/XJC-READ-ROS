#include "force6d_can_reader/force6d_can_reader.h"
#include <iostream>
#include <cerrno>
#include <fcntl.h>

namespace force6d_can_reader {

Force6dCANReader::Force6dCANReader(const std::string& can_interface) 
    : can_interface_(can_interface), socket_fd_(-1) {
}

Force6dCANReader::~Force6dCANReader() {
    close();
}

bool Force6dCANReader::initialize() {
    // Create socket
    socket_fd_ = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (socket_fd_ < 0) {
        std::cerr << "Error creating CAN socket: " << strerror(errno) << std::endl;
        return false;
    }
    
    // Get interface index
    struct ifreq ifr;
    strcpy(ifr.ifr_name, can_interface_.c_str());
    if (ioctl(socket_fd_, SIOCGIFINDEX, &ifr) < 0) {
        std::cerr << "Error getting CAN interface index: " << strerror(errno) << std::endl;
        close();
        return false;
    }
    
    // Bind socket to CAN interface
    struct sockaddr_can addr;
    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    
    if (bind(socket_fd_, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        std::cerr << "Error binding CAN socket: " << strerror(errno) << std::endl;
        close();
        return false;
    }
    
    // Set CAN filter to only receive frames with ID 0x71
    struct can_filter filter;
    filter.can_id = FORCE6D_CAN_ID;
    filter.can_mask = CAN_SFF_MASK;  // Standard frame format mask
    
    if (setsockopt(socket_fd_, SOL_CAN_RAW, CAN_RAW_FILTER, &filter, sizeof(filter)) < 0) {
        std::cerr << "Error setting CAN filter: " << strerror(errno) << std::endl;
        close();
        return false;
    }
    
    // Set socket to non-blocking mode
    int flags = fcntl(socket_fd_, F_GETFL, 0);
    if (flags < 0) {
        std::cerr << "Error getting socket flags: " << strerror(errno) << std::endl;
        close();
        return false;
    }
    if (fcntl(socket_fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
        std::cerr << "Error setting socket to non-blocking: " << strerror(errno) << std::endl;
        close();
        return false;
    }
    
    std::cout << "CAN interface " << can_interface_ << " initialized successfully" << std::endl;
    return true;
}

int16_t Force6dCANReader::parseInt16LittleEndian(const uint8_t* data, int offset) {
    return static_cast<int16_t>(data[offset] | (data[offset + 1] << 8));
}

void Force6dCANReader::parseForceFrame(const uint8_t* data, ForceTorqueData& result) {
    // Data format: [0x01, Fx低字节, Fx高字节, Fy低字节, Fy高字节, Fz低字节, Fz高字节]
    result.fx = parseInt16LittleEndian(data, 1) / 100.0;
    result.fy = parseInt16LittleEndian(data, 3) / 100.0;
    result.fz = parseInt16LittleEndian(data, 5) / 100.0;
    result.force_valid = true;
}

void Force6dCANReader::parseTorqueFrame(const uint8_t* data, ForceTorqueData& result) {
    // Data format: [0x02, Mx低字节, Mx高字节, My低字节, My高字节, Mz低字节, Mz高字节]
    result.mx = parseInt16LittleEndian(data, 1) / 100.0;
    result.my = parseInt16LittleEndian(data, 3) / 100.0;
    result.mz = parseInt16LittleEndian(data, 5) / 100.0;
    result.torque_valid = true;
}

bool Force6dCANReader::readCANFrame(ForceTorqueData& data) {
    if (socket_fd_ < 0) {
        return false;
    }
    
    struct can_frame frame;
    ssize_t nbytes = read(socket_fd_, &frame, sizeof(struct can_frame));
    
    if (nbytes < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            std::cerr << "Error reading CAN frame: " << strerror(errno) << std::endl;
        }
        return false;
    }
    
    if (nbytes < sizeof(struct can_frame)) {
        std::cerr << "Incomplete CAN frame received" << std::endl;
        return false;
    }
    
    // Check CAN ID
    if ((frame.can_id & CAN_SFF_MASK) != FORCE6D_CAN_ID) {
        return false;
    }
    
    // Check data length
    if (frame.can_dlc != 7) {
        std::cerr << "Unexpected data length: " << static_cast<int>(frame.can_dlc) << std::endl;
        return false;
    }
    
    // Parse based on frame header
    uint8_t frame_header = frame.data[0];
    if (frame_header == FORCE_FRAME_HEADER) {
        parseForceFrame(frame.data, data);
        return true;
    } else if (frame_header == TORQUE_FRAME_HEADER) {
        parseTorqueFrame(frame.data, data);
        return true;
    } else {
        std::cerr << "Unknown frame header: 0x" << std::hex << static_cast<int>(frame_header) << std::dec << std::endl;
        return false;
    }
}

void Force6dCANReader::close() {
    if (socket_fd_ >= 0) {
        ::close(socket_fd_);
        socket_fd_ = -1;
    }
}

} // namespace force6d_can_reader

