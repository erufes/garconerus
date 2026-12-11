#ifndef TTE_H
#define TTE_H
/**
 * @file     tte.h
 * @brief    Time Triggered Kernel
 * @version  V1.0
 * @date     23/01/2016
 *
 * @note     Direct access to registers
 * @note     No library except CMSIS is used
 *
 *
 ******************************************************************************/

/**
 * @brief TTE API
 *
 */
//@{
void Task_Init(void);
int Task_Add(void (*task)(void), int period, int delay);
void Task_Dispatch(void);
void     Task_Update(void);
//@}
#endif
