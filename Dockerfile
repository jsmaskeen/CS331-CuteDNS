FROM ubuntu:22.04

RUN apt-get update && apt-get upgrade -y && apt-get install -y \
    build-essential \
    clang \
    llvm \
    libelf-dev \
    libbpf-dev \
    linux-libc-dev \
    iproute2 \
    iputils-ping \
    net-tools \
    dns-utils \
    && rm -rf /var/lib/apt/lists/*

# Fix the asm headers symlink for BPF compilation
RUN ln -s /usr/include/x86_64-linux-gnu/asm /usr/include/asm || \
    ln -s /usr/include/aarch64-linux-gnu/asm /usr/include/asm

WORKDIR /xdp

COPY simple_xdp.c .
COPY restart_xdp.sh .

RUN clang -O2 -g -target bpf -c simple_xdp.c -o simple_xdp.o
# RUN ip link set dev eth0 xdpgeneric obj simple_xdp.o sec xdp

CMD ["/bin/bash"]
