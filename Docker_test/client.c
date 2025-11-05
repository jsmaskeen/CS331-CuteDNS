#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/mman.h>
#include <linux/if_ether.h>
#include <linux/if_link.h>
#include <linux/if_xdp.h>
#include <bpf/bpf.h>
#include <bpf/xsk.h>
#include <bpf/libbpf.h>
#include <arpa/inet.h>

#define NUM_FRAMES 4096
#define FRAME_SIZE XSK_UMEM__DEFAULT_FRAME_SIZE

struct xsk_socket_info {
    struct xsk_ring_cons rx;
    struct xsk_ring_prod tx;
    struct xsk_umem_info *umem;
    struct xsk_socket *xsk;
    
    uint64_t umem_frame_addr[NUM_FRAMES];
    uint32_t umem_frame_free;
};

struct xsk_umem_info {
    struct xsk_ring_prod fq;
    struct xsk_ring_cons cq;
    struct xsk_umem *umem;
    void *buffer;
};

static struct xsk_umem_info *configure_xsk_umem(void *buffer, uint64_t size)
{
    struct xsk_umem_info *umem;
    int ret;

    umem = calloc(1, sizeof(*umem));
    if (!umem)
        return NULL;

    ret = xsk_umem__create(&umem->umem, buffer, size, &umem->fq, &umem->cq, NULL);
    if (ret) {
        fprintf(stderr, "ERROR: Can't create umem: %s\n", strerror(errno));
        free(umem);
        return NULL;
    }

    umem->buffer = buffer;
    return umem;
}

static struct xsk_socket_info *xsk_configure_socket(const char *iface, int queue_id)
{
    struct xsk_socket_info *xsk_info;
    struct xsk_socket_config xsk_cfg;
    int ret;
    uint32_t idx;
    uint64_t umem_size = NUM_FRAMES * FRAME_SIZE;
    void *bufs;

    xsk_info = calloc(1, sizeof(*xsk_info));
    if (!xsk_info)
        return NULL;

    // Allocate memory for UMEM
    bufs = mmap(NULL, umem_size,
                PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (bufs == MAP_FAILED) {
        fprintf(stderr, "ERROR: mmap failed\n");
        free(xsk_info);
        return NULL;
    }

    // Create UMEM
    xsk_info->umem = configure_xsk_umem(bufs, umem_size);
    if (!xsk_info->umem) {
        munmap(bufs, umem_size);
        free(xsk_info);
        return NULL;
    }

    // Configure socket
    memset(&xsk_cfg, 0, sizeof(xsk_cfg));
    xsk_cfg.rx_size = XSK_RING_CONS__DEFAULT_NUM_DESCS;
    xsk_cfg.tx_size = XSK_RING_PROD__DEFAULT_NUM_DESCS;
    xsk_cfg.libbpf_flags = 0;
    xsk_cfg.xdp_flags = XDP_FLAGS_UPDATE_IF_NOEXIST;
    xsk_cfg.bind_flags = XDP_USE_NEED_WAKEUP;

    // Create AF_XDP socket
    ret = xsk_socket__create(&xsk_info->xsk, iface, queue_id, 
                             xsk_info->umem->umem, &xsk_info->rx,
                             &xsk_info->tx, &xsk_cfg);
    if (ret) {
        fprintf(stderr, "ERROR: Can't create xsk socket: %s\n", strerror(errno));
        xsk_umem__delete(xsk_info->umem->umem);
        free(xsk_info->umem);
        free(xsk_info);
        return NULL;
    }

    // Populate fill queue
    ret = xsk_ring_prod__reserve(&xsk_info->umem->fq, 
                                  XSK_RING_PROD__DEFAULT_NUM_DESCS, &idx);
    if (ret != XSK_RING_PROD__DEFAULT_NUM_DESCS) {
        fprintf(stderr, "ERROR: Failed to reserve fill queue\n");
        return NULL;
    }

    for (int i = 0; i < XSK_RING_PROD__DEFAULT_NUM_DESCS; i++)
        *xsk_ring_prod__fill_addr(&xsk_info->umem->fq, idx++) = i * FRAME_SIZE;

    xsk_ring_prod__submit(&xsk_info->umem->fq, XSK_RING_PROD__DEFAULT_NUM_DESCS);

    return xsk_info;
}

static void handle_receive_packets(struct xsk_socket_info *xsk)
{
    unsigned int rcvd, i;
    uint32_t idx_rx = 0, idx_fq = 0;
    int ret;

    rcvd = xsk_ring_cons__peek(&xsk->rx, 64, &idx_rx);
    if (!rcvd)
        return;

    // Reserve space in fill queue
    ret = xsk_ring_prod__reserve(&xsk->umem->fq, rcvd, &idx_fq);
    
    for (i = 0; i < rcvd; i++) {
        uint64_t addr = xsk_ring_cons__rx_desc(&xsk->rx, idx_rx)->addr;
        uint32_t len = xsk_ring_cons__rx_desc(&xsk->rx, idx_rx)->len;
        
        // Get packet data
        uint8_t *pkt = xsk_umem__get_data(xsk->umem->buffer, addr);
        
        // Print packet info
        printf("Received packet: %u bytes\n", len);
        printf("  Dest MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
               pkt[0], pkt[1], pkt[2], pkt[3], pkt[4], pkt[5]);
        printf("  Src MAC:  %02x:%02x:%02x:%02x:%02x:%02x\n",
               pkt[6], pkt[7], pkt[8], pkt[9], pkt[10], pkt[11]);
        
        // Return frame to fill queue
        *xsk_ring_prod__fill_addr(&xsk->umem->fq, idx_fq++) = addr;
        idx_rx++;
    }

    xsk_ring_prod__submit(&xsk->umem->fq, rcvd);
    xsk_ring_cons__release(&xsk->rx, rcvd);
}

int main(int argc, char **argv)
{
    const char *iface = "eth0";
    int queue_id = 0;
    struct xsk_socket_info *xsk_socket;

    if (argc > 1)
        iface = argv[1];

    printf("Starting AF_XDP application on interface %s, queue %d\n", iface, queue_id);

    xsk_socket = xsk_configure_socket(iface, queue_id);
    if (!xsk_socket) {
        fprintf(stderr, "ERROR: Failed to configure XSK socket\n");
        return 1;
    }

    printf("AF_XDP socket configured successfully!\n");
    printf("Waiting for packets (Ctrl+C to stop)...\n\n");

    while (1) {
        handle_receive_packets(xsk_socket);
        usleep(1000); // Sleep 1ms
    }

    return 0;
}