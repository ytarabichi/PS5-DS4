/*
 * Xbox One / GIP (Gaming Input Protocol) wired controllers.
 *
 * Unlike Xbox 360 pads, these stay dark and silent until the host sends a
 * GIP "power on" command. Packets all start with a 4-byte header:
 *   [0] command  [1] options  [2] sequence  [3] payload length
 * Reference: Linux drivers/input/joystick/xpad.c
 */

#ifndef XBOXONE_H
#define XBOXONE_H

#include "../controller.h"

#define GIP_CMD_ACK          0x01
#define GIP_CMD_ANNOUNCE     0x02
#define GIP_CMD_POWER        0x05
#define GIP_CMD_VIRTUAL_KEY  0x07   /* Guide button */
#define GIP_CMD_LED          0x0A
#define GIP_CMD_INPUT        0x20

#define GIP_OPT_ACK          0x10
#define GIP_OPT_INTERNAL     0x20

/* GIP_CMD_INPUT payload, byte offsets from packet start */
#define XB1_BTN0             4   /* 0x04 Menu 0x08 View 0x10 A 0x20 B 0x40 X 0x80 Y */
#define XB1_BTN1             5   /* 0x01 Up 0x02 Down 0x04 Left 0x08 Right
                                    0x10 LB 0x20 RB 0x40 LS 0x80 RS */
#define XB1_LT               6   /* u16 LE, 0..1023 */
#define XB1_RT               8
#define XB1_LX               10  /* s16 LE, Y up */
#define XB1_LY               12
#define XB1_RX               14
#define XB1_RY               16
#define XB1_INPUT_MIN_LEN    18

/* Register every supported VID:PID. */
void xboxone_register_drivers(void);

#endif /* XBOXONE_H */
