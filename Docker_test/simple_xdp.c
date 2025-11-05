#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>
#include <linux/if_ether.h>
#include <linux/ip.h>
#include <linux/udp.h>
#include <linux/in.h>

SEC("xdp")
int xdp_pass_prog(struct xdp_md *ctx)
{
    void *data_end = (void *)(long)ctx->data_end;
    void *data     = (void *)(long)ctx->data;

    // --- Ethernet header ---
    struct ethhdr *eth = data;
    if ((void *)(eth + 1) > data_end)
        return XDP_PASS;
    
    bpf_printk("XDP program balh! Packet passed.\n");

    // Check for IPv4
    if (eth->h_proto != __constant_htons(ETH_P_IP))
        return XDP_PASS;

    // --- IP header ---
    struct iphdr *ip = (void *)(eth + 1);
    if ((void *)(ip + 1) > data_end)
        return XDP_PASS;

    // Check for UDP
    if (ip->protocol != IPPROTO_UDP)
        return XDP_PASS;

    // --- UDP header ---
    struct udphdr *udp = (void *)ip + (ip->ihl * 4);
    if ((void *)(udp + 1) > data_end)
        return XDP_PASS;

    // --- Check if source or destination port is 53 (DNS) ---
    if (udp->dest == __constant_htons(53) || udp->source == __constant_htons(53)) {
        bpf_printk("DNS packet detected! src=%d dst=%d\n",
                   __builtin_bswap16(udp->source),
                   __builtin_bswap16(udp->dest));
    }

    return XDP_PASS;
}

char _license[] SEC("license") = "GPL";
