#include "bms_telemetry.h"
#include <stdio.h>
#include <string.h>

static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)(v >> 8);
}

uint8_t bms_telemetry_pack(const bms_data_t *d, uint8_t seq, uint8_t *buf)
{
    int32_t cur = d->meas.current_ma;
    if (cur >  32767) cur =  32767;
    if (cur < -32768) cur = -32768;

    buf[0] = (uint8_t)BMS_NODE_ID;
    buf[1] = seq;
    for (int i = 0; i < BMS_NUM_CELLS; i++) {
        put16(&buf[2 + 2 * i], d->meas.cell_mv[i]);
    }
    put16(&buf[10], (uint16_t)(int16_t)cur);
    put16(&buf[12], (uint16_t)d->meas.temp_dc);
    buf[14] = (uint8_t)(d->soc_pct + 0.5f);
    buf[15] = (uint8_t)d->state;
    buf[16] = d->faults;
    buf[17] = d->bal_mask;
    return BMS_FRAME_LEN;
}

int bms_telemetry_json(const bms_data_t *d, char *buf, int size)
{
    return snprintf(buf, (size_t)size,
        "{\"c\":[%u,%u,%u,%u],\"v\":%u,\"i\":%ld,\"t\":%d.%d,\"soc\":%d,"
        "\"st\":%u,\"f\":%u,\"bal\":%u}\r\n",
        d->meas.cell_mv[0], d->meas.cell_mv[1], d->meas.cell_mv[2], d->meas.cell_mv[3],
        d->meas.pack_mv, (long)d->meas.current_ma,
        d->meas.temp_dc / 10, (d->meas.temp_dc < 0 ? -d->meas.temp_dc : d->meas.temp_dc) % 10,
        (int)(d->soc_pct + 0.5f), (unsigned)d->state, d->faults, d->bal_mask);
}
