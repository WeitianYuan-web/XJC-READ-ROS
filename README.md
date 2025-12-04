# force6d CAN Reader ROS Package

ROS Noetic功能包，用于读取force6d传感器的CAN数据。

## 功能说明

本功能包实现了从CAN总线读取force6d传感器的力/力矩数据，并发布为ROS话题。

### CAN数据格式

#### 力数据帧（帧头：0x01）
- **CAN ID**：0x71
- **数据长度**：7字节
- **数据格式**：`[0x01, Fx低字节, Fx高字节, Fy低字节, Fy高字节, Fz低字节, Fz高字节]`
- **数据说明**：力值乘以100后转换为int16（小端序）

#### 力矩数据帧（帧头：0x02）
- **CAN ID**：0x71
- **数据长度**：7字节
- **数据格式**：`[0x02, Mx低字节, Mx高字节, My低字节, My高字节, Mz低字节, Mz高字节]`
- **数据说明**：力矩值乘以100后转换为int16（小端序）

## 编译

```bash
cd ~/XJC-READ-ROS
catkin_make
source devel/setup.bash
```

**重要提示**：每次打开新的终端窗口运行ROS节点前，都需要执行 `source devel/setup.bash` 或将其添加到 `~/.bashrc` 中：

```bash
echo "source ~/XJC-READ-ROS/devel/setup.bash" >> ~/.bashrc
```

## 使用前准备

### 1. 配置CAN接口

确保CAN接口已正确配置并启动：

```bash
# 设置CAN接口（以can0为例，波特率1Mbps）
sudo ip link set can0 type can bitrate 1000000
sudo ip link set up can0
# 设置CAN接口（以can1为例，波特率1Mbps）
sudo ip link set can1 type can bitrate 1000000
sudo ip link set up can1

# 检查CAN接口状态
ip link show can0
```

### 2. 运行节点

#### 单传感器模式

使用launch文件启动：

```bash
roslaunch force6d_can_reader force6d_can_reader.launch can_interface:=can0 publish_rate:=30.0
```

或者直接运行节点：

```bash
rosrun force6d_can_reader force6d_can_reader_node _can_interface:=can0 _publish_rate:=30.0
```

#### 双传感器模式

使用专门的launch文件启动双传感器：

```bash
roslaunch force6d_can_reader force6d_dual_sensor.launch can_interface_1:=can0 can_interface_2:=can1 publish_rate:=30.0
```

或者使用通用launch文件（不指定can_interface参数）：

```bash
roslaunch force6d_can_reader force6d_can_reader.launch can_interface_1:=can0 can_interface_2:=can1 publish_rate:=30.0
```

或者直接运行节点：

```bash
rosrun force6d_can_reader force6d_can_reader_node \
  _sensor_count:=2 \
  _sensor1/can_interface:=can0 \
  _sensor1/topic_name:=force6d_force_torque_1 \
  _sensor1/frame_id:=force6d_sensor_1 \
  _sensor2/can_interface:=can1 \
  _sensor2/topic_name:=force6d_force_torque_2 \
  _sensor2/frame_id:=force6d_sensor_2 \
  _publish_rate:=30.0
```

### 3. 查看数据

订阅话题查看数据：

```bash
# 单传感器模式
rostopic echo /force6d_force_torque

# 双传感器模式
rostopic echo /force6d_force_torque_1
rostopic echo /force6d_force_torque_2

# 查看所有话题信息
rostopic list | grep force6d
rostopic info /force6d_force_torque_1
```

## ROS话题

### 发布话题

#### 单传感器模式
- **话题名称**：`/force6d_force_torque`（可配置）
- **消息类型**：`force6d_can_reader/ForceTorque`
- **消息内容**：
  - `header`: 标准ROS header（时间戳和坐标系）
  - `fx, fy, fz`: 力数据（单位：N）
  - `mx, my, mz`: 力矩数据（单位：N*m）

#### 双传感器模式
- **传感器1话题**：`/force6d_force_torque_1`（可配置）
- **传感器2话题**：`/force6d_force_torque_2`（可配置）
- **消息类型**：`force6d_can_reader/ForceTorque`
- 每个传感器独立发布数据，使用不同的frame_id区分

## 参数

### 单传感器模式参数
- `can_interface` (string): CAN接口名称（如 "can0"）
- `topic_name` (string, default: "force6d_force_torque"): 发布话题名称
- `frame_id` (string, default: "force6d_sensor"): 坐标系ID
- `publish_rate` (double, default: 100.0): 发布频率（Hz）

### 双传感器模式参数
- `sensor_count` (int, default: 2): 传感器数量
- `sensor1/can_interface` (string): 传感器1的CAN接口名称
- `sensor1/topic_name` (string, default: "force6d_force_torque_1"): 传感器1的话题名称
- `sensor1/frame_id` (string, default: "force6d_sensor_1"): 传感器1的坐标系ID
- `sensor2/can_interface` (string): 传感器2的CAN接口名称
- `sensor2/topic_name` (string, default: "force6d_force_torque_2"): 传感器2的话题名称
- `sensor2/frame_id` (string, default: "force6d_sensor_2"): 传感器2的坐标系ID
- `publish_rate` (double, default: 100.0): 发布频率（Hz）

## 依赖

- ROS Noetic
- Linux SocketCAN（内核支持）
- catkin构建系统

## 注意事项

1. 需要root权限或CAP_NET_RAW权限才能访问CAN接口
2. 确保所有CAN接口已正确配置并处于UP状态
3. 节点会自动过滤CAN ID为0x71的数据帧
4. 力数据和力矩数据可能分别到达，节点会保留最后有效值并合并发布
5. 双传感器模式下，每个传感器使用独立的CAN接口和话题，互不干扰
6. 支持同时运行多个传感器（通过sensor_count参数配置）

