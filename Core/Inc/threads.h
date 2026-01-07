#ifndef THREADS_H
#define THREADS_H
/* Thread fonksiyonları */
extern void UsbRxThread(void *argument);
extern void UsbTxThread(void *argument);
#ifdef IWDG_ENABLE
extern void SupervisorThread(void *argument);
#endif
#define EXPECTED_TASKS 2
#endif
