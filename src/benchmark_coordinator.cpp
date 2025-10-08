#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <future>
#include <limits>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "rmw_bench_test/bench_common.hpp"
#include "std_msgs/msg/header.hpp"
#include "std_srvs/srv/trigger.hpp"

namespace rmw_bench_test
{
using namespace std::chrono_literals;

struct Stats
{
  double min_ms{std::numeric_limits<double>::infinity()};
  double max_ms{0.0};
  double total_ms{0.0};
  size_t count{0};

  void add_duration(double duration_ms)
  {
    if (duration_ms < min_ms) {
      min_ms = duration_ms;
    }
    if (duration_ms > max_ms) {
      max_ms = duration_ms;
    }
    total_ms += duration_ms;
    count++;
  }

  double average() const { return total_ms / count; }
  double min() const { return min_ms; }
  double max() const { return max_ms; }
};

struct WorkerContext
{
  bool worker_discovery_success{false};
  std::size_t index{0};
  rclcpp::Client<std_srvs::srv::Trigger>::SharedPtr client;
  bool service_call_success{false};
  double service_call_duration_ms{0.0};
};

class BenchmarkCoordinator : public rclcpp::Node
{
public:
  explicit BenchmarkCoordinator(const rclcpp::NodeOptions & options = rclcpp::NodeOptions())
  : Node("benchmark_coordinator", options)
  {
    worker_count_ = static_cast<std::size_t>(this->declare_parameter<int>("worker_count", 1));
    response_timeout_ms_ = this->declare_parameter<double>("response_timeout_ms", 500.0);
    discovery_timeout_ms_ = this->declare_parameter<double>("discovery_timeout_ms", 500.0);
    output_file_ = this->declare_parameter<std::string>("output_file", "");

    auto qos = rclcpp::QoS(rclcpp::KeepLast(10));
    contexts_.reserve(worker_count_);
    for (std::size_t i = 0; i < worker_count_; ++i) {
      WorkerContext context;
      context.index = i;
      context.client = this->create_client<std_srvs::srv::Trigger>(service_name(i));
      contexts_.push_back(std::move(context));
    }
  }

  void run()
  {
    if (contexts_.empty()) {
      RCLCPP_WARN(this->get_logger(), "worker_count is zero; nothing to benchmark");
      return;
    }

    // // マルチスレッドで並列実行
    // std::vector<std::future<void>> futures;
    // futures.reserve(contexts_.size());

    // for (auto & context : contexts_) {
    //   futures.push_back(
    //     std::async(std::launch::async, [this, &context]() { run_service_round(context); }));
    // }

    // // すべてのスレッドの完了を待機
    // for (auto & future : futures) {
    //   future.wait();
    // }

    for (auto & context : contexts_) {
      run_service_round(context);
    }

    print_summary();
  }

private:
  void run_service_round(WorkerContext & context)
  {
    const auto discovery_timeout =
      std::chrono::milliseconds(static_cast<int>(discovery_timeout_ms_));
    if (!context.client->wait_for_service(discovery_timeout)) {
      RCLCPP_WARN(
        this->get_logger(), "service %s not available for worker %zu",
        service_name(context.index).c_str(), context.index);
      return;
    }
    context.worker_discovery_success = true;
    RCLCPP_INFO(this->get_logger(), "worker %zu calling service", context.index);

    auto request = std::make_shared<std_srvs::srv::Trigger::Request>();
    auto future = context.client->async_send_request(request);
    auto start = this->now();

    if (wait_for_future(future, response_timeout_ms_)) {
      const double duration_nanoseconds = (this->now() - start).nanoseconds();
      RCLCPP_INFO(
        this->get_logger(),
        "worker %zu service call successful. duration.nanoseconds=%.0f, duration.ms=%f",
        context.index, duration_nanoseconds, duration_nanoseconds / 1e6);

      context.service_call_success = true;
      context.service_call_duration_ms = duration_nanoseconds / 1e6;
    } else {
      RCLCPP_WARN(
        this->get_logger(), "worker %zu service call timed out after %.1f ms", context.index,
        response_timeout_ms_);
    }
  }

  template <typename FutureT>
  bool wait_for_future(FutureT & future, const double timeout_ms)
  {
    auto start = this->now();

    while (rclcpp::ok()) {
      if (future.wait_for(0ms) == std::future_status::ready) {
        return true;
      }

      const double elapsed_ms = (this->now() - start).nanoseconds() / 1e6;
      if (elapsed_ms >= timeout_ms) {
        return false;
      }

      rclcpp::spin_some(this->get_node_base_interface());
      std::this_thread::sleep_for(1ms);
    }

    return false;
  }

  void print_summary() const
  {
    RCLCPP_INFO(this->get_logger(), "=== Benchmark Summary (RMW: %s) ===", current_rmw().c_str());

    // 個別worker統計の出力
    for (const auto & context : contexts_) {
      if (!context.worker_discovery_success) {
        RCLCPP_INFO(this->get_logger(), "worker %zu | DISCOVERY FAILED", context.index);
      } else {
        RCLCPP_INFO(
          this->get_logger(), "worker %zu | service %s", context.index,
          context.service_call_success ? "SUCCESS" : "FAILED");
      }
    }

    // 総合統計の計算と出力
    print_aggregate_summary();
  }

  void print_aggregate_summary() const
  {
    if (contexts_.empty()) {
      return;
    }

    // 全workerの統計を集計
    Stats aggregate_service_stats;
    std::size_t success_discovery_count = 0;
    std::size_t success_service_count = 0;

    for (const auto & context : contexts_) {
      // Worker discovery状態をチェック
      if (context.worker_discovery_success) {
        success_discovery_count++;
      }

      // サービス統計の集計
      if (context.service_call_success) {
        success_service_count++;
        aggregate_service_stats.add_duration(context.service_call_duration_ms);
      }
    }

    // 総合統計の出力

    RCLCPP_INFO(
      this->get_logger(), "=== Aggregate Summary (All %zu Workers) ===", contexts_.size());

    const double discovery_success_rate =
      static_cast<double>(success_discovery_count) * 100.0 / static_cast<double>(worker_count_);
    const double service_success_rate =
      static_cast<double>(success_service_count) * 100.0 / static_cast<double>(worker_count_);

    RCLCPP_INFO(
      this->get_logger(),
      "TOTAL | WORKER DISCOVERY SUCCESS RATE: %.1f%% (%zu/%zu workers), SERVICE SUCCESS RATE: "
      "%.1f%% (%zu/%zu "
      "workers), AVG=%.2fms MIN=%.2fms "
      "MAX=%.2fms",
      discovery_success_rate, success_discovery_count, worker_count_, service_success_rate,
      success_service_count, worker_count_, aggregate_service_stats.average(),
      aggregate_service_stats.min(), aggregate_service_stats.max());

    // ファイル出力
    if (!output_file_.empty()) {
      // write_results_to_file(discovery_success_rate, aggregate_service_stats);
    }
  }

  std::string current_rmw() const
  {
    const char * env = std::getenv("RMW_IMPLEMENTATION");
    return env == nullptr ? "unknown" : std::string(env);
  }

  std::vector<WorkerContext> contexts_;
  std::size_t worker_count_{0};
  double response_timeout_ms_{500.0};
  double discovery_timeout_ms_{5000.0};
  std::string output_file_;
};
}  // namespace rmw_bench_test

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto coordinator = std::make_shared<rmw_bench_test::BenchmarkCoordinator>();
  coordinator->run();
  rclcpp::shutdown();
  return 0;
}
