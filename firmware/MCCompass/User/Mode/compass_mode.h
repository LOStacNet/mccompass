#ifndef COMPASS_H_
#define COMPASS_H_
#include "bsp.h"

#define POINT_TO_N 1 //设置是否指向北方

uint8_t CompassModeInit(void);
void CompassModeRun(void);

#endif /* COMPASS_H_ */
