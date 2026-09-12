/*/                        Klog.c
Создан для отображения логов при запуске системы и приложений
/*/
#include "inc/vga.h"
#include "inc/klog.h"
#include "inc/types.h"

const char* INITMESSG = "[\033[32m INIT \033[0m]";
const char* WARNMESSG = "[\033[33m WARN \033[0m]";
const char* ERRMESSG  = "[\033[31m ERROR \033[0m]";
const char* INFOMESSG = "[\033[33m INFO \033[0m]";

int klog(int TypeLog, const char* Messg){
        if (TypeLog == 0){ // Init
                kprintf("%s%s", INITMESSG, Messg);
        }
        else if (TypeLog == 1){ // Warning
                kprintf("%s%s", WARNMESSG, Messg);
        }
        else if (TypeLog == 2){ // Error
                kprintf("%s%s", ERRMESSG, Messg);
        }
        else if (TypeLog == 3){ // Info
                kprintf("%s%s", INFOMESSG, Messg);
        }
        else{ // неизвестный тип логов, klog вернет -1 как код ошибки
                kprintf("Unkown log type! skip");
                return -1;
        }
        if (Messg == NULL || *Messg == '\0') {
                kprintf("Missing log message");
                return -2;
        }
}
