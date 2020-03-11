#include "ubx.h"

#define UBX_FRAME_SYNC_CHAR1 0xB5
#define UBX_FRAME_SYNC_CHAR2 0x62

struct ubx_frame
{
    /* sync chars are always 0xB5, 0x62 */
    uint8_t sync_char1;
    uint8_t sync_char2;
    uint8_t class;
    uint8_t msg_id;
    /* little endian. just length of payload, excluding rest of frame */
    uint16_t length;
    void *payload;

    /* 16 bits of checksum */
    uint8_t ck_a;
    uint8_t ck_b;
};

/* set message rate configuration for current port */
struct ubx_cfg_msg_curport 
{
    uint8_t msg_class;
    uint8_t msg_id;
    uint8_t rate; /* every x nav solutions */
};

/* calculate checksum for a ubx_frame (fletcher algorithm)
 * the data included in checksum is class to end of payload. uf is mutated */
static void ubx_fill_checksum(struct ubx_frame *uf)
{
    uint8_t ck_a = 0;
    uint8_t ck_b = 0;

    /* checksum calc starts at class and ends at end of payload.
     * do not assume payload is contigious in memory, though.
     * manually go through the fields */
    uint8_t *buf = &uf->class;

    /* 4 = class, msg_id, length section of struct mem */
    for (int i = 0; i < 4; ++i)
    {
        ck_a += buf[i];
        ck_b += ck_a;
    }

    /* now go over payload */
    buf = uf->payload;
    for (int i = 0; i < uf->length; ++i)
    {
        ck_a += buf[i];
        ck_b += ck_a;
    }

    uf->ck_a = ck_a;
    uf->ck_b = ck_b;
}

static void ubx_get_bytes(const struct ubx_frame *uf, void *wbuf)
{
    uint8_t *sbuf = wbuf;
    int idx = 0;
    uint8_t *buf = (uint8_t *)uf;
    /* sync char 1, 2, class, id, length */
    for (idx = 0; idx < 6; ++idx)
    {
        sbuf[idx] = buf[idx];
    }

    /* now go over payload */
    buf = uf->payload;
    for (int i = 0; i < uf->length; ++i)
    {
        sbuf[idx++] = buf[i];
    }

    sbuf[idx++] = uf->ck_a;
    sbuf[idx++] = uf->ck_b;
}

/* beware the docs are confusing. two messages of same class and id with only different payloads.. */
struct ubx_rxm_pmreq_backup_pl
{
    uint32_t duration;
    struct
    {
        uint8_t : 1;
        uint8_t backup : 1;
        uint32_t : 30;
    } flags;
};

struct ubx_rxm_pmreq16_pl
{
    uint8_t version;
    uint8_t reserved1[3];
    uint32_t duration_ms;

    struct
    {
        uint8_t : 1;
        uint8_t backup : 1;
        uint8_t force : 1;
        uint32_t : 29;
    } flags;

    struct
    {
        uint8_t : 3;
        uint8_t uarttx : 1;
        uint8_t : 1;
        uint8_t extint0 : 1;
        uint8_t extint1 : 1;
        uint8_t spics : 1;
        uint32_t : 25;
    } wakeup_sources;
};

enum ubx_port
{
    eUBX_PORT_UART1 = 1,
    eUBX_PORT_UART2,
    eUBX_PORT_USB,
    eUBX_PORT_SPI
};

struct ubx_cfg_prt
{
    uint8_t port_id;
    uint8_t reserved1;
    uint16_t tx_ready_cfg;
    uint32_t mode_bm;
    uint32_t baud_rate;
    uint16_t in_proto_mask;
    uint16_t out_proto_mask;
    uint16_t flags;
    uint8_t reserved2[2];
};

size_t ubx_create_ubx_proto_only_msg(void *buf, size_t max)
{
    struct ubx_cfg_prt cf;

    cf.port_id = eUBX_PORT_UART1;
    cf.tx_ready_cfg = 0;

    /* 8 data bits, 1 stop bit, no parity */
    cf.mode_bm = 0b000101011000000;
    cf.in_proto_mask = 0b1;  /* ubx only */
    cf.out_proto_mask = 0b1; /* ubx only */

    struct ubx_frame msg = 
    {
        .sync_char1 = UBX_FRAME_SYNC_CHAR1,
        .sync_char2 = UBX_FRAME_SYNC_CHAR2,
        .class = 0x06,
        .msg_id = 0x00,
        .length = 20,
        .payload = &cf,
    };
    const size_t bsz = 8 + 20; /* payload 20 and frame 8 */
    uint8_t send_buf[bsz];

    ubx_fill_checksum(&msg);
    ubx_get_bytes(&msg, buf);

    return bsz;
}

size_t ubx_enable_ubx_msg_navpvt_msg(void *buf, size_t max)
{
    struct ubx_cfg_msg_curport msg;
    /* 0x06, 0x01, 3 len */

    /* enable ubx-nav-pvt every 1 nav solution */
    msg.msg_class = 0x01;
    msg.msg_id = 0x07;
    msg.rate = 1;

    struct ubx_frame f = 
    {
        .sync_char1 = UBX_FRAME_SYNC_CHAR1,
        .sync_char2 = UBX_FRAME_SYNC_CHAR2,
        /* ubx-cfg-msg */
        .class = 0x06,
        .msg_id = 0x01,
        .length = 0x03,
        .payload = &msg
    };

    /* payload len 3 + frame size(8) */
    const size_t bsz = 8 + 3;
    uint8_t send_buf[bsz];

    ubx_fill_checksum(&f);
    ubx_get_bytes(&f, buf);

    return bsz;
}

size_t ubx_turnoff_backup_msg(void *buf, size_t max)
{
    /* set gps in 'backup' mode - rf off, cant awake itself. uart msg to waken */

    struct ubx_rxm_pmreq_backup_pl pl =
    {
        .duration = 0, /* duration 0 = infinite */
        .flags =
        {
            .backup = 1
        }
    };

    struct ubx_frame backup_mode =
    {
        .sync_char1 = UBX_FRAME_SYNC_CHAR1,
        .sync_char2 = UBX_FRAME_SYNC_CHAR2,
        .class = 0x02,
        .msg_id = 0x41,
        .length = 0x08,
        .payload = &pl,
    };

    /* payload len 8 + frame size(8) */
    const size_t bsz = 16;
    uint8_t send_buf[bsz];

    ubx_fill_checksum(&backup_mode);
    ubx_get_bytes(&backup_mode, buf);

    return bsz;
}