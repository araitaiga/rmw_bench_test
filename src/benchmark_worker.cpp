#include <cstddef>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "rmw_bench_test/bench_common.hpp"
#include "std_msgs/msg/header.hpp"
#include "std_srvs/srv/trigger.hpp"

namespace rmw_bench_test
{
class BenchmarkWorker : public rclcpp::Node
{
public:
  explicit BenchmarkWorker(const rclcpp::NodeOptions & options = rclcpp::NodeOptions())
  : Node("benchmark_worker", options)
  {
    index_ = this->declare_parameter<int>("worker_index", 0);

    service_server_ = this->create_service<std_srvs::srv::Trigger>(
      service_name(static_cast<std::size_t>(index_)),
      [this](
        const std::shared_ptr<std_srvs::srv::Trigger::Request>,
        std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
        response->success = true;
        response->message = "worker " + std::to_string(index_) + " response";
      });

    RCLCPP_INFO(
      this->get_logger(), "BenchmarkWorker[%d] ready service=%s", index_,
      service_name(static_cast<std::size_t>(index_)).c_str());
  }

private:
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr service_server_;

  int index_{0};
};
}  // namespace rmw_bench_test

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rmw_bench_test::BenchmarkWorker>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
