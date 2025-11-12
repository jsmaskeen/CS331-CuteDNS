# DNS Resolver using AF-XDP


## How to run ?
0. To run all tests, run these commands on the host terminal:
```sh
  chmod +x run_tests.sh
  ./run_tests
```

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

11. On host, run `dnsperf -s 172.17.0.2 -d tmp.txt -c 3 -l 60 -q 10 -t 15 -v`

## Statistics:

### Statistics for AFXDP-LURU cache
``` 
Statistics:

  Queries sent:         179
  Queries completed:    143 (79.89%)
  Queries lost:         36 (20.11%)

  Response codes:       NOERROR 122 (85.31%), NXDOMAIN 21 (14.69%)
  Average packet size:  request 32, response 46
  Run time (s):         71.014306
  Queries per second:   2.013679

  Average Latency (s):  1.111724 (min 0.000024, max 11.297624)
  Latency StdDev (s):   1.775918
```

### Statistics for Normal-LURU cache
```
Statistics:

  Queries sent:         220
  Queries completed:    194 (88.18%)
  Queries lost:         26 (11.82%)

  Response codes:       NOERROR 170 (87.63%), SERVFAIL 3 (1.55%), NXDOMAIN 21 (10.82%)
  Average packet size:  request 32, response 46
  Run time (s):         68.148422
  Queries per second:   2.846728

  Average Latency (s):  1.540406 (min 0.000074, max 14.973999)
  Latency StdDev (s):   2.794361
```


### Statistics for AFXDP-Hashcache
```
Statistics:

  Queries sent:         195
  Queries completed:    159 (81.54%)
  Queries lost:         36 (18.46%)

  Response codes:       NOERROR 135 (84.91%), SERVFAIL 2 (1.26%), NXDOMAIN 22 (13.84%)
  Average packet size:  request 32, response 46
  Run time (s):         69.628951
  Queries per second:   2.283533

  Average Latency (s):  0.853540 (min 0.000019, max 14.955284)
  Latency StdDev (s):   1.797974
```

### Statistics for Normal-Hashcache
```
Statistics:

  Queries sent:         214
  Queries completed:    190 (88.79%)
  Queries lost:         24 (11.21%)

  Response codes:       NOERROR 168 (88.42%), NXDOMAIN 22 (11.58%)
  Average packet size:  request 32, response 47
  Run time (s):         62.913773
  Queries per second:   3.020006

  Average Latency (s):  1.368183 (min 0.000157, max 13.039952)
  Latency StdDev (s):   2.231277
```
## Extras
---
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

dnsperf -s 127.0.0.0 -p 3000 -d tmp.txt -c 3 -l 60 -q 10 -t 15 -v