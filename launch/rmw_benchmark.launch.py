from launch_ros.actions import Node

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.actions import OpaqueFunction
from launch.actions import TimerAction
from launch.substitutions import LaunchConfiguration


def _setup(context, *args, **kwargs):  # noqa: ARG001
    worker_count = int(LaunchConfiguration("worker_count").perform(context))
    response_timeout_ms = float(LaunchConfiguration("response_timeout_ms").perform(context))
    discovery_timeout_ms = float(LaunchConfiguration("discovery_timeout_ms").perform(context))
    log_level = LaunchConfiguration("log_level").perform(context)
    output = LaunchConfiguration("output").perform(context)
    output_file = LaunchConfiguration("output_file").perform(context)

    # Start all workers first
    nodes = []
    for index in range(worker_count):
        nodes.append(
            Node(
                package="rmw_bench_test",
                executable="benchmark_worker",
                name=f"benchmark_worker_{index}",
                parameters=[{"worker_index": index}],
                arguments=["--ros-args", "--log-level", log_level],
                output=output,
            )
        )

    # Start coordinator after 5 second delay
    coordinator_node = Node(
        package="rmw_bench_test",
        executable="benchmark_coordinator",
        name="benchmark_coordinator",
        parameters=[{
            "worker_count": worker_count,
            "response_timeout_ms": response_timeout_ms,
            "discovery_timeout_ms": discovery_timeout_ms,
            "output_file": output_file,
        }],
        arguments=["--ros-args", "--log-level", log_level],
        output="screen",
    )

    # Add coordinator with 5 second delay
    nodes.append(
        TimerAction(
            period=5.0,
            actions=[coordinator_node]
        )
    )

    return nodes


def generate_launch_description():
    return LaunchDescription([
        DeclareLaunchArgument("worker_count", default_value="50"),
        DeclareLaunchArgument("response_timeout_ms", default_value="1000"),
        DeclareLaunchArgument("discovery_timeout_ms", default_value="1000"),
        DeclareLaunchArgument("log_level", default_value="info"),
        DeclareLaunchArgument("output", default_value="screen"),
        DeclareLaunchArgument("output_file", default_value=""),
        OpaqueFunction(function=_setup),
    ])
