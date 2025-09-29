#ifndef __ERROR_H
#define __ERROR_H
/******************************************************************************
*  调试信息输出
******************************************************************************/
//#include "console.h"

/* 
*  一般调试输出
*/
#ifdef PL_DEBUG
#define DEBUG_VAR(...)		UARTprintf(__VA_ARGS__)
#define DEBUG_MSG(...)  	UARTprintf(__VA_ARGS__)
#else
#define DEBUG_VAR(...)
#define DEBUG_MSG(...)
#endif /* APPDEBUGON */

/* 
*  警告输出,致命错误
*/
#ifdef USE_FULL_ASSERT
extern void __error__(char *,unsigned long);

#define ASSERT(expr) {                                      \
                         if(!(expr))                        \
                         {                                  \
                             __error__(__FILE__, __LINE__); \
                         }                                  \
                     }
#else
#define ASSERT(expr)
#endif

#endif  /* SYS_ERROR_H */
