#pragma once

#if defined(BOARD_IS_ELECROW_ROTARY_21)
void elecrowInitPanel();
void elecrowInitEncoder();
bool elecrowButtonDown();
int elecrowTakeSteps();
#endif
