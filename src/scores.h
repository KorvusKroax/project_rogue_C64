#ifndef SCORES_H
#define SCORES_H

#include <stdint.h>

#include "score_file.h"

// a ranglista szabályai (4.3); a játékban a scores fájlban van (screen_module.h), a tesztprogramokban a fő régióban
#ifdef HAS_SCORES

#define NO_SCORE_ENTRY  UINT8_MAX               // az insert_score_entry eredménye, ha a bejegyzés nem került fel

uint32_t get_score_entry_score(const struct ScoreEntry *entry);

// az entry a scores-ba a 4.3 szerint: pontszám szerint csökkenő sorrendben, az ugyanannyi pontos meglévők mögé; felkerül, ha
// nagyobb valamelyik meglévőnél, vagy ha a lista nincs tele, és a pontszám nagyobb 0-nál; tele listánál az utolsó esik ki;
// névenként (pontos egyezés) egy nem-győztes bejegyzés: ha a névnek van legalább ugyanannyi pontos nem-győztese, az új
// nem-győztes nem kerül fel, ha az új jobb, a régi esik ki (az utolsó helyett); a győzelmek korlátlanul, a névtől függetlenül;
// az új bejegyzés indexét adja, vagy NO_SCORE_ENTRY-t
uint8_t insert_score_entry(const struct ScoreEntry *entry);

// a ranglista kiírása (4.3) üres képernyőre, a 0. sortól: a fejléc két sora, utána bejegyzésenként „%2d %5d %s: %s on level %d”,
// halálnál „ by <halálok>”, és „.”; ami nem fér el 40 oszlopban, szóhatáron törik, a folytatósor SCORE_CONTINUATION_INDENT
// szóközzel beljebb; ha egy bejegyzés nem fér el a 0..23. sorban, a 24. sorban TEXT_PRESS_SPACE, szóközre új oldal a 0. sortól
// (egy bejegyzés nem törik két oldalra); a highlighted_index. bejegyzés (NO_SCORE_ENTRY: egyik sem) inverzen, a sora szövegének
// végéig, a behúzás nélkül; a végén is a 24. sorban TEXT_PRESS_SPACE, és szóközre tér vissza
#define SCORE_CONTINUATION_INDENT  9
void show_scores(uint8_t highlighted_index);

// a játék vége után, a TEXT_PRESS_SPACE-re várás után (4.3, 10.10): a ranglista beolvasása, a game_result bejegyzése a játékos
// nevével (a pontszám legfeljebb SCORE_MAX), és ha felkerült, a visszaírás, de csak ha a beolvasás sikerült vagy a fájl hiányzott;
// a beolvasás vagy az írás hibájánál az üzenet a sávban marad, a 24. sorban TEXT_PRESS_SPACE, és szóközre vár; utána a lista,
// az új bejegyzés kiemelve (show_scores)
void show_scores_after_game(void);

// a címképernyő `S` pontja (4.3): a ranglista beolvasása és kiírása, kiemelés nélkül; a beolvasás hibájánál az üzenet a sávban
// marad, a 24. sorban TEXT_PRESS_SPACE, és szóközre vár, utána a lista (üres)
void show_saved_scores(void);

#endif

#endif
