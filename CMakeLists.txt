cmake_minimum_required(VERSION 3.8)
project(rmw_bench_test)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)

include_directories(
  include
)

add_executable(benchmark_worker src/benchmark_worker.cpp)
ament_target_dependencies(benchmark_worker rclcpp std_msgs std_srvs)
target_include_directories(benchmark_worker PRIVATE include)

add_executable(benchmark_coordinator src/benchmark_coordinator.cpp)
ament_target_dependencies(benchmark_coordinator rclcpp std_msgs std_srvs)
target_include_directories(benchmark_coordinator PRIVATE include)

install(TARGETS
  benchmark_worker
  benchmark_coordinator
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

install(DIRECTORY launch/
  DESTINATION share/${PROJECT_NAME}/launch
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)

  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)

  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_export_include_directories(include)
ament_export_dependencies(rclcpp std_msgs std_srvs)

ament_package()
