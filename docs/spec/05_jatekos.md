# 5. Játékos

## 5.1 Kezdés
```
init_player():
  str = 16; str_max = 16; exp = 0; lvl = 1; arm = 10; dmg = "1x4"; hpt = maxhp = 12
  flags = ISRUN                  // ébren kezd (J1)
  food_left = HUNGERTIME (1300)
  pack (ebben a sorrendben kerülnek a csomagba, így ezek a betűik):
    a) 1 adag étel (food ration)
    b) Ring mail:  arm = 7 - 1 = 6, ISKNOW, viselve
    c) Mace:       hplus = +1, dplus = +1, ISKNOW, kézben
    d) Short bow:  hplus = +1, dplus = 0, ISKNOW
    e) Arrows:     count = rnd(15) + 25 (25..39), ISKNOW, ISMANY
```

## 5.2 Szintlépés
```
add_exp(amount):
  exp += amount
  new_lvl = 1 + count(xp_next[i] <= exp)  // hány küszöböt ért el
  if new_lvl > lvl:
     hp_gain = ROLL(new_lvl - lvl, 10)    // szintenként 1d10 HP
     maxhp += hp_gain; hpt += hp_gain
     lvl = new_lvl; msg "welcome to level %d"
```

```
xp_next[] = { 10, 20, 40, 80, 160, 320, 640, 1300, 2600, 5200, 13000, 26000,
              50000, 100000, 200000, 400000, 800000, 2000000, 4000000, 8000000 }
// szint = 1 + (hány küszöböt ért el az exp); max. 21. szint
```

Szintcsökkenés (Wraith): `lvl -= 1`, és az `exp` az új szint alsó küszöbére áll (`xp_next[lvl-2]`, 1. szinten 0); részletesen [6.7](06_szornyek.md#67-speciális-támadások-sikeres-találat-után-ha-nincs-iscanc) (J2).

## 5.3 HP regeneráció
```
player_regen():
  regen_counter++
  if lvl < 8:
     if regen_counter + 2*lvl > 20: hpt += 1; regen_counter = 0
  else:
     if regen_counter >= 3: hpt += rnd(lvl-7)+1; regen_counter = 0
  for each hand with Regeneration ring: hpt += 1; regen_counter = 0
  hpt = min(hpt, maxhp)
// regen_counter = 0 még: a játékos és a szörny minden támadásánál (7.1; dobás, varázslövedék és sugár is) és a sárkány lángjánál (6.6);
// más HP-változás (bájital, csapda, szintlépés) nem nullázza
```
Regenerációs gyűrűvel a számláló minden körben nullázódik, így az alap-regeneráció elmarad, és a gyűrű kezenként pontosan +1 HP-t ad körönként. A HP-változást az eredeti a levágás előtt nézte, ezért teli HP mellett is nullázódik a számláló, amikor a regeneráció adna.

## 5.4 Éhség
```
hunger():  // minden körben, alvás/ájulás alatt is
  old_state = hungry_state
  if food_left <= 0:
     if food_left-- < -850: death("starvation")  // ≤0 alatt fix 1/kör fogy, a gyűrűk és az amulett nem számít
     if turns_unable_to_act == 0 and rnd(5) == 0:   // 20% ájulás, ha épp nem ájult
        turns_unable_to_act += rnd(8) + 4; hungry_state = 3 (FAINT)
        player.ISRUN = false                     // ájult: a szörnyek +4-gyel találnak (J1)
        "you feel too weak from lack of food. You faint"
  else:
     food_before = food_left
     food_left -= ring_eat(LEFT) + ring_eat(RIGHT) + 1 - (has_amulet ? 1 : 0)
     if food_left > STOMACH_SIZE: food_left = STOMACH_SIZE   // a fogyás negatív is lehet (J47)
     if food_left < 150 and food_before >= 150: hungry_state = 2 (WEAK);   "you are starting to feel weak"
     else if food_left < 300 and food_before >= 300: hungry_state = 1 (HUNGRY); "you are starting to get hungry"
  if hungry_state != old_state:
     futás, ismétlés, 'f'-harc megszakad         // az ISRUN-hoz nem nyúl (J1)

ring_eat(hand):  // a kézen lévő gyűrű étel/kör értéke (8.6 tábla) szerint; üres kéz: 0
  +k → k;  −k → (rnd(k)==0 ? 1 : 0);  0 → 0;  slow digestion → (rnd(2)==0 ? -1 : 0)
```
- A „Faint” állapot csak az első ájuláskor kapcsol be, addig `food_left ≤ 0` mellett is „Weak” látszik.
- **A player ISRUN jelentése:** a játékos cselekvőképességét a `turns_unable_to_act` számláló kezeli, az ISRUN-nak egyetlen hatása, hogy **ISRUN nélküli védekezőre a támadó +4 találati bónuszt kap** ([7.1](07_harc.md#71-közelharci-találat)). A játék elején be van kapcsolva, ájuláskor, alváskor és fagyáskor törlődik, a `"you can move again"`-nel áll vissza. Így pontosan akkor hiányzik, amikor `turns_unable_to_act > 0`, és nem kell külön tárolni.

> **C64-javítás (J1):** a játékos ISRUN-ja csak tényleges alvás, ájulás és fagyás alatt hiányzik: a játék elején be van kapcsolva, és az éhség okozta ájulás minden alkalommal törli (az elsőnél és a későbbieknél is). Az éhség-állapotváltás csak a futást, az ismétlést és az `f`-harcot szakítja meg. *Eredetileg* három esetben is ISRUN nélkül maradt a játékos, bár nem aludt, és a szörnyek a következő alvás/ájulás/fagyás végéig +4-gyel találtak:
> - a játékos ISRUN nélkül kezdett, mert csak a „you can move again” kapcsolta be;
> - minden éhség-állapotváltás (Hungry, Weak, Faint) törölte, egy „Hungry” üzenet után is;
> - a gyorsítás-ájulás `rnd(8)` köre 0 is lehetett: ilyenkor is törlődött, de alvás híján vissza sem kapcsolt.
>
> Az első kettő a játékidő nagy részét lefedte, így az eredetiben a szörnyek többnyire +4-gyel találtak. A javítás ezért érezhetően könnyít: a cselekvőképes játékost minden szörny általában 20 százalékponttal ritkábban találja el. Például az 1. szintű kestrel a kezdő páncélú játékost 55% helyett 35%-kal.

```
eat():
  if food_left < 0: food_left = 0
  food_left = min(food_left + rnd(400) + 1100, STOMACH_SIZE)  // STOMACH_SIZE = 2000
  hungry_state = OK
  if food.which == FRUIT: "my, that was a yummy <fruit>"      // food: a megevett tárgy
  else if rnd(100) > 70: exp++; "yuk, this food tastes awful"; szintlépés-ellenőrzés
  else: "yum, that tasted good"
```
A gyümölcs nem evéskor dől el: az étel tárgy generálásakor 10% eséllyel gyümölcs (`which = 1`), 90% food ration ([8.1](08_targyak.md#81-generálás)). A gyümölcs alapneve „slime-mold” (a `fruit` opcióval átnevezhető).

> **C64-javítás (J47):** a körönkénti fogyás sem viheti az ételt `STOMACH_SIZE` fölé, így a `food_left` legfeljebb 2000. A fogyás negatív is lehet: amulettel és egy slow digestion gyűrűvel (50% eséllyel −1) az étel körönként átlagosan 0,5-tel, két ilyen gyűrűvel 1-gyel nő. *Eredetileg* a határt csak az evés figyelte: az étel így 2000 fölé nőhetett, és ilyenkor az evés 2000-re csökkentette. A C64 16 bites `food_left`-je ráadásul két gyűrűvel kb. 31 000 kör után túlcsordult volna, és a jóllakott játékos a következő körben éhen halt volna.

## 5.5 Effektív páncél (védekezéskor)
```
player_armor():
  armor_value = cur_armor ? cur_armor.arm : 10
  for each Protection ring: armor_value -= ring.arm
  return armor_value
// a státuszsor is ezt mutatja (3.3, J11); eredetileg ott a gyűrűk nélküli érték látszott
```

## 5.6 Erő
```
// a str a játékos saját ereje, gyűrűk nélkül; az add strength gyűrű felhúzása és levétele nem változtatja meg (J42)
player_str():  // a gyűrűkkel együtt számolt erő: ezzel számol a harc, és ezt mutatja a státuszsor (3.3)
  return clamp(str + (a viselt add strength gyűrűk mod-jai), 3, 31)
add_str(strength, amount): strength += amount; strength = clamp(strength, 3, 31)
chg_str(amount):
  add_str(str, amount)
  if str > str_max: str_max = str      // a maximum is a gyűrűk nélküli erő
restore strength (bájital): str = str_max
```
A harci táblák (`str_plus`, `add_dam`) a `player_str()` értékével indexelnek (index = erő, 0..31):
```
str_plus[] = { -7,-6,-5,-4,-3,-2,-1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3 }
add_dam[]  = { -7,-6,-5,-4,-3,-2,-1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 3, 3, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6 }
```

> **C64-javítás (J42):** az add strength gyűrű bónusza nem épül be a tárolt erőbe, a harc és a státuszsor a gyűrűkkel együtt számolja (`player_str`), így a felhúzás és a levétel a 3-as és a 31-es határon is pontosan visszaállítja az erőt. *Eredetileg* a felhúzás `chg_str(+mod)`-dal, a levétel `chg_str(−mod)`-dal változtatta a `str`-t, és ha közben a 3..31 határ levágta, az erő elveszett vagy nőtt: 31-es erőnél egy +2-es gyűrű felhúzva 31-et adott, levéve 29-et; 3-as erőnél a −1-es gyűrű levétele (remove curse után) 4-et. Ugyanezért a `chg_str` a maximumhoz és a restore strength a visszaállításhoz a viselt gyűrűk modját levonta, majd visszaadta, ami a határon szintén torzított.
