#!/bin/bash

run_test() {
    local container_cmd="$1"
    local result_file="$2"

    echo -e "\n Running test: $result_file"

    # Start container in background and run the command
    docker run --rm --name=plswork -p 53:53/udp \
        --privileged --ulimit memlock=-1 -d cutedns \
        bash -c "$container_cmd"

    echo "Waiting 5s for server to start..."
    sleep 5

    # Run dnsperf test
    dnsperf -s 172.17.0.2 -d main/tmp.txt -c 3 -l 60 -q 10 -t 15 -v 2>&1 \
        | sed -n '/Statistics/,$p' > "$result_file"

    echo "Saved results → $result_file"

    # Stop container
    docker stop plswork > /dev/null 2>&1
    sleep 2
}

# Build image once
echo -e "\nBuilding Docker image..."
docker build -t cutedns .
echo "Build complete!"

# Run tests
run_test "./af_xdp_user -d eth0 --filename ./af_xdp_kern.o" "results/xdp_luru_results.txt"
run_test "gcc server.c -o server -Wall && ./server" "results/normal_luru_results.txt"
run_test "./af_xdp_user_cached -d eth0 --filename ./af_xdp_kern.o" "results/xdp_hashcache_results.txt"
run_test "gcc server_cached.c -o server_cached -Wall && ./server_cached" "results/normal_hashcache_results.txt"

echo -e "\nAll tests completed!"
