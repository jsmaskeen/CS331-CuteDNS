#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

SEC("xdp")
int xdp_pass_prog(struct xdp_md *ctx)
{
    bpf_printk("XDP program triggered! Packet passed.\n");
    return XDP_PASS;  // Allow all packets through
}

char _license[] SEC("license") = "GPL";
