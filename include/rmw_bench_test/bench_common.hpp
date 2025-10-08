#pragma once

#include <cstddef>
#include <string>

namespace rmw_bench_test
{
inline std::string topic_prefix() { return "/rmw_bench"; }

inline std::string request_topic(std::size_t index)
{
  return topic_prefix() + "/worker_" + std::to_string(index) + "/request";
}

inline std::string response_topic(std::size_t index)
{
  return topic_prefix() + "/worker_" + std::to_string(index) + "/response";
}

inline std::string service_name(std::size_t index)
{
  return topic_prefix() + "/worker_" + std::to_string(index) + "/service";
}
}  // namespace rmw_bench_test
