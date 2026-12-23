/**
 * @file  app_main.c
 * @brief Application main
 */

#include <jendefs.h>

/* Application */
#include "app_device_temperature.h"
#include "app_green_power.h"
#include "app_main.h"
#include "app_router_node.h"
#include "app_serial_commands.h"
#include "app_zcl_task.h"

/* SDK JN-SW-4170 */
#include "AppHardwareApi.h"
#include "ZQueue.h"
#include "ZTimer.h"
#include "bdb_api.h"
#include "mac_vs_sap.h"
#include "portmacro.h"
#include "pwrm.h"
#include "zps_apl_af.h"

#define APP_ZTIMER_STORAGE   4
#define BDB_QUEUE_SIZE       3
#define TIMER_QUEUE_SIZE     8
#define MLME_QUEUE_SIZE      10
#define MCPS_QUEUE_SIZE      24
#define MCPS_DCFM_QUEUE_SIZE 8
#define RX_QUEUE_SIZE        64

PUBLIC uint8 u8TimerTick;
PUBLIC uint8 u8TimerNetworkRetry;
PUBLIC uint8 u8TimerDeviceTemperature;
PUBLIC uint8 u8TimerGreenPowerTick;
PUBLIC tszQueue APP_msgBdbEvents;
PUBLIC tszQueue APP_msgSerialRx;

PRIVATE ZTIMER_tsTimer asTimers[APP_ZTIMER_STORAGE + BDB_ZTIMER_STORAGE];
PRIVATE BDB_tsZpsAfEvent asBdbEvent[BDB_QUEUE_SIZE];
PRIVATE zps_tsTimeEvent asTimeEvent[TIMER_QUEUE_SIZE];
PRIVATE MAC_tsMlmeVsDcfmInd asMacMlmeVsDcfmInd[MLME_QUEUE_SIZE];
PRIVATE MAC_tsMcpsVsDcfmInd asMacMcpsDcfmInd[MCPS_QUEUE_SIZE];
PRIVATE MAC_tsMcpsVsCfmData asMacMcpsDcfm[MCPS_DCFM_QUEUE_SIZE];
PRIVATE uint8 au8RxBuffer[RX_QUEUE_SIZE];

extern void zps_taskZPS(void);

/**
 * @brief Main application loop
 */
PUBLIC void APP_vMainLoop(void)
{
    while (TRUE) {
        /* Drives the ZigBee PRO stack — processes MAC queues,
         * routes packets and generates BDB events */
        zps_taskZPS();

        /* Processes BDB event queue */
        bdb_taskBDB();

        /* Dispatches expired software-timer callbacks */
        ZTIMER_vTask();

#if SERIAL_COMMANDS
        /* Processes serial Rx message queue */
        APP_vProcessSerialRx();
#endif

        /* Reload the watchdog after one complete pass of cooperative processing.
         * If this loop stops making progress, the watchdog resets the device. */
        vAHI_WatchdogRestart();

        /* Suspends CPU operation when the system is idle or puts the device to
         * sleep if there are no activities in progress */
        PWRM_vManagePower();
    }
}

/**
 * @brief Set up hardware interrupts
 */
PUBLIC void APP_vSetUpHardware(void)
{
    TARGET_INITIALISE();
    SET_IPL(0);
    portENABLE_INTERRUPTS();
}

/**
 * @brief Initialise resources (timers, queues etc)
 */
PUBLIC void APP_vInitResources(void)
{
    /* Initialise the Z timer module */
    ZTIMER_eInit(asTimers, sizeof(asTimers) / sizeof(ZTIMER_tsTimer));

    /* Create Z timers */
    ZTIMER_eOpen(&u8TimerTick, APP_cbTimerZclTick, NULL, ZTIMER_FLAG_PREVENT_SLEEP);
    ZTIMER_eOpen(&u8TimerNetworkRetry, APP_cbTimerNetworkRetry, NULL, ZTIMER_FLAG_PREVENT_SLEEP);
    ZTIMER_eOpen(&u8TimerDeviceTemperature, APP_cbTimerDeviceTemperatureUpdate, NULL, ZTIMER_FLAG_PREVENT_SLEEP);
    ZTIMER_eOpen(&u8TimerGreenPowerTick, APP_cbTimerGreenPowerTick, NULL, ZTIMER_FLAG_PREVENT_SLEEP);

    /* Create all the queues */
    ZQ_vQueueCreate(&APP_msgBdbEvents, BDB_QUEUE_SIZE, sizeof(BDB_tsZpsAfEvent), (uint8 *)asBdbEvent);
    ZQ_vQueueCreate(&zps_TimeEvents, TIMER_QUEUE_SIZE, sizeof(zps_tsTimeEvent), (uint8 *)asTimeEvent);
    ZQ_vQueueCreate(&zps_msgMlmeDcfmInd, MLME_QUEUE_SIZE, sizeof(MAC_tsMlmeVsDcfmInd), (uint8 *)asMacMlmeVsDcfmInd);
    ZQ_vQueueCreate(&zps_msgMcpsDcfmInd, MCPS_QUEUE_SIZE, sizeof(MAC_tsMcpsVsDcfmInd), (uint8 *)asMacMcpsDcfmInd);
    ZQ_vQueueCreate(&zps_msgMcpsDcfm, MCPS_DCFM_QUEUE_SIZE, sizeof(MAC_tsMcpsVsCfmData), (uint8 *)asMacMcpsDcfm);
    ZQ_vQueueCreate(&APP_msgSerialRx, RX_QUEUE_SIZE, sizeof(uint8), (uint8 *)au8RxBuffer);
}
