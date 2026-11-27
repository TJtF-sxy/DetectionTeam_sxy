#include <fstream>
#include <memory>
#include <string>
#include <thread>
#include <csignal>
#include <pthread.h>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

class Monitor : public rclcpp::Node
{
public:
  Monitor() : Node("monitor"), file_("monitor_log.txt", std::ios::app)
  {
    RCLCPP_INFO(get_logger(), "[monitor] started, pid=%d", getpid());

    sub_ = create_subscription<std_msgs::msg::String>(
      "chatter", 10,
      [this](std_msgs::msg::String::SharedPtr msg) {
        file_ << msg->data << std::endl;
        RCLCPP_INFO(get_logger(), "[monitor] wrote: '%s'", msg->data.c_str());
      });
  }

  ~Monitor() override
  {
    if (file_.is_open()) {
      file_.close();
    }
  }

  void print_shutdown_log()
  {
    RCLCPP_INFO(get_logger(), "[monitor] shutting down gracefully");
  }

private:
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr sub_;
  std::ofstream file_;
};

int main(int argc, char * argv[])
{
  // 1. 先屏蔽 SIGINT/SIGTERM，确保 rclcpp 不会抢装默认处理器
  sigset_t mask;
  sigemptyset(&mask);
  sigaddset(&mask, SIGINT);
  sigaddset(&mask, SIGTERM);
  pthread_sigmask(SIG_BLOCK, &mask, nullptr);

  // 2. 用 None 选项初始化，rclcpp 不接管信号
  rclcpp::init(argc, argv, rclcpp::InitOptions(), rclcpp::SignalHandlerOptions::None);

  auto node = std::make_shared<Monitor>();
  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node);

  // 3. 专门线程 sigwait，收到信号后 cancel executor
  std::thread signal_thread([&executor, &mask]() {
    int sig = 0;
    sigwait(&mask, &sig);
    executor.cancel();
  });

  // 4. spin；executor.cancel() 会让它返回
  executor.spin();

  // 5. 先打印关闭日志，再销毁节点，最后 shutdown
  node->print_shutdown_log();

  executor.remove_node(node);
  node.reset();

  rclcpp::shutdown();
  signal_thread.join();
  return 0;
}