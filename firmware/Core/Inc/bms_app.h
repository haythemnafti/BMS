#ifndef BMS_APP_H
#define BMS_APP_H

#include "bms_types.h"

void BMS_Init(void);
void BMS_Process(void);          /* à appeler dans while(1) */
void BMS_Tick1ms(void);          /* appelé par HAL_SYSTICK_Callback */
const bms_data_t *BMS_GetData(void);

#endif
