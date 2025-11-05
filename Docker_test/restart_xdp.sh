ip link set dev eth0 xdpgeneric off
clang -O2 -g -target bpf -c simple_xdp.c -o simple_xdp.o
ip link set dev eth0 xdpgeneric obj simple_xdp.o sec xdp
mount -t debugfs none /sys/kernel/debug