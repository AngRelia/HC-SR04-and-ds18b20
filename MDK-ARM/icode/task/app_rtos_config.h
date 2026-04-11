#ifndef APP_RTOS_CONFIG_H
#define APP_RTOS_CONFIG_H

/* ================== Task Stack Size (Word) ================== */
#define KEY_TASK_STACK_SIZE        128   // Key task is lightweight
#define HCSR04_TASK_STACK_SIZE     256   // Includes float math
#define DS18B20_TASK_STACK_SIZE    256   // Includes float math
#define OLED_TASK_STACK_SIZE       256   // OLED update + printf formatting
#define ENCODER_TASK_STACK_SIZE    128   // Encoder count accumulation task
#define BUZZER_TASK_STACK_SIZE     128   // Buzzer + threshold control task

/* ================== Task Priority ========================== */
#define KEY_TASK_PRIORITY          ( tskIDLE_PRIORITY + 4 )
#define HCSR04_TASK_PRIORITY       ( tskIDLE_PRIORITY + 3 )
#define DS18B20_TASK_PRIORITY      ( tskIDLE_PRIORITY + 2 )
#define OLED_TASK_PRIORITY         ( tskIDLE_PRIORITY + 1 )
#define ENCODER_TASK_PRIORITY      ( tskIDLE_PRIORITY + 2 )
#define BUZZER_TASK_PRIORITY       ( tskIDLE_PRIORITY + 2 )

/* ================== Queue Length ============================ */
#define KEY_QUEUE_LENGTH           5     // Buffer up to 5 key events
#define HCSR04_QUEUE_LENGTH        1     // Only latest distance is needed

#endif
