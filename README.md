# DNS Resolver using AF-XDP


## How to run ?

1. Build:

```sh
    docker build -t cutedns .
```

2. Run:

```sh
docker run --rm -it --name=plswork  -p 53:53/udp\
  --privileged \
  --ulimit memlock=-1 \
  cutedns /bin/bash
```

docker run --rm -it --name=dns  -p 3000:53/udp --privileged --ulimit memlock=-1 xdp /bin/bash

3. In a new terminal on host, get the IP of the container:

```sh
docker inspect -f '{{.NetworkSettings.IPAddress}}' plswork
```

4. Run `ping ipaddr -c 10` (outside docker)

5. In docker bash, run, `./af_xdp_user -d eth0 --filename ./af_xdp_kern.o`

6. `ping ipaddr -c 10` (outside docker)

7. Compare!

8. Sanity check. While Step 5 runs, launch a new docker terminal, `docker exec -it plswork /bin/bash`, and write `xdp-loader status`.

9. See that xdp mode is native! (means zero copy works)

10. Comparing with no XDP. Run `gcc server.c -o server -Wall`. Run `./server`.

---
???
ufw allow proto udp from any to any
ufw allow out proto udp from any to any

---
!old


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
