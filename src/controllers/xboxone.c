/*
 * Xbox One (GIP) driver — powers the pad on, ACKs packets that ask for it,
 * and maps GIP input packets to NormalizedInput.
 */

#include "../../include/controllers/xboxone.h"
#include "../../include/transport/usb.h"

#include <stdlib.h>
#include <string.h>
#include <ps5/klog.h>

typedef struct {
    uint8_t seq;
    bool    guide;            /* Guide arrives in its own packet; remember it */
    uint8_t last_input[64];   /* latest GIP_CMD_INPUT, reused on Guide changes */
    int     last_len;
} XboxOnePrivate;

static int16_t le16s(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint16_t le16u(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

/* Signed 16-bit, Y up -> PlayStation 0..255, Y down */
static uint8_t axis(int16_t v)     { return (uint8_t)(((int)v + 32768) >> 8); }
static uint8_t axis_inv(int16_t v) { return (uint8_t)((32767 - (int)v) >> 8); }

static int send(Controller *ctrl, const uint8_t *pkt, int len, const char *what)
{
    int n = usb_write_report(ctrl->fd, pkt, len);
    klog_printf("[AnyController] xboxone: %s -> %d\n", what, n);
    return n;
}

static int xboxone_init(Controller *ctrl)
{
    XboxOnePrivate *p = calloc(1, sizeof(*p));
    if (!p) return -1;
    ctrl->priv = p;
    return 0;
}

static int xboxone_setup(Controller *ctrl)
{
    XboxOnePrivate *p = ctrl->priv;
    const ControllerDriver *drv = ctrl->driver;

    /* Power on: without this the pad stays dark and sends nothing. */
    uint8_t power_on[] = {GIP_CMD_POWER, GIP_OPT_INTERNAL, p->seq++, 0x01, 0x00};
    send(ctrl, power_on, sizeof(power_on), "power on");

    /* Microsoft One S / Series pads also want this before reporting input. */
    if (drv->vendor_id == 0x045E &&
        (drv->product_id == 0x02EA || drv->product_id == 0x0B00 ||
         drv->product_id == 0x0B12)) {
        uint8_t s_init[] = {GIP_CMD_POWER, GIP_OPT_INTERNAL, p->seq++, 0x0F, 0x06};
        send(ctrl, s_init, sizeof(s_init), "S init");
    }

    /* Guide button LED on, steady. */
    uint8_t led_on[] = {GIP_CMD_LED, GIP_OPT_INTERNAL, p->seq++, 0x03, 0x00, 0x01, 0x14};
    send(ctrl, led_on, sizeof(led_on), "LED on");
    return 0;
}

/* Packets with the ACK option set are resent until the host confirms them. */
static void ack(Controller *ctrl, const uint8_t *r)
{
    uint8_t pkt[] = {GIP_CMD_ACK, GIP_OPT_INTERNAL, r[2], 0x09,
                     0x00, r[0], GIP_OPT_INTERNAL, 0x01, 0x00,
                     0x00, 0x00, 0x00, 0x00};
    usb_write_report(ctrl->fd, pkt, sizeof(pkt));
}

static void fill(const XboxOnePrivate *p, const uint8_t *r, NormalizedInput *out)
{
    uint8_t b0 = r[XB1_BTN0], b1 = r[XB1_BTN1];
    memset(out, 0, sizeof(*out));

    /* Positional, as for Xbox 360: A bottom, B right, X left, Y top */
    out->cross    = !!(b0 & 0x10);
    out->circle   = !!(b0 & 0x20);
    out->square   = !!(b0 & 0x40);
    out->triangle = !!(b0 & 0x80);
    out->options  = !!(b0 & 0x04);   /* Menu */
    out->create   = !!(b0 & 0x08);   /* View */

    out->dpad_up    = !!(b1 & 0x01);
    out->dpad_down  = !!(b1 & 0x02);
    out->dpad_left  = !!(b1 & 0x04);
    out->dpad_right = !!(b1 & 0x08);
    out->l1         = !!(b1 & 0x10);
    out->r1         = !!(b1 & 0x20);
    out->l3         = !!(b1 & 0x40);
    out->r3         = !!(b1 & 0x80);

    out->ps_button = p->guide;

    out->l2_analog = (uint8_t)(le16u(r + XB1_LT) >> 2);   /* 0..1023 -> 0..255 */
    out->r2_analog = (uint8_t)(le16u(r + XB1_RT) >> 2);

    out->left_stick_x  = axis(le16s(r + XB1_LX));
    out->left_stick_y  = axis_inv(le16s(r + XB1_LY));
    out->right_stick_x = axis(le16s(r + XB1_RX));
    out->right_stick_y = axis_inv(le16s(r + XB1_RY));
}

static int xboxone_parse_input(Controller *ctrl, const uint8_t *r, int len,
                               NormalizedInput *out)
{
    XboxOnePrivate *p = ctrl->priv;

    if (len < 4) return -1;
    if (r[1] & GIP_OPT_ACK)
        ack(ctrl, r);

    switch (r[0]) {
    case GIP_CMD_INPUT:
        if (len < XB1_INPUT_MIN_LEN) return -1;
        memcpy(p->last_input, r, len < 64 ? len : 64);
        p->last_len = len;
        fill(p, r, out);
        return 0;

    case GIP_CMD_VIRTUAL_KEY:
        if (len < 5) return -1;
        p->guide = !!(r[4] & 0x01);
        /* Before any input packet last_input is all zero: sticks centred,
         * nothing pressed, so Guide is reported on a neutral pad. */
        fill(p, p->last_input, out);
        return 0;

    case GIP_CMD_ANNOUNCE: {
        /* Pad (re)announced itself, e.g. after a reset: power it on again. */
        uint8_t power_on[] = {GIP_CMD_POWER, GIP_OPT_INTERNAL, p->seq++, 0x01, 0x00};
        send(ctrl, power_on, sizeof(power_on), "power on (announce)");
        return -1;
    }

    default:
        return -1;
    }
}

static void xboxone_cleanup(Controller *ctrl)
{
    free(ctrl->priv);
    ctrl->priv = NULL;
}

/* build_output left NULL: the pad needs no keepalive, and rumble from games
 * isn't wired up yet. */
#define XB1_DRIVER(label, vid, pid) {           \
        .name         = label,                  \
        .type         = CTRL_TYPE_XBOX_ONE,     \
        .vendor_id    = vid,                    \
        .product_id   = pid,                    \
        .init         = xboxone_init,           \
        .setup        = xboxone_setup,          \
        .parse_input  = xboxone_parse_input,    \
        .build_output = NULL,                   \
        .cleanup      = xboxone_cleanup,        \
    }

static const ControllerDriver xboxone_drivers[] = {
    XB1_DRIVER("XB1 Classic Controller",  0x24C6, 0x581A),  /* PowerA/ThrustMaster */
    XB1_DRIVER("Xbox One Controller",     0x045E, 0x02D1),  /* untested */
    XB1_DRIVER("Xbox One Controller",     0x045E, 0x02DD),  /* untested */
    XB1_DRIVER("Xbox One S Controller",   0x045E, 0x02EA),  /* untested */
    XB1_DRIVER("Xbox Series Controller",  0x045E, 0x0B12),  /* untested */
};

void xboxone_register_drivers(void)
{
    for (size_t i = 0; i < sizeof(xboxone_drivers) / sizeof(xboxone_drivers[0]); i++)
        controller_driver_register(&xboxone_drivers[i]);
}
