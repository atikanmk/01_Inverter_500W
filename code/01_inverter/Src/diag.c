/**
 ********************************************************************************
 * @file    diag.c
 * @author  Atikan
 * @date    2026-11-22
 * @brief   Diagnostic fault flag implementation.
 ********************************************************************************
 */

#include "diag.h"

/************************************
 * INCLUDES
 ************************************/

/************************************
 * PRIVATE MACROS AND DEFINES
 ************************************/
/* Fault flags are written from ISR and main context; mask IRQ briefly. */
#define DIAG_ENTER_CRITICAL(save) \
    __asm volatile ("mrs %0, primask\n\tcpsid i" : "=r" (save) :: "memory")
#define DIAG_EXIT_CRITICAL(save) \
    __asm volatile ("msr primask, %0" :: "r" (save) : "memory")

/************************************
 * STATIC VARIABLES
 ************************************/
/* Faults currently present. */
static volatile u4 u4sg_diag_active;
/* Faults that occurred since the last clear (sticky). */
static volatile u4 u4sg_diag_latched;
static volatile u4 u4sg_diag_tick_1ms;

/************************************
 * FUNCTIONS
 ************************************/
/**
 * @fn     eng_diag_init
 * @id     DIAG-001
 * @brief  Initialize the diagnostic module and clear all fault flags
 * @return Diagnostic initialization status
 */
EN_COM_STS_T eng_diag_init(void)
{
    vdg_diag_clear_all();
    u4sg_diag_tick_1ms = 0u;

    return EN_COM_STS_OK;
}

/**
 * @fn     eng_diag_1ms
 * @id     DIAG-002
 * @brief  Execute the 1 millisecond diagnostic task
 * @return Diagnostic task status
 */
EN_COM_STS_T eng_diag_1ms(void)
{
    u4sg_diag_tick_1ms++;

    /* Add periodic fault checks here. */

    return EN_COM_STS_OK;
}

/**
 * @fn     vdg_diag_set_fault
 * @id     DIAG-003
 * @brief  Set fault flags as active and latched
 * @param  u4t_fault_mask Fault bits to set
 * @return None
 */
void vdg_diag_set_fault(u4 u4t_fault_mask)
{
    u4 u4t_primask;

    DIAG_ENTER_CRITICAL(u4t_primask);
    u4sg_diag_active |= u4t_fault_mask;
    u4sg_diag_latched |= u4t_fault_mask;
    DIAG_EXIT_CRITICAL(u4t_primask);
}

/**
 * @fn     vdg_diag_clear_fault
 * @id     DIAG-004
 * @brief  Clear fault flags from the active and latched masks
 * @param  u4t_fault_mask Fault bits to clear
 * @return None
 */
void vdg_diag_clear_fault(u4 u4t_fault_mask)
{
    u4 u4t_primask;

    DIAG_ENTER_CRITICAL(u4t_primask);
    u4sg_diag_active &= ~u4t_fault_mask;
    u4sg_diag_latched &= ~u4t_fault_mask;
    DIAG_EXIT_CRITICAL(u4t_primask);
}

/**
 * @fn     vdg_diag_clear_all
 * @id     DIAG-005
 * @brief  Clear all fault flags
 * @return None
 */
void vdg_diag_clear_all(void)
{
    vdg_diag_clear_fault(0xFFFFFFFFu);
}

/**
 * @fn     u4g_diag_get_active
 * @id     DIAG-006
 * @brief  Get the faults currently present
 * @return Active fault mask
 */
u4 u4g_diag_get_active(void)
{
    return u4sg_diag_active;
}

/**
 * @fn     u4g_diag_get_latched
 * @id     DIAG-007
 * @brief  Get the faults latched since the last clear
 * @return Latched fault mask
 */
u4 u4g_diag_get_latched(void)
{
    return u4sg_diag_latched;
}

/**
 * @fn     u1g_diag_is_fault
 * @id     DIAG-008
 * @brief  Check whether any fault is latched
 * @return 1 when any fault is latched, otherwise 0
 */
u1 u1g_diag_is_fault(void)
{
    return (u4sg_diag_latched != DIAG_FAULT_NONE) ? 1u : 0u;
}
