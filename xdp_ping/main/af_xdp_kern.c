// /* SPDX-License-Identifier: GPL-2.0 */

// #include <linux/bpf.h>

// #include <bpf/bpf_helpers.h>

// struct {
// 	__uint(type, BPF_MAP_TYPE_XSKMAP);
// 	__type(key, __u32);
// 	__type(value, __u32);
// 	__uint(max_entries, 64);
// } xsks_map SEC(".maps");

// struct {
// 	__uint(type, BPF_MAP_TYPE_PERCPU_ARRAY);
// 	__type(key, __u32);
// 	__type(value, __u32);
// 	__uint(max_entries, 64);
// } xdp_stats_map SEC(".maps");

// SEC("xdp")
// int xdp_sock_prog(struct xdp_md *ctx)
// {
// 	int index = ctx->rx_queue_index;
// 	__u32 *pkt_count;

// 	pkt_count = bpf_map_lookup_elem(&xdp_stats_map, &index);
// 	if (pkt_count) {

// 		/* We pass every other packet */
// 		if ((*pkt_count)++ & 1)
// 		return XDP_PASS;
// 	}

// 	/* A set entry here means that the corresponding queue_id
// 	 * has an active AF_XDP socket bound to it. */
// 	if (bpf_map_lookup_elem(&xsks_map, &index))
// 		return bpf_redirect_map(&xsks_map, index, 0);

// 	return XDP_PASS;
// }

// char _license[] SEC("license") = "GPL";


/* SPDX-License-Identifier: GPL-2.0 */

#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>
#include <linux/if_ether.h>
#include <linux/ip.h>
#include <linux/in.h>

struct {
    __uint(type, BPF_MAP_TYPE_XSKMAP);
    __type(key, __u32);
    __type(value, __u32);
    __uint(max_entries, 64);
} xsks_map SEC(".maps");

SEC("xdp")
int xdp_sock_prog(struct xdp_md *ctx)
{
    void *data_end = (void *)(long)ctx->data_end;
    void *data = (void *)(long)ctx->data;
    int index = ctx->rx_queue_index;

    struct ethhdr *eth = data;
    struct iphdr *ip;

    // Bounds check: make sure Ethernet header is within packet
    if ((void *)(eth + 1) > data_end)
        return XDP_PASS;

    // Only handle IPv4 packets
    if (eth->h_proto != __constant_htons(ETH_P_IP))
        return XDP_PASS;

    // Move to IP header
    ip = (void *)(eth + 1);
    if ((void *)(ip + 1) > data_end)
        return XDP_PASS;

    // Check if it's ICMP (protocol 1)
    if (ip->protocol != IPPROTO_ICMP)
        return XDP_PASS;

    // If we have an AF_XDP socket bound to this queue, redirect ICMP
	bpf_printk("GOT ICMP PKTn\n");
    if (bpf_map_lookup_elem(&xsks_map, &index))
        return bpf_redirect_map(&xsks_map, index, 0);

    // If no socket bound, let it pass
    return XDP_PASS;
}

char _license[] SEC("license") = "GPL";
