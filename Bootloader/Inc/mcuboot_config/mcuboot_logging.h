#ifndef MCUBOOT_LOGGING_H
#define MCUBOOT_LOGGING_H

/*
 * Logging is switched off. To enable it, define MCUBOOT_LOG_LEVEL and map
 * the macros below to your own print function (e.g. printf over USART).
 */
#define MCUBOOT_LOG_LEVEL_OFF     0
#define MCUBOOT_LOG_LEVEL_ERROR   1
#define MCUBOOT_LOG_LEVEL_WARNING 2
#define MCUBOOT_LOG_LEVEL_INFO    3
#define MCUBOOT_LOG_LEVEL_DEBUG   4

#define MCUBOOT_LOG_LEVEL MCUBOOT_LOG_LEVEL_OFF

#define MCUBOOT_LOG_ERR(...) ((void)0)
#define MCUBOOT_LOG_WRN(...) ((void)0)
#define MCUBOOT_LOG_INF(...) ((void)0)
#define MCUBOOT_LOG_DBG(...) ((void)0)

#define MCUBOOT_LOG_MODULE_DECLARE(...)
#define MCUBOOT_LOG_MODULE_REGISTER(...)

#endif /* MCUBOOT_LOGGING_H */
