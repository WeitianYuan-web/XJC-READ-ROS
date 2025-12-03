#include <ros/ros.h>
#include "xjc_can_reader/xjc_can_reader.h"
#include "xjc_can_reader/ForceTorque.h"
#include <std_msgs/Header.h>

int main(int argc, char** argv) {
    ros::init(argc, argv, "xjc_can_reader_node");
    ros::NodeHandle nh;
    ros::NodeHandle private_nh("~");
    
    // Get parameters
    std::string can_interface = private_nh.param<std::string>("can_interface", "can0");
    double publish_rate = private_nh.param<double>("publish_rate", 100.0);  // Hz
    
    // Initialize CAN reader
    xjc_can_reader::XJCCANReader can_reader(can_interface);
    if (!can_reader.initialize()) {
        ROS_ERROR("Failed to initialize CAN interface: %s", can_interface.c_str());
        return -1;
    }
    
    // Create publisher
    ros::Publisher force_torque_pub = nh.advertise<xjc_can_reader::ForceTorque>("xjc_force_torque", 10);
    
    // Initialize data structure
    xjc_can_reader::ForceTorqueData last_valid_data;
    
    ros::Rate rate(publish_rate);
    ROS_INFO("XJC CAN Reader node started. Reading from %s at %.1f Hz", 
             can_interface.c_str(), publish_rate);
    
    while (ros::ok()) {
        // Try to read CAN frame
        xjc_can_reader::ForceTorqueData new_data;
        if (can_reader.readCANFrame(new_data)) {
            // Update last valid data
            if (new_data.force_valid) {
                last_valid_data.fx = new_data.fx;
                last_valid_data.fy = new_data.fy;
                last_valid_data.fz = new_data.fz;
                last_valid_data.force_valid = true;
            }
            if (new_data.torque_valid) {
                last_valid_data.mx = new_data.mx;
                last_valid_data.my = new_data.my;
                last_valid_data.mz = new_data.mz;
                last_valid_data.torque_valid = true;
            }
        }
        
        // Publish current data (use last valid values)
        if (last_valid_data.force_valid || last_valid_data.torque_valid) {
            xjc_can_reader::ForceTorque msg;
            msg.header.stamp = ros::Time::now();
            msg.header.frame_id = "xjc_sensor";
            
            msg.fx = last_valid_data.fx;
            msg.fy = last_valid_data.fy;
            msg.fz = last_valid_data.fz;
            msg.mx = last_valid_data.mx;
            msg.my = last_valid_data.my;
            msg.mz = last_valid_data.mz;
            
            force_torque_pub.publish(msg);
        }
        
        ros::spinOnce();
        rate.sleep();
    }
    
    can_reader.close();
    return 0;
}

