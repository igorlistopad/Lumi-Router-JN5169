/**
 * @file  app_router_node.h
 * @brief Router application
 */

#ifndef APP_ROUTER_NODE_H
#define APP_ROUTER_NODE_H

#include <jendefs.h>

PUBLIC void APP_vInitialiseRouter(void);
PUBLIC void APP_cbTimerNetworkRetry(void *pvParam);
PUBLIC const char *APP_pcGetNetworkState(void);

#endif /* APP_ROUTER_NODE_H */
