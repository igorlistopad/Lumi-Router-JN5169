/**
 * @file  app_start.c
 * @brief Router Initialisation
 */

#include <jendefs.h>

/* Generated */
#include "pdum_gen.h"

/* Application */
#include "app_main.h"
#include "app_pdm.h"
#include "app_router_node.h"
#include "app_uart.h"

/* SDK JN-SW-4170 */
#include "AppHardwareApi.h"
#include "bdb_api.h"
#include "dbg.h"
#include "dbg_uart.h"
#include "pwrm.h"
#include "zps_nwk_pub.h"

#ifndef TRACE_APP
#define TRACE_APP FALSE
#endif

PRIVATE void APP_vInitialise(void);
#if TRACE_APP
PRIVATE void APP_vExtendedStatusCallback(ZPS_teExtendedStatus eExtendedStatus);
#endif

extern void *_stack_low_water_mark;

/**
 * @brief Entry point for application from a cold start.
 * @note  Called in SDK JN-SW-4170
 */
PUBLIC void vAppMain(void)
{
#ifdef DEBUG_ENABLED
    /* Initialise the selected debug UART at 115200 baud. */
    DBG_vUartInit(DEBUG_UART_PORT, DBG_E_UART_BAUD_RATE_115200);
#endif

    DBG_vPrintf(TRACE_APP, "*** Initialising Lumi Router ***\n");

    /* Initialise the stack overflow exception to trigger if the end of the
     * stack is reached. See the linker command file to adjust the allocated
     * stack size. */
    vAHI_SetStackOverflow(TRUE, (uint32)&_stack_low_water_mark);

    DBG_vPrintf(TRACE_APP, "APP: Initialising hardware\n");
    APP_vSetUpHardware();

    DBG_vPrintf(TRACE_APP, "APP: Initialising resources\n");
    APP_vInitResources();

    DBG_vPrintf(TRACE_APP, "APP: Initialising application\n");
    APP_vInitialise();

    DBG_vPrintf(TRACE_APP, "APP: Starting BDB\n");
    BDB_vStart();

    DBG_vPrintf(TRACE_APP, "APP: Entering main loop\n");
    APP_vMainLoop();
}

/**
 * @brief   Power manager callback.
 * @details Called to allow the application to register sleep and wake callbacks.
 * @note    Called in SDK JN-SW-4170
 */
PUBLIC void vAppRegisterPWRMCallbacks(void)
{
    /* nothing to register as device does not sleep */
}

/**
 * @brief Initialises ZigBee stack, hardware and application.
 */
PRIVATE void APP_vInitialise(void)
{
    /* Initialise Protocol Data Unit Manager */
    PDUM_vInit();

    /* Initialise Power Manager even on non-sleeping nodes as it allows the
     * device to doze when in the idle task */
    PWRM_vInit(E_AHI_SLEEP_OSCON_RAMON);

    /* Initialise the Persistent Data Manager. */
    APP_PDM_bInitialise();

#if SERIAL_COMMANDS
    /* Initialise the UART peripheral */
    UART_vInit();
#endif

#if TRACE_APP
    /* Register a callback function for extended error handling */
    ZPS_vExtendedStatusSetCallback(APP_vExtendedStatusCallback);
#endif

    /* Initialise application */
    APP_vInitialiseRouter();

#if TRACE_PDM
    /* Print PDM usage after application initialisation. */
    APP_PDM_vPrintSegmentUsage();
#endif
}

#if TRACE_APP
/**
 * @brief Callback from stack on extended error situations.
 */
PRIVATE void APP_vExtendedStatusCallback(ZPS_teExtendedStatus eExtendedStatus)
{
    DBG_vPrintf(TRACE_APP, "ZPS: Extended error status=%02x\n", eExtendedStatus);
}
#endif
