FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    build-essential \
    clang \
    llvm \
    libelf-dev \
    libbpf-dev \
    linux-libc-dev \
    iproute2 \
    iputils-ping \
    net-tools \
    dnsutils \
    && rm -rf /var/lib/apt/lists/*

# Fix the asm headers symlink for BPF compilation
RUN ln -s /usr/include/x86_64-linux-gnu/asm /usr/include/asm || \
    ln -s /usr/include/aarch64-linux-gnu/asm /usr/include/asm

WORKDIR /xdp

USER root

COPY simple_xdp.c .
COPY restart_xdp.sh .
<<<<<<< HEAD
COPY client.c .
=======
COPY listen.py .
>>>>>>> b8c77d2d78df56c615114181aca6e516a9ca04b0

RUN clang -O2 -g -target bpf -c simple_xdp.c -o simple_xdp.o
RUN gcc -o client client.c -lbpf -lelf -lz

CMD ["bash"]

EXPOSE 53