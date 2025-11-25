#include <QApplication>
#include <QLabel>
#include <QString>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QProgressBar>
#include <QWidget>
#include <QDateTime>
#include <QFrame>
#include <QFont>
#include <QMutex>
#include <QMetaType>
#include <thread>
#include "rclcpp/rclcpp.hpp"
#include "status_interfaces/msg/system_status.hpp"

using SystemStatus = status_interfaces::msg::SystemStatus;

// 声明SystemStatus::SharedPtr为Qt元类型
Q_DECLARE_METATYPE(SystemStatus::SharedPtr);

// 自定义QObject类，用于信号槽机制，确保线程安全
class StatusUpdater : public QObject {
    Q_OBJECT
public:
    StatusUpdater(QObject *parent = nullptr) : QObject(parent) {}
    
public slots:
    void updateStatus(SystemStatus::SharedPtr msg) {
        emit statusUpdated(msg);
    }
    
    signals:
    void statusUpdated(SystemStatus::SharedPtr msg);
};

// 主窗口类
class MainWindow : public QWidget {
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr) : QWidget(parent) {
        setWindowTitle("系统状态监控");
        setMinimumSize(500, 400);
        
        // 设置主垂直布局
        main_layout_ = new QVBoxLayout(this);
        
        // 创建标题标签
        title_label_ = new QLabel("系统状态监控");
        QFont title_font = title_label_->font();
        title_font.setPointSize(16);
        title_font.setBold(true);
        title_label_->setFont(title_font);
        title_label_->setAlignment(Qt::AlignCenter);
        title_label_->setStyleSheet("color: #2c3e50; margin: 10px;");
        main_layout_->addWidget(title_label_);
        
        // 创建各个信息区域
        createInfoSection();
        createResourceSection();
        createNetworkSection();
        
        // 设置整体样式表
        setStyleSheet(
            "QWidget { background-color: #ecf0f1; }"
            "QLabel { color: #2c3e50; font-size: 12px; }"
            "QProgressBar { border: 1px solid #bdc3c7; border-radius: 5px; text-align: center; }"
            "QProgressBar::chunk { border-radius: 4px; }"
            "QFrame { background-color: white; border-radius: 8px; border: 1px solid #bdc3c7; }"
        );
    }
    
    ~MainWindow() override = default;
    
public slots:
    void updateUI(SystemStatus::SharedPtr msg) {
        // 使用互斥锁保护UI更新
        QMutexLocker locker(&mutex_);
        
        // 更新主机名和时间
        host_name_label_->setText(QString("主机名: %1").arg(QString::fromStdString(msg->host_name)));
        
        // 格式化时间显示
        QDateTime date_time = QDateTime::currentDateTime();
        time_label_->setText(QString("时间: %1").arg(date_time.toString("yyyy-MM-dd HH:mm:ss")));
        
        // 更新CPU信息
        cpu_percent_label_->setText(QString("%1%").arg(msg->cpu_percent));
        cpu_bar_->setValue(static_cast<int>(msg->cpu_percent));
        
        // 更新内存信息
        memory_percent_label_->setText(QString("%1%").arg(msg->memory_percent));
        memory_bar_->setValue(static_cast<int>(msg->memory_percent));
        memory_detail_label_->setText(
            QString("内存详情: 总大小 %1 MB, 可用 %2 MB").arg(msg->memory_total).arg(msg->memory_available));
        
        // 更新网络信息
        net_sent_label_->setText(QString("网络发送: %1 MB").arg(msg->net_sent, 0, 'f', 2));
        net_recv_label_->setText(QString("网络接收: %1 MB").arg(msg->net_recv, 0, 'f', 2));
        
        // 根据CPU使用率改变进度条颜色
        if (msg->cpu_percent > 80) {
            cpu_bar_->setStyleSheet("QProgressBar::chunk { background-color: #e74c3c; }");
        } else if (msg->cpu_percent > 50) {
            cpu_bar_->setStyleSheet("QProgressBar::chunk { background-color: #f39c12; }");
        } else {
            cpu_bar_->setStyleSheet("QProgressBar::chunk { background-color: #27ae60; }");
        }
        
        // 根据内存使用率改变进度条颜色
        if (msg->memory_percent > 80) {
            memory_bar_->setStyleSheet("QProgressBar::chunk { background-color: #e74c3c; }");
        } else if (msg->memory_percent > 50) {
            memory_bar_->setStyleSheet("QProgressBar::chunk { background-color: #f39c12; }");
        } else {
            memory_bar_->setStyleSheet("QProgressBar::chunk { background-color: #3498db; }");
        }
    }
    
private:
    void createInfoSection() {
        QFrame* info_frame = new QFrame();
        QVBoxLayout* info_layout = new QVBoxLayout(info_frame);
        
        host_name_label_ = new QLabel("主机名: ");
        time_label_ = new QLabel("时间: ");
        
        info_layout->addWidget(host_name_label_);
        info_layout->addWidget(time_label_);
        info_layout->setContentsMargins(20, 15, 20, 15);
        
        main_layout_->addWidget(info_frame);
        main_layout_->addSpacing(10);
    }
    
    void createResourceSection() {
        QFrame* resource_frame = new QFrame();
        QVBoxLayout* resource_layout = new QVBoxLayout(resource_frame);
        
        // CPU使用率
        QHBoxLayout* cpu_layout = new QHBoxLayout();
        cpu_label_ = new QLabel("CPU使用率: ");
        cpu_percent_label_ = new QLabel("0%");
        cpu_bar_ = new QProgressBar();
        cpu_bar_->setRange(0, 100);
        cpu_bar_->setValue(0);
        cpu_bar_->setStyleSheet("QProgressBar::chunk { background-color: #e74c3c; }");
        
        cpu_layout->addWidget(cpu_label_);
        cpu_layout->addWidget(cpu_percent_label_, 0, Qt::AlignRight);
        
        // 内存使用率
        QHBoxLayout* memory_layout = new QHBoxLayout();
        memory_label_ = new QLabel("内存使用率: ");
        memory_percent_label_ = new QLabel("0%");
        memory_bar_ = new QProgressBar();
        memory_bar_->setRange(0, 100);
        memory_bar_->setValue(0);
        memory_bar_->setStyleSheet("QProgressBar::chunk { background-color: #3498db; }");
        
        memory_layout->addWidget(memory_label_);
        memory_layout->addWidget(memory_percent_label_, 0, Qt::AlignRight);
        
        // 内存详情
        memory_detail_label_ = new QLabel("内存详情: 总大小 0 MB, 可用 0 MB");
        memory_detail_label_->setStyleSheet("color: #7f8c8d; font-size: 10px;");
        
        resource_layout->addLayout(cpu_layout);
        resource_layout->addWidget(cpu_bar_);
        resource_layout->addSpacing(10);
        resource_layout->addLayout(memory_layout);
        resource_layout->addWidget(memory_bar_);
        resource_layout->addWidget(memory_detail_label_);
        resource_layout->setContentsMargins(20, 15, 20, 15);
        
        main_layout_->addWidget(resource_frame);
        main_layout_->addSpacing(10);
    }
    
    void createNetworkSection() {
        QFrame* network_frame = new QFrame();
        QVBoxLayout* network_layout = new QVBoxLayout(network_frame);
        
        net_sent_label_ = new QLabel("网络发送: 0 MB");
        net_recv_label_ = new QLabel("网络接收: 0 MB");
        
        network_layout->addWidget(net_sent_label_);
        network_layout->addWidget(net_recv_label_);
        network_layout->setContentsMargins(20, 15, 20, 15);
        
        main_layout_->addWidget(network_frame);
        main_layout_->addStretch();
    }
    
    // UI组件
    QVBoxLayout* main_layout_;
    QLabel* title_label_;
    
    // 系统信息
    QLabel* host_name_label_;
    QLabel* time_label_;
    
    // 资源使用情况
    QLabel* cpu_label_;
    QLabel* cpu_percent_label_;
    QProgressBar* cpu_bar_;
    QLabel* memory_label_;
    QLabel* memory_percent_label_;
    QProgressBar* memory_bar_;
    QLabel* memory_detail_label_;
    
    // 网络信息
    QLabel* net_sent_label_;
    QLabel* net_recv_label_;
    
    // 互斥锁，确保线程安全
    QMutex mutex_;
};

// ROS节点类
class SysStatusNode : public rclcpp::Node {
public:
    SysStatusNode(StatusUpdater *updater) : Node("sys_status_display"), updater_(updater) {
        // 创建订阅
        subscription_ = this->create_subscription<SystemStatus>(
            "sys_status", 10, [this](const SystemStatus::SharedPtr msg) {
                // 复制消息以避免线程问题
                auto msg_copy = std::make_shared<SystemStatus>(*msg);
                // 在Qt事件循环中更新UI
                // 注意：使用正确的元类型名称并移除const限定符
                QMetaObject::invokeMethod(updater_, "updateStatus", Qt::QueuedConnection, 
                                         Q_ARG(SystemStatus::SharedPtr, msg_copy));
            });
    }
    
private:
    rclcpp::Subscription<SystemStatus>::SharedPtr subscription_;
    StatusUpdater *updater_;
};

// 实现StatusUpdater类的信号槽
#include "sys_status_display.moc"

int main(int argc, char *argv[]) {
    // 初始化Qt应用程序
    QApplication app(argc, argv);
    
    // 注册SystemStatus::SharedPtr类型
    qRegisterMetaType<SystemStatus::SharedPtr>("SystemStatus::SharedPtr");
    
    // 初始化rclcpp
    rclcpp::init(argc, argv);
    
    // 创建StatusUpdater对象，用于信号槽传递
    StatusUpdater updater;
    
    // 创建主窗口
    MainWindow mainWindow;
    
    // 连接信号和槽
    QObject::connect(&updater, &StatusUpdater::statusUpdated, 
                     &mainWindow, &MainWindow::updateUI);
    
    // 创建ROS节点
    auto node = std::make_shared<SysStatusNode>(&updater);
    
    // 创建一个线程来运行rclcpp的spin循环
    std::thread spinThread([node]() {
        rclcpp::spin(node);
    });
    
    // 显示主窗口
    mainWindow.show();
    
    // 初始化显示，使用空数据
    auto initialMsg = std::make_shared<SystemStatus>();
    // 设置初始值
    initialMsg->host_name = "localhost";
    initialMsg->cpu_percent = 0.0;
    initialMsg->memory_percent = 0.0;
    initialMsg->memory_total = 0;
    initialMsg->memory_available = 0;
    initialMsg->net_sent = 0.0;
    initialMsg->net_recv = 0.0;
    mainWindow.updateUI(initialMsg);
    
    // 运行Qt应用程序的事件循环
    int result = app.exec();
    
    // 停止rclcpp并等待线程结束
    rclcpp::shutdown();
    if (spinThread.joinable()) {
        spinThread.join();
    }
    
    return result;
}

