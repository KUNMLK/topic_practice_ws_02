#include "rclcpp/rclcpp.hpp"
#include "status_interfaces/msg/system_status.hpp"

#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <chrono>
#include <thread>

// Linux 特定的头文件
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <unistd.h>
#include <pwd.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>

class SysStatusPub : public rclcpp::Node
{
public:
    SysStatusPub() : Node("sys_status_pub")
    {
        publisher_ = this->create_publisher<status_interfaces::msg::SystemStatus>("sys_status", 10);
        timer_ = this->create_wall_timer(
            std::chrono::seconds(1),
            std::bind(&SysStatusPub::timer_callback, this));

        // 初始化CPU使用率计算
        prev_cpu_total_ = 0;
        prev_cpu_idle_ = 0;
        get_cpu_times(prev_cpu_total_, prev_cpu_idle_);

        RCLCPP_INFO(this->get_logger(), "系统状态发布器已启动 (Linux 版本)");
    }

private:
    void timer_callback()
    {
        auto message = status_interfaces::msg::SystemStatus();

        // 设置时间戳
        message.stamp = this->now();

        // 获取主机名
        char hostname[256];
        if (gethostname(hostname, sizeof(hostname)) == 0) {
            message.host_name = std::string(hostname);
        } else {
            message.host_name = "unknown";
        }

        // 获取CPU使用率
        message.cpu_percent = get_cpu_usage();

        // 获取内存信息
        get_memory_info(message.memory_percent, message.memory_total, message.memory_available);

        // 获取网络统计信息 (获取所有网络接口的总收发字节数)
        get_network_stats(message.net_sent, message.net_recv);

        // 发布消息
        publisher_->publish(message);

        // 打印日志
        RCLCPP_INFO(this->get_logger(), "发布: 主机名=%s, CPU=%.1f%%, 内存=%.1f%%, 发送=%.2fMB, 接收=%.2fMB",
                   message.host_name.c_str(),
                   message.cpu_percent,
                   message.memory_percent,
                   message.net_sent,
                   message.net_recv);
    }

    // 获取CPU总时间和空闲时间
    void get_cpu_times(uint64_t& total_time, uint64_t& idle_time)
    {
        std::ifstream file("/proc/stat");
        std::string line;
        if (std::getline(file, line)) {
            std::istringstream ss(line);
            std::string cpu;
            ss >> cpu;
            if (cpu == "cpu") {
                std::vector<uint64_t> times;
                uint64_t time;
                while (ss >> time) {
                    times.push_back(time);
                }
                if (times.size() >= 4) {
                    total_time = 0;
                    for (uint64_t t : times) total_time += t;
                    idle_time = times[3]; // idle time is the 4th field
                }
            }
        }
    }

    // 计算CPU使用率
    float get_cpu_usage()
    {
        uint64_t cpu_total, cpu_idle;
        get_cpu_times(cpu_total, cpu_idle);

        uint64_t delta_total = cpu_total - prev_cpu_total_;
        uint64_t delta_idle = cpu_idle - prev_cpu_idle_;

        prev_cpu_total_ = cpu_total;
        prev_cpu_idle_ = cpu_idle;

        if (delta_total == 0) return 0.0f;

        return 100.0f - ((static_cast<float>(delta_idle) / delta_total) * 100.0f);
    }

    // 获取内存信息
    void get_memory_info(float& percent_used, float& total_gb, float& available_gb)
    {
        struct sysinfo info;
        if (sysinfo(&info) == 0) {
            // sysinfo 单位是 page
            // 转换为 MB
            float total = static_cast<float>(info.totalram * info.mem_unit) / (1024.0f * 1024.0f * 1024.0f);
            float free = static_cast<float>(info.freeram * info.mem_unit) / (1024.0f * 1024.0f * 1024.0f);
            float buffers = static_cast<float>(info.bufferram * info.mem_unit) / (1024.0f * 1024.0f * 1024.0f);

            // Linux 中 available 更接近实际可用内存
            // /proc/meminfo 中的 MemAvailable 更准确，但 sysinfo 没有直接提供
            // 这里用 free + buffers + cached 来近似
            // 为了简单起见，此示例直接使用 sysinfo 的 free
            // 注意：这只是一个近似值
            float available = free + buffers;

            percent_used = ((total - available) / total) * 100.0f;
            total_gb = total;
            available_gb = available;
        } else {
            percent_used = 0.0f;
            total_gb = 0.0f;
            available_gb = 0.0f;
        }
    }

    // 获取网络收发字节数 (MB)
    void get_network_stats(double& sent_mb, double& recv_mb)
    {
        sent_mb = 0.0;
        recv_mb = 0.0;

        std::ifstream netdev_file("/proc/net/dev");
        std::string line;

        // 跳过前两行
        std::getline(netdev_file, line);
        std::getline(netdev_file, line);

        while (std::getline(netdev_file, line)) {
            std::istringstream ss(line);
            std::string iface;
            uint64_t rx_bytes, tx_bytes;

            ss >> iface;
            // 过滤掉回环接口和不是以 : 结尾的（旧格式）
            if (iface == "lo:" || iface.find(':') == std::string::npos) {
                continue;
            }
            iface.pop_back(); // 去掉末尾的 ':'

            // 读取接收字节数
            ss >> rx_bytes;
            // 跳过其他接收统计项，直到发送字节数
            for (int i = 0; i < 7; ++i) {
                ss >> std::ws; // 忽略空白
                ss.ignore(std::numeric_limits<std::streamsize>::max(), ' ');
            }
            ss >> tx_bytes;

            recv_mb += static_cast<double>(rx_bytes) / (1024.0 * 1024.0);
            sent_mb += static_cast<double>(tx_bytes) / (1024.0 * 1024.0);
        }
    }


    rclcpp::Publisher<status_interfaces::msg::SystemStatus>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;

    // CPU 使用率计算相关
    uint64_t prev_cpu_total_;
    uint64_t prev_cpu_idle_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<SysStatusPub>());
    rclcpp::shutdown();
    return 0;
}

