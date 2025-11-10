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

dnsperf -s 172.17.0.2 -d tmp.txt -c 3 -l 60 -q 10 -t 15 -v

read what these mean at: https://github.com/DNSPerf/dnsperf

no xdp:
```
Statistics:

  Queries sent:         174
  Queries completed:    159 (91.38%)
  Queries lost:         15 (8.62%)

  Response codes:       NOERROR 119 (74.84%), SERVFAIL 3 (1.89%), NXDOMAIN 37 (23.27%)
  Average packet size:  request 32, response 44
  Run time (s):         61.609793
  Queries per second:   2.580759

  Average Latency (s):  2.571676 (min 0.263469, max 14.740636)
  Latency StdDev (s):   3.079378
```

with xdp:

```
Statistics:

  Queries sent:         188
  Queries completed:    172 (91.49%)
  Queries lost:         16 (8.51%)

  Response codes:       NOERROR 131 (76.16%), SERVFAIL 4 (2.33%), NXDOMAIN 37 (21.51%)
  Average packet size:  request 32, response 45
  Run time (s):         70.811705
  Queries per second:   2.428977

  Average Latency (s):  2.183755 (min 0.262075, max 14.362887)
  Latency StdDev (s):   1.771998
```

``` Statistics for AFXDP-LURU cache
Statistics:

  Queries sent:         311
  Queries completed:    245 (78.78%)
  Queries lost:         66 (21.22%)

  Response codes:       NOERROR 212 (86.53%), SERVFAIL 12 (4.90%), NXDOMAIN 21 (8.57%)
  Average packet size:  request 32, response 46
  Run time (s):         127.354321
  Queries per second:   1.923767

  Average Latency (s):  1.024630 (min 0.000035, max 14.965291)
  Latency StdDev (s):   2.987359

```

```Statistics for Normal-LURU cache
Statistics:

  Queries sent:         411
  Queries completed:    368 (89.54%)
  Queries lost:         43 (10.46%)

  Response codes:       NOERROR 340 (92.39%), SERVFAIL 7 (1.90%), NXDOMAIN 21 (5.71%)
  Average packet size:  request 32, response 47
  Run time (s):         129.322242
  Queries per second:   2.845605

  Average Latency (s):  1.677011 (min 0.000215, max 14.911540)
  Latency StdDev (s):   3.363503
```

```Statistics for AFXDP-Hashcache
Statistics:

  Queries sent:         315
  Queries completed:    242 (76.83%)
  Queries lost:         73 (23.17%)

  Response codes:       NOERROR 213 (88.02%), SERVFAIL 6 (2.48%), NXDOMAIN 23 (9.50%)
  Average packet size:  request 32, response 46
  Run time (s):         131.446666
  Queries per second:   1.841051

  Average Latency (s):  0.790755 (min 0.000026, max 14.935616)
  Latency StdDev (s):   2.276513

```

```Statistics for Normal-Hashcache
Statistics:

  Queries sent:         412
  Queries completed:    375 (91.02%)
  Queries lost:         37 (8.98%)

  Response codes:       NOERROR 344 (91.73%), SERVFAIL 7 (1.87%), NXDOMAIN 24 (6.40%)
  Average packet size:  request 32, response 47
  Run time (s):         128.723755
  Queries per second:   2.913215

  Average Latency (s):  1.852676 (min 0.000222, max 14.980357)
  Latency StdDev (s):   3.436018
```

```Statistics for AFXDP-nocache
```

```Statistics for Normal-nocache
```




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

