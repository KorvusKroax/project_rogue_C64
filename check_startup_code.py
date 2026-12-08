"""Az indítókód ellenőrzése: a startup_code szakaszba (src/platform/startup_code.h) csak az induláskor futó függvény hívhat.

Használat: python check_startup_code.py <program.asm> <program.map>

- a szakasz a játékállapot-blokk helyén van, és az első játék előkészítése felülírja; ha a játék később hívna bele (pl. egy -Oo
  által kiemelt, közös kódrészbe), a program összeomlana
- a szakasz határai a .map szakaszsorából ("a060 - a0f5 : DATA, startup_code"), a függvényeinek kezdőcíme a szimbólumsoraiból
  (a kiemelt kódrészek, $outline#N, nem függvények); a szimbólumsorok előtt "--:" áll, ha a programnak vannak overlay-fájljai,
  különben semmi
- hiba: a szakaszon kívüli ugró utasítás (JSR, JMP, feltételes ugrás), amelynek a célja a szakaszban van, kivéve, ha a main vagy a
  tesztprogramok init_test_program-ja egy szakaszbeli függvény elejét hívja; az adatolvasás és -írás a szakasz címein a
  játékállapot, az nem hiba
- a függvénycímek betöltése (pl. egy megszakításvektorba) a listában nem ismerhető fel, ezért szakaszbeli függvény címét nem
  szabad venni (startup_code.h)
- a képernyőmodul fájljainak sorai (a cím előtt az overlay száma, pl. "02:a0e2") a saját kódjukra ugranak, ezeket kihagyja; a
  modulok ugyanott vannak, ahol az indítókód, ezért a modul függvényeinek elejére (.map: "02:a060 - a229 : show_death_screen,
  NATIVE_CODE:death_code") ugrás nem hiba: akkor a modul van betöltve; ha egy ilyen cím egy indítókódbeli cím is, az ugrást a lista
  alapján nem lehet megkülönböztetni
- ha a programban nincs indítókód, nincs mit ellenőrizni

A konzolra írt üzenetek ékezet nélküliek, mint a build.bat-éi.
"""

import re
import sys

SECTION_LINE = re.compile(r"^([0-9a-f]{4}) - ([0-9a-f]{4}) : DATA, startup_code$")
SYMBOL_LINE = re.compile(r"^(?:--:)?([0-9a-f]{4}) - [0-9a-f]{4} : ([^,]+), NATIVE_CODE:startup_code$")
MODULE_SYMBOL_LINE = re.compile(r"^[0-9a-f]{2}:([0-9a-f]{4}) - [0-9a-f]{4} : ([^,]+), NATIVE_CODE:")
FUNCTION_LABEL = re.compile(r"^([A-Za-z_$][\w@#$]*): ;")
INSTRUCTION_LINE = re.compile(r"^([0-9a-f]{4}) : (?:[0-9a-f_]{2} ){3}([A-Z]{3}) \$([0-9a-f]{4})")
JUMP_MNEMONICS = {"JSR", "JMP", "BCC", "BCS", "BEQ", "BNE", "BMI", "BPL", "BVC", "BVS"}
STARTUP_CALLERS = {"main", "init_test_program"}


# a szakasz határai, a függvényeinek kezdőcímei és a képernyőmodulok függvényeinek kezdőcímei
def read_section(map_path):
    start = end = None
    entries = set()
    module_entries = set()
    with open(map_path, encoding="latin-1") as map_file:
        for line in map_file:
            line = line.rstrip("\r\n")
            match = SECTION_LINE.match(line)
            if match:
                start, end = int(match.group(1), 16), int(match.group(2), 16)
                continue
            match = SYMBOL_LINE.match(line)
            if match and not match.group(2).startswith("$outline"):
                entries.add(int(match.group(1), 16))
                continue
            match = MODULE_SYMBOL_LINE.match(line)
            if match and not match.group(2).startswith("$outline"):
                module_entries.add(int(match.group(1), 16))
    return start, end, entries, module_entries


def find_violations(asm_path, start, end, entries, module_entries):
    violations = []
    function = ""
    with open(asm_path, encoding="latin-1") as asm_file:
        for line in asm_file:
            line = line.rstrip("\r\n")
            label = FUNCTION_LABEL.match(line)
            if label:
                function = label.group(1)
                continue
            match = INSTRUCTION_LINE.match(line)
            if not match or match.group(2) not in JUMP_MNEMONICS:
                continue
            address, target = int(match.group(1), 16), int(match.group(3), 16)
            if start <= address < end or not start <= target < end or target in module_entries:
                continue
            if function in STARTUP_CALLERS and match.group(2) == "JSR" and target in entries:
                continue
            violations.append(function + ": " + line)
    return violations


def main():
    if len(sys.argv) != 3:
        print("Hasznalat: python check_startup_code.py <program.asm> <program.map>")
        return 1
    asm_path, map_path = sys.argv[1], sys.argv[2]

    start, end, entries, module_entries = read_section(map_path)
    if start is None:
        return 0

    violations = find_violations(asm_path, start, end, entries, module_entries)
    if violations:
        print("HIBA: az indito kodba (startup_code, $%04X-$%04X) nem indulaskor futo kod hiv vagy ugrik:" % (start, end))
        for line in violations:
            print("  " + line)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
