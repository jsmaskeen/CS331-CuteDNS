attatch: ip link set dev eth0 xdpgeneric obj simple_xdp.o sec xdp
detach: ip link set dev eth0 xdpgeneric off

ip link show eth0

clang -O2 -g -target bpf -c simple_xdp.c -o simple_xdp.o

mount -t debugfs none /sys/kernel/debug

cat /sys/kernel/debug/tracing/trace_pipe

docker build -t testing .

docker run -it --privileged --network=host  testing

ip link set dev lo xdpgeneric obj simple_xdp.o sec xdp

docker build -t xdp-test .
docker run -it --privileged xdp-test

for opening term
docker exec -it 7c16a16fe6bc bash

docker run --rm -it --privileged --network=host testing

docker run --rm -it --privileged -p 1053:53/udp testing
