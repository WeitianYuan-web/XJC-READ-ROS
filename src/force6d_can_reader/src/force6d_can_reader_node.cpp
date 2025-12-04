#include <ros/ros.h>
#include "force6d_can_reader/force6d_can_reader.h"
#include "force6d_can_reader/ForceTorque.h"
#include <std_msgs/Header.h>
#include <vector>
#include <string>

struct SensorConfig {
    std::string can_interface;
    std::string topic_name;
    std::string frame_id;
    force6d_can_reader::Force6dCANReader* reader;
    force6d_can_reader::ForceTorqueData last_valid_data;
    ros::Publisher publisher;
    
    SensorConfig() : reader(nullptr) {}
    ~SensorConfig() {
        if (reader) {
            reader->close();
            delete reader;
        }
    }
};

int main(int argc, char** argv) {
    ros::init(argc, argv, "force6d_can_reader_node");
    ros::NodeHandle nh;
    ros::NodeHandle private_nh("~");
    
    // Get parameters
    double publish_rate = private_nh.param<double>("publish_rate", 100.0);  // Hz
    
    // Get sensor configurations
    std::vector<SensorConfig> sensors;
    
    // Check for single sensor mode (backward compatibility)
    std::string can_interface = private_nh.param<std::string>("can_interface", "");
    if (!can_interface.empty()) {
        // Single sensor mode
        SensorConfig sensor;
        sensor.can_interface = can_interface;
        sensor.topic_name = private_nh.param<std::string>("topic_name", "force6d_force_torque");
        sensor.frame_id = private_nh.param<std::string>("frame_id", "force6d_sensor");
        sensors.push_back(sensor);
    } else {
        // Multi-sensor mode
        int sensor_count = private_nh.param<int>("sensor_count", 2);
        for (int i = 1; i <= sensor_count; ++i) {
            std::string prefix = "sensor" + std::to_string(i);
            std::string can_if = private_nh.param<std::string>(prefix + "/can_interface", "");
            if (can_if.empty()) {
                ROS_WARN("Sensor %d CAN interface not specified, skipping", i);
                continue;
            }
            
            SensorConfig sensor;
            sensor.can_interface = can_if;
            sensor.topic_name = private_nh.param<std::string>(prefix + "/topic_name", 
                                                              "force6d_force_torque_" + std::to_string(i));
            sensor.frame_id = private_nh.param<std::string>(prefix + "/frame_id", 
                                                            "force6d_sensor_" + std::to_string(i));
            sensors.push_back(sensor);
        }
    }
    
    if (sensors.empty()) {
        ROS_ERROR("No sensors configured! Please specify can_interface or sensor configurations.");
        return -1;
    }
    
    // Initialize CAN readers and publishers
    for (size_t i = 0; i < sensors.size(); ++i) {
        sensors[i].reader = new force6d_can_reader::Force6dCANReader(sensors[i].can_interface);
        if (!sensors[i].reader->initialize()) {
            ROS_ERROR("Failed to initialize CAN interface: %s", sensors[i].can_interface.c_str());
            return -1;
        }
        
        sensors[i].publisher = nh.advertise<force6d_can_reader::ForceTorque>(sensors[i].topic_name, 10);
        ROS_INFO("Sensor %zu: CAN interface %s, topic: %s, frame_id: %s", 
                 i + 1, sensors[i].can_interface.c_str(), 
                 sensors[i].topic_name.c_str(), sensors[i].frame_id.c_str());
    }
    
    ros::Rate rate(publish_rate);
    ROS_INFO("force6d CAN Reader node started with %zu sensor(s) at %.1f Hz", 
             sensors.size(), publish_rate);
    
    while (ros::ok()) {
        // Read from all sensors
        for (size_t i = 0; i < sensors.size(); ++i) {
            force6d_can_reader::ForceTorqueData new_data;
            if (sensors[i].reader->readCANFrame(new_data)) {
                // Update last valid data
                if (new_data.force_valid) {
                    sensors[i].last_valid_data.fx = new_data.fx;
                    sensors[i].last_valid_data.fy = new_data.fy;
                    sensors[i].last_valid_data.fz = new_data.fz;
                    sensors[i].last_valid_data.force_valid = true;
                }
                if (new_data.torque_valid) {
                    sensors[i].last_valid_data.mx = new_data.mx;
                    sensors[i].last_valid_data.my = new_data.my;
                    sensors[i].last_valid_data.mz = new_data.mz;
                    sensors[i].last_valid_data.torque_valid = true;
                }
            }
            
            // Publish current data (use last valid values)
            if (sensors[i].last_valid_data.force_valid || sensors[i].last_valid_data.torque_valid) {
                force6d_can_reader::ForceTorque msg;
                msg.header.stamp = ros::Time::now();
                msg.header.frame_id = sensors[i].frame_id;
                
                msg.fx = sensors[i].last_valid_data.fx;
                msg.fy = sensors[i].last_valid_data.fy;
                msg.fz = sensors[i].last_valid_data.fz;
                msg.mx = sensors[i].last_valid_data.mx;
                msg.my = sensors[i].last_valid_data.my;
                msg.mz = sensors[i].last_valid_data.mz;
                
                sensors[i].publisher.publish(msg);
            }
        }
        
        ros::spinOnce();
        rate.sleep();
    }
    
    // Cleanup
    for (size_t i = 0; i < sensors.size(); ++i) {
        if (sensors[i].reader) {
            sensors[i].reader->close();
            delete sensors[i].reader;
            sensors[i].reader = nullptr;
        }
    }
    
    return 0;
}

