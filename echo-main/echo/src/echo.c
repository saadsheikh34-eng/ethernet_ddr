/*
 * TCP VIDEO STREAM → DDR → VDMA → HDMI
 * Resolution: 640x480 RGB565
 */

#include <stdio.h>
#include <string.h>

#include "lwip/err.h"
#include "lwip/tcp.h"

#include "xil_printf.h"
#include "xil_cache.h"
#include "xil_types.h"

/* ================= VIDEO CONFIG ================= */
#define WIDTH          640
#define HEIGHT         480
#define BPP            2   // RGB565

#define FRAME_SIZE     (WIDTH * HEIGHT * BPP)

/* ================= DDR FRAMEBUFFERS ================= */
#define DDR_BASE       0x10000000U

#define FB1 (DDR_BASE + 0x00000000)
#define FB2 (DDR_BASE + 0x00500000)
#define FB3 (DDR_BASE + 0x00A00000)

/* Active framebuffer index */
volatile int active_fb = 0;

/* write pointer */
static volatile u32 offset = 0;

/* TCP port */
#define TCP_PORT 6001

/* ================= GET CURRENT BUFFER ================= */
static inline u32 get_fb_addr()
{
    switch(active_fb)
    {
        case 0: return FB1;
        case 1: return FB2;
        default: return FB3;
    }
}

/* ================= SWAP BUFFER ================= */
void swap_buffer()
{
    active_fb = (active_fb + 1) % 3;
    offset = 0;
}

/* ================= TCP CALLBACK ================= */
err_t recv_callback(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err)
{
    (void)arg;
    (void)err;

    if (!p) {
        tcp_close(tpcb);
        tcp_recv(tpcb, NULL);
        return ERR_OK;
    }

    tcp_recved(tpcb, p->tot_len);

    u32 base = get_fb_addr();

    /* copy into DDR framebuffer */
    pbuf_copy_partial(p,
                      (void *)(base + offset),
                      p->tot_len,
                      0);

    offset += p->tot_len;

    /* flush cache so VDMA sees data */
    Xil_DCacheFlushRange((UINTPTR)(base), FRAME_SIZE);

    /* frame complete */
    if (offset >= FRAME_SIZE)
    {
        swap_buffer();
    }

    pbuf_free(p);

    return ERR_OK;
}

/* ================= ACCEPT ================= */
err_t accept_callback(void *arg, struct tcp_pcb *newpcb, err_t err)
{
    tcp_recv(newpcb, recv_callback);
    xil_printf("Client connected\r\n");
    return ERR_OK;
}

/* ================= START ================= */
int start_application()
{
    struct tcp_pcb *pcb;

    pcb = tcp_new_ip_type(IPADDR_TYPE_ANY);

    tcp_bind(pcb, IP_ANY_TYPE, TCP_PORT);

    pcb = tcp_listen(pcb);

    tcp_accept(pcb, accept_callback);

    xil_printf("Video stream server started\r\n");

    return 0;
}
