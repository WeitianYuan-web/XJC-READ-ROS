# XJC CAN Reader ROS Package

ROS Noetic功能包，用于读取XJC传感器的CAN数据。

## 功能说明

本功能包实现了从CAN总线读取XJC传感器的力/力矩数据，并发布为ROS话题。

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

# 检查CAN接口状态
ip link show can0
```

### 2. 运行节点

使用launch文件启动：

```bash
roslaunch xjc_can_reader xjc_can_reader.launch can_interface:=can0 publish_rate:=30.0
```

或者直接运行节点：

```bash
rosrun xjc_can_reader xjc_can_reader_node _can_interface:=can0 _publish_rate:=300.0
```

### 3. 查看数据

订阅话题查看数据：

```bash
# 查看力/力矩数据
rostopic echo /xjc_force_torque

# 查看话题信息
rostopic info /xjc_force_torque
```

## ROS话题

### 发布话题

- **话题名称**：`/xjc_force_torque`
- **消息类型**：`xjc_can_reader/ForceTorque`
- **消息内容**：
  - `header`: 标准ROS header（时间戳和坐标系）
  - `fx, fy, fz`: 力数据（单位：N）
  - `mx, my, mz`: 力矩数据（单位：N*m）

## 参数

- `can_interface` (string, default: "can0"): CAN接口名称
- `publish_rate` (double, default: 100.0): 发布频率（Hz）

## 依赖

- ROS Noetic
- Linux SocketCAN（内核支持）
- catkin构建系统

## 注意事项

1. 需要root权限或CAP_NET_RAW权限才能访问CAN接口
2. 确保CAN接口已正确配置并处于UP状态
3. 节点会自动过滤CAN ID为0x71的数据帧
4. 力数据和力矩数据可能分别到达，节点会保留最后有效值并合并发布

