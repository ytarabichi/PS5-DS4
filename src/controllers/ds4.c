/*
 * DualShock 4 (USB) driver.
 *
 * Input report 0x01 layout (Linux hid-playstation, psdevwiki DS4-USB):
 *   [1] LX  [2] LY  [3] RX  [4] RY      0..255, centre 128, Y down
 *   [5] low nibble: D-pad hat  0=N 1=NE 2=E 3=SE 4=S 5=SW 6=W 7=NW 8=released
 *       high nibble: 0x10 Square 0x20 Cross 0x40 Circle 0x80 Triangle
 *   [6] 0x01 L1 0x02 R1 0x04 L2 0x08 R2 0x10 Share 0x20 Options 0x40 L3 0x80 R3
 *   [7] 0x01 PS 0x02 Touchpad click, upper bits: report counter
 *   [8] L2 analog  [9] R2 analog
 *   [30] low nibble: battery 0..11, 0x10: cable connected
 */

#include "controllers/ds4.h"
#include "controller.h"
#include "transport/usb.h"

#include <string.h>
#include <ps5/klog.h>

/* Hat value -> {up, right, down, left}. Index 8..15 = released. */
static const uint8_t hat_dirs[16][4] = {
    {1, 0, 0, 0},   /* 0 N  */
    {1, 1, 0, 0},   /* 1 NE */
    {0, 1, 0, 0},   /* 2 E  */
    {0, 1, 1, 0},   /* 3 SE */
    {0, 0, 1, 0},   /* 4 S  */
    {0, 0, 1, 1},   /* 5 SW */
    {0, 0, 0, 1},   /* 6 W  */
    {1, 0, 0, 1},   /* 7 NW */
    /* 8..15: released */
};

/* --- Light bar colour ---------------------------------------------------
 * Shortcut: hold R1 + R2, then D-pad right/left = next/previous colour,
 * up/down = brighter/dimmer. The buttons still reach the game as normal.
 * State is kept per slot, so it survives a brief USB drop. */

static const uint8_t colours[][3] = {
    {  0,   0, 255},   /* blue   */
    {255,   0,   0},   /* red    */
    {  0, 255,   0},   /* green  */
    {255,  20, 110},   /* pink   */
    {130,   0, 255},   /* purple */
    {255,  70,   0},   /* orange */
    {  0, 255, 255},   /* cyan   */
    {255, 255, 255},   /* white  */
    {  0,   0,   0},   /* off    */
};
#define NUM_COLOURS  (int)(sizeof(colours) / sizeof(colours[0]))

/* Brightness out of 255 */
static const uint8_t levels[] = {16, 64, 128, 255};
#define NUM_LEVELS   (int)(sizeof(levels) / sizeof(levels[0]))
#define DEFAULT_LEVEL 1

typedef struct {
    bool    initialised;
    int     colour;
    int     level;
    uint8_t prev_dpad;   /* up=1 right=2 down=4 left=8, for edge detection */
} LightState;

static LightState light[MAX_CONTROLLERS];

static LightState *light_for(const Controller *ctrl)
{
    LightState *l = &light[ctrl->slot & (MAX_CONTROLLERS - 1)];
    if (!l->initialised) {
        l->initialised = true;
        l->colour = ctrl->slot % 4;     /* PlayStation player colours */
        l->level  = DEFAULT_LEVEL;
    }
    return l;
}

static void current_rgb(const LightState *l, uint8_t rgb[3])
{
    for (int i = 0; i < 3; i++)
        rgb[i] = (uint8_t)((colours[l->colour][i] * levels[l->level]) / 255);
}

static int ds4_build_output(Controller *ctrl,
                            uint8_t large_motor, uint8_t small_motor,
                            uint8_t r, uint8_t g, uint8_t b,
                            uint8_t *buf, int max_len);

static void send_light(Controller *ctrl)
{
    uint8_t out[DS4_OUTPUT_REPORT_SIZE];
    int n = ds4_build_output(ctrl, 0, 0, 0, 0, 0, out, sizeof(out));
    if (n > 0)
        usb_write_report(ctrl->fd, out, n);
}

static void handle_colour_shortcut(Controller *ctrl, const NormalizedInput *in)
{
    LightState *l = light_for(ctrl);
    uint8_t dpad = (in->dpad_up    ? 1 : 0) | (in->dpad_right ? 2 : 0) |
                   (in->dpad_down  ? 4 : 0) | (in->dpad_left  ? 8 : 0);
    uint8_t pressed = dpad & ~l->prev_dpad;
    l->prev_dpad = dpad;

    if (!pressed || !in->r1 || in->r2_analog <= 128)
        return;

    if (pressed & 2) l->colour = (l->colour + 1) % NUM_COLOURS;
    if (pressed & 8) l->colour = (l->colour + NUM_COLOURS - 1) % NUM_COLOURS;
    if ((pressed & 1) && l->level < NUM_LEVELS - 1) l->level++;
    if ((pressed & 4) && l->level > 0)              l->level--;

    klog_printf("[AnyController] ds4 slot %d: light bar colour %d level %d\n",
                ctrl->slot, l->colour, l->level);
    send_light(ctrl);
}

static int ds4_init(Controller *ctrl)
{
    ctrl->priv = NULL;
    return 0;
}

/* The DS4 streams reports without a handshake; just light it up. */
static int ds4_setup(Controller *ctrl)
{
    light_for(ctrl)->prev_dpad = 0;
    send_light(ctrl);
    return 0;
}

static int ds4_parse_input(Controller *ctrl, const uint8_t *r, int len,
                           NormalizedInput *out)
{

    /* Bytes 1..9 hold everything we map; clones may send short reports. */
    if (len < 10 || r[0] != DS4_INPUT_REPORT_ID)
        return -1;

    uint8_t b5 = r[5], b6 = r[6], b7 = r[7];
    memset(out, 0, sizeof(*out));

    out->square   = !!(b5 & 0x10);
    out->cross    = !!(b5 & 0x20);
    out->circle   = !!(b5 & 0x40);
    out->triangle = !!(b5 & 0x80);

    const uint8_t *d = hat_dirs[b5 & 0x0F];
    out->dpad_up    = d[0];
    out->dpad_right = d[1];
    out->dpad_down  = d[2];
    out->dpad_left  = d[3];

    out->l1      = !!(b6 & 0x01);
    out->r1      = !!(b6 & 0x02);
    out->create  = !!(b6 & 0x10);   /* Share */
    out->options = !!(b6 & 0x20);
    out->l3      = !!(b6 & 0x40);
    out->r3      = !!(b6 & 0x80);

    out->ps_button = !!(b7 & 0x01);
    out->touchpad  = !!(b7 & 0x02);

    out->left_stick_x  = r[1];
    out->left_stick_y  = r[2];
    out->right_stick_x = r[3];
    out->right_stick_y = r[4];
    out->l2_analog     = r[8];
    out->r2_analog     = r[9];

    if (len > 30) {
        uint8_t level = r[30] & 0x0F;
        out->battery_level = level >= 10 ? 100 : (uint8_t)(level * 10);
        out->charging      = !!(r[30] & 0x10);
    }

    handle_colour_shortcut(ctrl, out);
    return 0;
}

/* Also called by main.c's 1 s keepalive with an all-zero colour: an
 * all-zero request means "keep the chosen light bar colour". */
static int ds4_build_output(Controller *ctrl,
                            uint8_t large_motor, uint8_t small_motor,
                            uint8_t r, uint8_t g, uint8_t b,
                            uint8_t *buf, int max_len)
{
    if (max_len < DS4_OUTPUT_REPORT_SIZE)
        return 0;

    uint8_t rgb[3] = {r, g, b};
    if (!r && !g && !b)
        current_rgb(light_for(ctrl), rgb);

    memset(buf, 0, DS4_OUTPUT_REPORT_SIZE);
    buf[0] = DS4_OUTPUT_REPORT_ID;
    buf[1] = 0x03;          /* rumble + light bar valid */
    buf[4] = small_motor;   /* right, weak */
    buf[5] = large_motor;   /* left, strong */
    buf[6] = rgb[0];
    buf[7] = rgb[1];
    buf[8] = rgb[2];
    return DS4_OUTPUT_REPORT_SIZE;
}

static void ds4_cleanup(Controller *ctrl)
{
    (void)ctrl;
}

#define DS4_DRIVER(vid, pid) {                  \
        .name         = "DualShock 4",          \
        .type         = CTRL_TYPE_DS4,          \
        .vendor_id    = vid,                    \
        .product_id   = pid,                    \
        .init         = ds4_init,               \
        .setup        = ds4_setup,              \
        .parse_input  = ds4_parse_input,        \
        .build_output = ds4_build_output,       \
        .cleanup      = ds4_cleanup,            \
    }

static const ControllerDriver ds4_drivers[] = {
    DS4_DRIVER(DS4_SONY_VID, DS4_PID_V1),
    DS4_DRIVER(DS4_SONY_VID, DS4_PID_V2),
    DS4_DRIVER(DS4_HORI_VID, DS4_PID_HORIPAD_FPS),
    DS4_DRIVER(DS4_HORI_VID, DS4_PID_HORIPAD_4),
};

void ds4_register_drivers(void)
{
    for (size_t i = 0; i < sizeof(ds4_drivers) / sizeof(ds4_drivers[0]); i++)
        controller_driver_register(&ds4_drivers[i]);
}
