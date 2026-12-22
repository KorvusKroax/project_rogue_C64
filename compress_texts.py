"""A szövegek tömörítése bájtpár-kódolással: a src/texts.c-ből a build/texts.c, ezt fordítja a build.bat a src/texts.c helyett.

Használat: python compress_texts.py <forrás> <kimenet>

- csak akkor készül el újra a kimenet, ha a forrás vagy ez a program újabb nála
- a leggyakoribb szomszédos bájtpárok egy-egy kódot kapnak a 128-255 közül (legfeljebb 128 pár); a pár tagja betű vagy egy
  korábban kiosztott pár kódja lehet (egymásba ágyazott párok), legfeljebb PAIR_DEPTH_MAX mélységig, mert a kibontó ennyi
  félretett bájtot tud tárolni; egyenlő gyakoriságnál a kisebb értékű pár kap előbb kódot, így a kimenet ugyanabból a forrásból
  mindig ugyanaz
- a párok táblája (text_pairs) a kimenet végén, a texts szakaszban; a kibontás a copy_text dolga (src/platform/platform.c)
- hibával leáll, ha a forrásban valamit nem ismer fel, vagy ha egy szövegben 128-255 közötti (vagy 0) bájt van
- a kiírt fájlt visszaolvasva és visszabontva ellenőrzi, és csak akkor marad meg, ha minden szöveg betűre egyezik

A konzolra írt üzenetek ékezet nélküliek, mint a build.bat-éi, mert átirányított kimenetnél a konzol kódlapja nem mindig UTF-8.
"""

import os
import re
import sys
from dataclasses import dataclass

PAIR_FIRST_CODE = 128
PAIR_COUNT_MAX = 128
PAIRS_PER_ROW = 16
PAIR_DEPTH_MAX = 5         # a pár legnagyobb mélysége; a TEXT_PAIR_DEPTH_MAX-szal (src/texts.h) egyezik
PLACEHOLDER = "@"           # a szövegliterál helye a sor kódrészében (C-kódban nem fordul elő)
SOURCE_INCLUDE = '#include "texts.h"'
OUTPUT_INCLUDE = '#include "../src/texts.h"'
PAIRS_TABLE_START = "const char text_pairs[][2] = {"

# a sor kódrésze, a szövegliterálok helyén @ jellel, a szélein a szóközök nélkül; ezek közül valamelyiknek kell lennie
KNOWN_LINE_PATTERNS = [re.compile(pattern) for pattern in (
    r"^$",
    r"^#pragma\b.*$",
    r"^void texts_section_start, texts_section_end;$",
    r"^(static )?const char text_\w+\[\] = @;$",
    r"^const char \*const text_\w+\[\w+\] = \{ (@|text_\w+)(, (@|text_\w+))* \};$",
    r"^const char \*const text_\w+\[\w+\] = \{$",
    r"^(@|text_\w+),( (@|text_\w+),)*$",
    r"^\};$",
)]


class CompressionError(Exception):
    pass


@dataclass
class SourceLine:
    pieces: list        # a kódrészek, eggyel több, mint a szövegliterál
    literals: list      # a szövegliterálok bájtjai
    comment: str        # a sor végi megjegyzés
    template: str       # a kódrész a szövegliterálok helyén @ jellel


def split_source_line(line, where, max_byte):
    pieces = []
    literals = []
    piece = []
    comment = ""
    i = 0
    while i < len(line):
        if line.startswith("//", i):
            comment = line[i:]
            break
        if line[i] != '"':
            piece.append(line[i])
            i += 1
            continue

        data = []
        is_closed = False
        i += 1
        while i < len(line):
            character = line[i]
            if character == '"':
                is_closed = True
                i += 1
                break
            if character != "\\":
                data.append(ord(character))
                i += 1
                continue
            i += 1
            if i >= len(line):
                break
            octal = re.match(r"[0-7]{1,3}", line[i:])      # oktális: legfeljebb 3 jegy
            if octal:
                data.append(int(octal.group(), 8))
                i += len(octal.group())
            elif line[i] in "\"'\\":
                data.append(ord(line[i]))
                i += 1
            else:
                raise CompressionError(f"{where}: ismeretlen escape: \\{line[i]}")
        if not is_closed:
            raise CompressionError(f"{where}: lezaratlan szoveg")
        for byte in data:
            if not 1 <= byte <= max_byte:
                raise CompressionError(f"{where}: a szovegben {byte} erteku bajt van (megengedett: 1-{max_byte})")
        pieces.append("".join(piece))
        piece = []
        literals.append(data)
    pieces.append("".join(piece))

    return SourceLine(pieces, literals, comment, PLACEHOLDER.join(pieces).strip())


def is_known_line(template):
    return any(pattern.match(template) for pattern in KNOWN_LINE_PATTERNS)


def format_literal(data):
    """A bájtok C-szövegliterálként; ami nem sima kiírható jel, az mindig 3 jegyű oktális, hogy egy utána álló számjegy ne
    olvadjon bele."""
    characters = []
    for byte in data:
        if 32 <= byte <= 126 and byte not in (ord('"'), ord("\\")):
            characters.append(chr(byte))
        else:
            characters.append(f"\\{byte:03o}")
    return '"' + "".join(characters) + '"'


def get_depth(byte, depths):
    """A bájt mélysége: a betűé 0, a páré a depths-ben (a kód - PAIR_FIRST_CODE sorrendjében)."""
    return depths[byte - PAIR_FIRST_CODE] if byte >= PAIR_FIRST_CODE else 0


def count_pairs(texts, depths):
    """A szomszédos párok előfordulása átfedés nélkül (az "aaa"-ban az "aa" csak egyszer számít); a PAIR_DEPTH_MAX-nál mélyebb
    pár nem számít."""
    counts = {}
    for text in texts:
        last_counted = None
        for i in range(len(text) - 1):
            pair = (text[i], text[i + 1])
            if 1 + max(get_depth(pair[0], depths), get_depth(pair[1], depths)) > PAIR_DEPTH_MAX:
                continue
            if last_counted == (pair, i - 1):
                continue
            counts[pair] = counts.get(pair, 0) + 1
            last_counted = (pair, i)
    return counts


def replace_pair(text, pair, code):
    i = 0
    while i + 1 < len(text):
        if (text[i], text[i + 1]) == pair:
            text[i] = code
            del text[i + 1]
        i += 1


def assign_pairs(texts):
    """A párok kiosztása: a texts a szövegek bájtjainak listái, ezeket helyben tömöríti; a párok listáját adja vissza."""
    pairs = []
    depths = []
    while len(pairs) < PAIR_COUNT_MAX:
        counts = count_pairs(texts, depths)
        if not counts:
            break
        best_pair = min(counts, key=lambda pair: (-counts[pair], pair))
        # egy pár a táblában 2 bájt, ezért csak a legalább három előfordulás nyer
        if counts[best_pair] <= 2:
            break
        code = PAIR_FIRST_CODE + len(pairs)
        for text in texts:
            replace_pair(text, best_pair, code)
        pairs.append(best_pair)
        depths.append(1 + max(get_depth(best_pair[0], depths), get_depth(best_pair[1], depths)))
    return pairs


def check_output(path, source_texts):
    """A kiírt fájl visszaolvasva: a szövegliterálok és a párok táblája; minden szöveg kibontva betűre egyezik-e a forráséval."""
    texts = []
    pairs = []
    is_in_pairs_table = False
    with open(path, encoding="utf-8") as file:
        for line_number, line in enumerate(file.read().splitlines(), 1):
            where = f"{path}({line_number})"
            if line.strip() == OUTPUT_INCLUDE:
                continue
            parts = split_source_line(line, where, 255)
            if parts.template == PAIRS_TABLE_START:
                is_in_pairs_table = True
                continue
            if not is_known_line(parts.template):
                raise CompressionError(f"{where}: a kimenetben ismeretlen sor: {line}")
            if is_in_pairs_table:
                pairs.extend(parts.literals)
                if parts.template == "};":
                    is_in_pairs_table = False
            else:
                texts.extend(parts.literals)

    # a pár tagja betű vagy egy korábbi pár; a mélysége legfeljebb PAIR_DEPTH_MAX
    depths = []
    for index, pair in enumerate(pairs):
        if len(pair) != 2 or pair[0] >= PAIR_FIRST_CODE + index or pair[1] >= PAIR_FIRST_CODE + index:
            raise CompressionError(f"{path}: hibas par a tablaban")
        depths.append(1 + max(get_depth(pair[0], depths), get_depth(pair[1], depths)))
        if depths[-1] > PAIR_DEPTH_MAX:
            raise CompressionError(f"{path}: tul mely par a tablaban")

    def expand(byte):
        if byte < PAIR_FIRST_CODE:
            return [byte]
        first, second = pairs[byte - PAIR_FIRST_CODE]
        return expand(first) + expand(second)

    if len(texts) != len(source_texts):
        raise CompressionError(f"{path}: {len(texts)} szoveg a forras {len(source_texts)} szovege helyett")
    for number, (text, source) in enumerate(zip(texts, source_texts), 1):
        expanded = []
        for byte in text:
            if byte < PAIR_FIRST_CODE:
                expanded.append(byte)
                continue
            index = byte - PAIR_FIRST_CODE
            if index >= len(pairs):
                raise CompressionError(f"{path}: a {number}. szovegben nem letezo par: {byte}")
            expanded.extend(expand(byte))
        if expanded != source:
            raise CompressionError(f"{path}: a {number}. szoveg visszabontva nem egyezik a forrassal")


def is_output_up_to_date(source_path, output_path):
    if not os.path.exists(output_path):
        return False
    output_time = os.path.getmtime(output_path)
    return output_time > os.path.getmtime(source_path) and output_time > os.path.getmtime(os.path.abspath(__file__))


def read_source(source_path):
    """A forrás sorai (az #include sor helyén None, mert helyette a kimenet saját #include sora áll) és a szövegei."""
    lines = []
    texts = []
    has_include = False
    with open(source_path, encoding="utf-8") as file:
        for line_number, line in enumerate(file.read().splitlines(), 1):
            if line.strip() == SOURCE_INCLUDE:
                has_include = True
                lines.append(None)
                continue
            where = f"{source_path}({line_number})"
            parts = split_source_line(line, where, PAIR_FIRST_CODE - 1)
            if not is_known_line(parts.template):
                raise CompressionError(f"{where}: ismeretlen sor: {line}")
            lines.append(parts)
            texts.extend(parts.literals)
    if not has_include:
        raise CompressionError(f"{source_path}: nincs benne {SOURCE_INCLUDE}")
    return lines, texts


def build_output_lines(source_path, source_lines, texts, pairs):
    """A forrás sorai a tömörített szövegekkel, a végén a párok táblája."""
    output = [
        f"// a {source_path.replace(os.sep, '/')} tömörített változata; a compress_texts.py generálja, kézzel ne szerkeszd",
        OUTPUT_INCLUDE,
    ]
    remaining_texts = iter(texts)
    for parts in source_lines:
        if parts is None:
            continue
        line = []
        for piece in parts.pieces[:-1]:
            line.append(piece)
            line.append(format_literal(next(remaining_texts)))
        line.append(parts.pieces[-1])
        line.append(parts.comment)
        output.append("".join(line))

    output.append("")
    output.append(f"// a párok, a kód - {PAIR_FIRST_CODE} sorrendjében")
    output.append(PAIRS_TABLE_START)
    for row_start in range(0, len(pairs), PAIRS_PER_ROW):
        row = pairs[row_start:row_start + PAIRS_PER_ROW]
        entries = " ".join(format_literal(pair) + "," for pair in row)
        first_code = PAIR_FIRST_CODE + row_start
        output.append(f"    {entries}    // {first_code}-{first_code + len(row) - 1}")
    output.append("};")
    return output


def main():
    if len(sys.argv) != 3:
        raise CompressionError("hasznalat: compress_texts.py <forras> <kimenet>")
    source_path = sys.argv[1]
    output_path = sys.argv[2]

    if is_output_up_to_date(source_path, output_path):
        return

    source_lines, source_texts = read_source(source_path)
    texts = [list(text) for text in source_texts]
    pairs = assign_pairs(texts)
    if not pairs:
        raise CompressionError(f"{source_path}: egyetlen par sem jott ki")

    temporary_path = output_path + ".tmp"
    with open(temporary_path, "w", encoding="utf-8") as file:
        file.write("\n".join(build_output_lines(source_path, source_lines, texts, pairs)) + "\n")
    check_output(temporary_path, source_texts)
    os.replace(temporary_path, output_path)

    original_size = sum(len(text) + 1 for text in source_texts)
    compressed_size = sum(len(text) + 1 for text in texts)
    print(f"Szovegek tomoritve: {original_size} -> {compressed_size} bajt, "
          f"es a parok tablaja {2 * len(pairs)} bajt ({len(pairs)} par)")


if __name__ == "__main__":
    try:
        main()
    except CompressionError as error:
        print(f"HIBA: {error}", file=sys.stderr)
        sys.exit(1)
