#ifndef CONTROLLERS_DS4_H
#define CONTROLLERS_DS4_H

#include "controller.h"

/* Sony DualShock 4 */
#define DS4_SONY_VID            0x054C
#define DS4_PID_V1              0x05C4  /* CUH-ZCT1 */
#define DS4_PID_V2              0x09CC  /* CUH-ZCT2 */

/* HORI pads that speak the DS4 USB report format (untested) */
#define DS4_HORI_VID            0x0F0D
#define DS4_PID_HORIPAD_FPS     0x0066
#define DS4_PID_HORIPAD_4       0x008F

#define DS4_INPUT_REPORT_ID     0x01
#define DS4_OUTPUT_REPORT_ID    0x05
#define DS4_OUTPUT_REPORT_SIZE  32

/* Register every supported VID:PID. */
void ds4_register_drivers(void);

#endif /* CONTROLLERS_DS4_H */
