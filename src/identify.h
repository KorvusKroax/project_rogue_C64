#ifndef IDENTIFY_H
#define IDENTIFY_H

#include "state.h"

// a jel magyarázatának ismert jelei (4.2.6); a leírásaik után még egy, az ismeretlen jelé („unknown character”)
#define IDENTIFIED_SYMBOL_COUNT   18
#define SYMBOL_DESCRIPTION_COUNT  (IDENTIFIED_SYMBOL_COUNT + 1)

#ifdef HAS_HELP
    // a játék `/` parancsa (4.2.6): „what do you want identified? ”, egy leütésre „'<jel>': <leírás>” (a jel a write_key_name
    // alakjában), a nagybetűre a szörny neve, ismeretlen jelre „unknown character”; ESC-re üres sáv, nincs válasz; nem visz időt
    void execute_identify_symbol_command(void);
#endif

#endif
