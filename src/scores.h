#ifndef SCORES_H
#define SCORES_H

#include <stdint.h>

#include "score_file.h"

// a ranglista szabályai (4.3); a játékban a title fájlban van (screen_module.h), a tesztprogramokban a fő régióban
#ifdef HAS_SCORES

#define NO_SCORE_ENTRY  UINT8_MAX               // az insert_score_entry eredménye, ha a bejegyzés nem került fel

uint32_t get_score_entry_score(const struct ScoreEntry *entry);

// az entry a scores-ba a 4.3 szerint: pontszám szerint csökkenő sorrendben, az ugyanannyi pontos meglévők mögé; felkerül, ha
// nagyobb valamelyik meglévőnél, vagy ha a lista nincs tele, és a pontszám nagyobb 0-nál; tele listánál az utolsó esik ki;
// névenként (pontos egyezés) egy nem-győztes bejegyzés: ha a névnek van legalább ugyanannyi pontos nem-győztese, az új
// nem-győztes nem kerül fel, ha az új jobb, a régi esik ki (az utolsó helyett); a győzelmek korlátlanul, a névtől függetlenül;
// az új bejegyzés indexét adja, vagy NO_SCORE_ENTRY-t
uint8_t insert_score_entry(const struct ScoreEntry *entry);

#endif

#endif
