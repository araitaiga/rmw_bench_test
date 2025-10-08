# RMW Benchmark Test

This package tests DDS communication stability when launching multiple nodes simultaneously.

## Usage

To use the Cyclone DDS implementation, set the following environment variable:

```bash
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
```

Then run the benchmark:

```bash
ros2 launch rmw_bench_test rmw_benchmark.launch.py
```

### Parameters

- `worker_count`: Number of worker nodes to launch (default: 50)
- `response_timeout_ms`: Response timeout in milliseconds (default: 1000)
- `discovery_timeout_ms`: Discovery timeout in milliseconds (default: 1000)
