/**
 ********************************************************************************
 * @file    diag.h
 * @author  Atikan
 * @date    2026-11-22
 * @brief   Diagnostic fault flag interface.
 ********************************************************************************
 */

#ifndef DIAG_H
#define DIAG_H

/************************************
 * INCLUDES
 ************************************/
#include <stdint.h>
#include "com.h"

#ifdef __cplusplus
extern "C" {
#endif

/************************************
 * MACROS AND DEFINES
 ************************************/
/* Fault flag bits (one bit per fault, held in a 32-bit mask). */
#define DIAG_FAULT_NONE          0x00000000u
#define DIAG_FAULT_OVER_CURRENT  (1u << 0)
#define DIAG_FAULT_OVER_VOLTAGE  (1u << 1)
#define DIAG_FAULT_UNDER_VOLTAGE (1u << 2)
#define DIAG_FAULT_OVER_TEMP     (1u << 3)
#define DIAG_FAULT_HALL_INVALID  (1u << 4)
#define DIAG_FAULT_OVER_SPEED    (1u << 5)
#define DIAG_FAULT_TASK_OVERRUN  (1u << 6)

/************************************
 * TYPEDEFS
 ************************************/

/************************************
 * EXTERN VARIABLES
 ************************************/

/************************************
 * FUNCTION PROTOTYPES
 ************************************/
EN_COM_STS_T eng_diag_init(void);
EN_COM_STS_T eng_diag_1ms(void);
void vdg_diag_set_fault(u4 u4t_fault_mask);
void vdg_diag_clear_fault(u4 u4t_fault_mask);
void vdg_diag_clear_all(void);
u4 u4g_diag_get_active(void);
u4 u4g_diag_get_latched(void);
u1 u1g_diag_is_fault(void);

#ifdef __cplusplus
}
#endif

#endif /* DIAG_H */
