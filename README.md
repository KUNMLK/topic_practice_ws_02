# 系统状态监控项目

## 项目概述

这是一个基于ROS2的系统状态监控项目，用于实时采集和显示Linux系统的关键性能指标，包括CPU使用率、内存使用情况和网络数据传输统计。该项目使用C++开发，采用发布-订阅模式，包含三个主要功能包，提供了完整的状态数据采集、传输和可视化展示流程。

## 系统架构

项目采用标准的ROS2节点通信架构，包含以下三个核心功能包：

1. **status_interfaces**：定义了系统状态消息类型，为其他包提供数据结构支持
2. **status_publisher**：系统状态发布器，定期采集系统性能数据并发布到ROS2话题
3. **status_display**：基于Qt的图形界面应用，订阅并可视化展示系统状态数据

## 功能特点

- **实时监控**：每秒更新一次系统状态数据
- **多指标采集**：包括CPU使用率、内存使用率、内存总量、可用内存、网络发送/接收数据量
- **可视化展示**：使用进度条直观显示资源使用情况，根据使用程度动态改变颜色
- **线程安全**：使用Qt的信号槽机制和互斥锁确保多线程环境下的UI安全更新
- **跨线程通信**：ROS2节点运行在独立线程中，通过Qt的事件循环机制更新UI

## 环境要求

- **操作系统**：Linux (项目使用了Linux特定的系统调用)
- **ROS2**：Foxy Fitzroy或更高版本
- **Qt**：Qt5
- **编译工具**：支持C++14及以上的编译器 (GCC 9+ 或 Clang 10+)

## 安装与构建

1. 确保已安装ROS2和Qt5开发环境

2. 创建并初始化ROS2工作空间：
   ```bash
   mkdir -p ~/topic_practice_ws/src
   cd ~/topic_practice_ws
   ```

3. 克隆项目源码到src目录

4. 安装依赖：
   ```bash
   rosdep install -i --from-path src --rosdistro $ROS_DISTRO -y
   ```

5. 编译项目：
   ```bash
   colcon build --symlink-install
   ```

6. 激活工作空间：
   ```bash
   source install/setup.bash
   ```

## 使用方法

### 启动系统状态发布器

```bash
ros2 run status_publisher sys_status_publisher_node
```

### 启动系统状态显示器

```bash
ros2 run status_display sys_status_display
```

## 消息定义

项目使用以下消息类型进行数据传输：

```
builtin_interfaces/Time stamp  # 记录时间戳
string host_name               # 系统名称
float32 cpu_percent            # CPU使用率
float32 memory_percent         # 内存使用率
float32 memory_total           # 内存总量
float32 memory_available       # 剩余有效内存
float64 net_sent               # 网络发送数据总量
float64 net_recv               # 网络接收数据总量
```

## 项目结构

```
topic_practice_ws/
├── src/
│   ├── status_interfaces/           # 消息定义包
│   │   ├── msg/
│   │   │   └── SystemStatus.msg     # 系统状态消息定义
│   │   ├── CMakeLists.txt
│   │   └── package.xml
│   ├── status_publisher/            # 状态发布器包
│   │   ├── src/
│   │   │   └── sys_status_publisher.cpp  # 发布器实现
│   │   ├── CMakeLists.txt
│   │   └── package.xml
│   ├── status_display/              # 状态显示器包
│   │   ├── src/
│   │   │   └── sys_status_display.cpp    # 显示器实现
│   │   ├── CMakeLists.txt
│   │   └── package.xml
├── build/        # 构建输出目录
├── install/      # 安装目录
└── log/          # 日志目录
```

## 功能说明

### 状态发布器 (status_publisher)

- 定期读取Linux系统文件（如/proc/stat、/proc/meminfo、/proc/net/dev）获取系统状态
- 计算CPU使用率、内存使用率等关键指标
- 以每秒一次的频率发布到"sys_status"话题

### 状态显示器 (status_display)

- 订阅"sys_status"话题接收系统状态数据
- 使用Qt创建图形界面，包括以下显示区域：
  - 系统信息：显示主机名和当前时间
  - 资源使用情况：使用彩色进度条显示CPU和内存使用率
  - 网络信息：显示网络发送和接收的数据量
- 支持动态颜色变化：根据资源使用情况（低、中、高）显示不同颜色

## 注意事项

1. 系统状态发布器使用了Linux特有的系统调用和文件接口，需要在Linux环境下运行
2. 内存使用率计算使用了系统近似值，可能与实际系统监控工具显示略有差异
3. 网络统计包含所有非回环网络接口的数据总和

## 许可证

本项目采用Apache-2.0许可证。详情请参阅LICENSE文件。

## 作者

- mzebra (mzebra@foxmail.com)
- kunmlk (kunmlk@todo.todo)