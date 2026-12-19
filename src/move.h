#ifndef MOVE_H
#define MOVE_H

#include <stdint.h>
#include <stdbool.h>

// a lépés a from mezőről a szomszédos to mezőre a sarkok miatt megengedett-e: átlósan csak akkor, ha a sarok mindkét mezője járható
// (így ajtóra átlósan sem lehet lépni, sem róla le); egyenesen mindig
bool is_diagonal_step_allowed(uint8_t from_x, uint8_t from_y, uint8_t to_x, uint8_t to_y);

// a játékos lépése a step_x, step_y irányba (-1, 0, 1); a medvecsapdában minden lépése csak a számlálóját csökkenti („you are still
// stuck in the bear trap”), de időbe kerül; fogva tartva csak a flytrapot támadhatja meg, más lépése helyben marad, de időbe kerül,
// kivéve, ha a lépés rejtett csapdát fed fel; a rejtett csapda a lépésnél felfedődik (a szörny alatt és lebegve nem), és a csapda a
// rálépéskor elsül (trigger_trap); tárgyra lépve a futás megáll, és a tárgyat felveszi (lebegve nem); igaz, ha időt vitt;
// zavarodottan 80% eséllyel egy véletlen szomszédos mezőre lép, és az f-harc véget ér (J37): szörnyre ekkor nem lép (az álcázott
// xerocot megtámadja); ha nem léphet oda, helyben marad, nem telik idő, és a futás is véget ér
bool move_player(int8_t step_x, int8_t step_y);

// ugyanez az `m` parancsnak: tárgyra lépve nem veszi fel, csak kiírja („you moved onto <név>”; lebegve ezt sem)
bool move_player_without_pickup(int8_t step_x, int8_t step_y);

// futás a step_x, step_y irányba: az indítás nem visz időt, a lépéseket a take_run_step teszi meg;
// az óvatos (CTRL) futás az első lépés után minden lépés előtt megáll, ha valami érdekes van a játékos mellett; vakon indítva végig
// sima futás
void start_running(int8_t step_x, int8_t step_y, bool is_careful);
void stop_running(void);
bool is_running(void);

// a futás következő lépése, a kanyarkövetéssel (vakon nem); ha nem sikerül, vagy az óvatos futás előtte megáll, a futás véget ér;
// igaz, ha időt vitt
bool take_run_step(void);

// kanyarkövetés (follow_passages): ha az x, y F_PASS mezőről a step_x, step_y irányú ortogonális lépés falba (kőzetbe, a pálya szélén túlra) ütközne,
// és a két oldalirány közül pontosan az egyikben ajtó vagy nem rejtett folyosó-mező van, a step_x, step_y arra fordul; igaz, ha befordult
bool find_passage_turn(uint8_t x, uint8_t y, int8_t *step_x, int8_t *step_y);

// az x, y mezőn álló, step_x, step_y irányba futó játékos mellett, a látható mezők közül a hátsó oldalt kihagyva:
// ortogonálisan ajtó, ortogonálisan egynél több folyosó-mező, vagy bármi, ami nem padló, fal, kőzet, folyosó vagy ajtó;
// szörnyérzékeléssel a láthatatlan szörny is, a hátsó oldalon is
bool is_something_interesting_beside(uint8_t x, uint8_t y, int8_t step_x, int8_t step_y);

// teleport (8.3): a játékos egy véletlen nem fantom szoba járható, szörny nélküli mezőjére kerül, akár ugyanoda; más szobába kerülve
// kilép a régiből és belép az újba, különben körülnéz; a nézőablak követi; a lépcsőre érkezve a lépcső látott (J40); a tárgyat nem
// veszi fel; a fogás, a medvecsapda, a futás és az ismétlés véget ér, és az előre leütött billentyűk elvesznek
void teleport_player(void);

#endif
