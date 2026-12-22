"""A címképernyő képének tömörítése: egy PNG-ből (img/rogue_logo.png) a build/title_picture.c, a title fájlba kerül (src/title_picture.h).

Használat: python pack_title_picture.py <kép.png> <kimenet.c>

- csak akkor készül el újra a kimenet, ha a kép vagy ez a program újabb nála
- a kép 320 képpont széles, a magassága 8 többszöröse (karaktersorok), és két színű: fekete és egy másik szín; a fekete (vagy az
  átlátszó) a háttér, a másik szín a C64-en a szöveg színe lesz (a PNG-beli árnyalata nem számít)
- a kép utolsó képpontsora üres, mert abban a sorban vált a C64 a szöveges képernyőre (src/title_picture.c)
- a C64 bitképének sorrendjében (karaktersoronként, cellánként 8 bájt, a bal szélső képpont a felső bit) tömörít, a
  src/title_picture.h kódjaival: szó szerinti szakasz, nullák sora, és másolás a már kibontottból (legfeljebb 256 bájttal korábbról);
  a szakaszok sorozata a legrövidebb kimenetet adja (dinamikus programozás)
- a kimenet ellenőrzi, hogy a src/title_picture.h-ban a kép magassága és a kódok ugyanazok; a tesztprogramoknak a kibontott kép
  ellenőrzőösszegét is tartalmazza
- a tömörített adatot visszabontva ellenőrzi, és csak akkor ír, ha minden bájt egyezik
- hibával leáll, ha a PNG-t nem tudja olvasni (csak 8 bites, a palettás és a szürke 1, 2, 4 és 8 bites, nem váltott soros PNG-t ismer),
  vagy ha a kép a fentieknek nem felel meg

A konzolra írt üzenetek ékezet nélküliek, mint a build.bat-éi, mert átirányított kimenetnél a konzol kódlapja nem mindig UTF-8.
"""

import os
import struct
import sys
import zlib

PICTURE_WIDTH = 320
CELL_SIZE = 8

# a kódok, mint a src/title_picture.h-ban
LITERAL_CODE = 0x00
ZERO_RUN_CODE = 0x40
COPY_CODE = 0x80
LITERAL_LENGTH_MAX = ZERO_RUN_CODE - LITERAL_CODE
ZERO_RUN_LENGTH_MAX = COPY_CODE - ZERO_RUN_CODE
COPY_LENGTH_MIN = 2
COPY_LENGTH_MAX = 0x100 - COPY_CODE + COPY_LENGTH_MIN - 1
COPY_OFFSET_MAX = 256

BYTES_PER_ROW = 16
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"


class PictureError(Exception):
    pass


def read_png(path):
    """A kép képpontjai soronként, (r, g, b, a) négyesekként."""
    with open(path, "rb") as file:
        data = file.read()
    if not data.startswith(PNG_SIGNATURE):
        raise PictureError(f"{path}: nem PNG")

    position = len(PNG_SIGNATURE)
    header = None
    palette = []
    transparency = b""
    compressed = bytearray()
    while position < len(data):
        length, kind = struct.unpack(">I4s", data[position:position + 8])
        body = data[position + 8:position + 8 + length]
        position += 12 + length
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", body)
        elif kind == b"PLTE":
            palette = [tuple(body[i:i + 3]) for i in range(0, len(body), 3)]
        elif kind == b"tRNS":
            transparency = body
        elif kind == b"IDAT":
            compressed += body
        elif kind == b"IEND":
            break
    if header is None:
        raise PictureError(f"{path}: nincs IHDR")

    width, height, bit_depth, color_type, _, _, interlace = header
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(color_type)
    if channels is None or interlace != 0:
        raise PictureError(f"{path}: ismeretlen PNG-fajta (szintipus {color_type}, valtott soros: {interlace})")
    if bit_depth != 8 and not (color_type in (0, 3) and bit_depth in (1, 2, 4)):
        raise PictureError(f"{path}: {bit_depth} bites PNG nem olvashato ({color_type}. szintipus)")

    row_bits = width * channels * bit_depth
    row_size = (row_bits + 7) // 8
    pixel_size = max(1, channels * bit_depth // 8)
    raw = zlib.decompress(bytes(compressed))
    rows = []
    previous = bytearray(row_size)
    for y in range(height):
        start = y * (row_size + 1)
        filter_type = raw[start]
        row = bytearray(raw[start + 1:start + 1 + row_size])
        for i in range(row_size):
            left = row[i - pixel_size] if i >= pixel_size else 0
            up = previous[i]
            up_left = previous[i - pixel_size] if i >= pixel_size else 0
            if filter_type == 1:
                row[i] = (row[i] + left) & 0xff
            elif filter_type == 2:
                row[i] = (row[i] + up) & 0xff
            elif filter_type == 3:
                row[i] = (row[i] + (left + up) // 2) & 0xff
            elif filter_type == 4:
                estimate = left + up - up_left
                distances = (abs(estimate - left), abs(estimate - up), abs(estimate - up_left))
                predictor = (left, up, up_left)[distances.index(min(distances))]
                row[i] = (row[i] + predictor) & 0xff
            elif filter_type != 0:
                raise PictureError(f"{path}: ismeretlen sorszuro ({filter_type})")
        rows.append(row)
        previous = row

    pixels = []
    for row in rows:
        if bit_depth < 8:
            per_byte = 8 // bit_depth
            mask = (1 << bit_depth) - 1
            values = [(row[x // per_byte] >> (8 - bit_depth * (x % per_byte + 1))) & mask for x in range(width)]
        else:
            values = None
        line = []
        for x in range(width):
            if color_type == 3:
                index = values[x] if values else row[x]
                if index >= len(palette):
                    raise PictureError(f"{path}: a palettaban nincs {index}. szin")
                alpha = transparency[index] if index < len(transparency) else 255
                line.append(palette[index] + (alpha,))
            elif color_type == 0:
                value = values[x] if values else row[x]
                grey = value * 255 // ((1 << bit_depth) - 1)
                line.append((grey, grey, grey, 255))
            elif color_type == 4:
                line.append((row[2 * x], row[2 * x], row[2 * x], row[2 * x + 1]))
            elif color_type == 2:
                line.append(tuple(row[3 * x:3 * x + 3]) + (255,))
            else:
                line.append(tuple(row[4 * x:4 * x + 4]))
        pixels.append(line)
    return width, height, pixels


def get_lit_pixels(path, width, height, pixels):
    """A világító képpontok soronként (igaz/hamis); a fekete és az átlátszó a háttér, a többi képpont egyetlen színű lehet."""
    if width != PICTURE_WIDTH or height == 0 or height % CELL_SIZE != 0:
        raise PictureError(f"{path}: a kep {width}x{height} kepponts, {PICTURE_WIDTH} szeles kell, a magassaga 8 tobbszorose")
    colors = set()
    lit = []
    for line in pixels:
        lit_line = []
        for red, green, blue, alpha in line:
            is_lit = alpha != 0 and (red, green, blue) != (0, 0, 0)
            if is_lit:
                colors.add((red, green, blue))
            lit_line.append(is_lit)
        lit.append(lit_line)
    if len(colors) > 1:
        raise PictureError(f"{path}: a kepen a feketen kivul {len(colors)} szin van, csak egy lehet")
    if any(lit[-1]):
        raise PictureError(f"{path}: a kep utolso keppontsora nem ures (ott valt a C64 a szoveges kepernyore)")
    return lit


def convert_to_bitmap(lit):
    """A C64 bitképének bájtjai: karaktersoronként, cellánként 8 bájt, a cella sorai felülről, a bal szélső képpont a felső bit."""
    bitmap = bytearray()
    for cell_row in range(len(lit) // CELL_SIZE):
        for cell_column in range(PICTURE_WIDTH // CELL_SIZE):
            for line in range(CELL_SIZE):
                row = lit[cell_row * CELL_SIZE + line]
                value = 0
                for bit in range(CELL_SIZE):
                    if row[cell_column * CELL_SIZE + bit]:
                        value |= 0x80 >> bit
                bitmap.append(value)
    return bytes(bitmap)


def pack(bitmap):
    """A legrövidebb szakaszsorozat: minden helyről a hátralévő rész legkisebb tömörített mérete, hátulról számolva."""
    size = len(bitmap)
    cost = [0] * (size + 1)
    choice = [None] * (size + 1)
    for position in range(size - 1, -1, -1):
        best = None
        for length in range(1, min(LITERAL_LENGTH_MAX, size - position) + 1):
            candidate = 1 + length + cost[position + length]
            if best is None or candidate < best:
                best, choice[position] = candidate, ("literal", length)
        length = 0
        while position + length < size and bitmap[position + length] == 0 and length < ZERO_RUN_LENGTH_MAX:
            length += 1
            candidate = 1 + cost[position + length]
            if candidate < best:
                best, choice[position] = candidate, ("zeros", length)
        # a leghosszabb egyezés; rövidebb része ugyanonnan másolható
        longest, longest_offset = 0, 0
        for offset in range(1, min(position, COPY_OFFSET_MAX) + 1):
            length = 0
            while (position + length < size and length < COPY_LENGTH_MAX and
                   bitmap[position + length] == bitmap[position + length - offset]):
                length += 1
            if length > longest:
                longest, longest_offset = length, offset
        for length in range(COPY_LENGTH_MIN, longest + 1):
            candidate = 2 + cost[position + length]
            if candidate < best:
                best, choice[position] = candidate, ("copy", length, longest_offset)
        cost[position] = best

    packed = bytearray()
    position = 0
    while position < size:
        step = choice[position]
        if step[0] == "literal":
            packed.append(LITERAL_CODE + step[1] - 1)
            packed += bitmap[position:position + step[1]]
        elif step[0] == "zeros":
            packed.append(ZERO_RUN_CODE + step[1] - 1)
        else:
            packed.append(COPY_CODE + step[1] - COPY_LENGTH_MIN)
            packed.append(step[2] - 1)
        position += step[1]
    return bytes(packed)


def unpack(packed, size):
    """Mint a src/title_picture.c unpack_title_picture-je."""
    bitmap = bytearray()
    position = 0
    while len(bitmap) < size:
        code = packed[position]
        position += 1
        if code < ZERO_RUN_CODE:
            count = code - LITERAL_CODE + 1
            bitmap += packed[position:position + count]
            position += count
        elif code < COPY_CODE:
            bitmap += bytes(code - ZERO_RUN_CODE + 1)
        else:
            count = code - COPY_CODE + COPY_LENGTH_MIN
            source = len(bitmap) - packed[position] - 1
            position += 1
            for _ in range(count):
                bitmap.append(bitmap[source])
                source += 1
    if len(bitmap) != size or position != len(packed):
        raise PictureError("a visszabontas nem a kep vegen ert veget")
    return bytes(bitmap)


def calculate_checksum(bitmap):
    """Az alsó bájt a bájtok összege, a felső a részösszegeké, mindkettő 8 biten (title_picture.h)."""
    total = 0
    total_of_totals = 0
    for value in bitmap:
        total = (total + value) & 0xff
        total_of_totals = (total_of_totals + total) & 0xff
    return total_of_totals << 8 | total


def build_output_lines(picture_path, row_count, packed, checksum):
    name = picture_path.replace("\\", "/")
    lines = [
        f"// a címképernyő képe tömörítve (src/title_picture.h): a pack_title_picture.py készíti a képből ({name}), kézzel nem szerkesztendő",
        '#include "../src/title_picture.h"',
        "",
        f"#if TITLE_PICTURE_ROW_COUNT != {row_count}",
        f'    #error "a kép ({name}) {row_count} karaktersor magas, a TITLE_PICTURE_ROW_COUNT ettől eltér (src/title_picture.h)"',
        "#endif",
        f"#if TITLE_PICTURE_LITERAL_CODE != 0x{LITERAL_CODE:02x} || TITLE_PICTURE_ZERO_RUN_CODE != 0x{ZERO_RUN_CODE:02x} || \\",
        f"    TITLE_PICTURE_COPY_CODE != 0x{COPY_CODE:02x} || TITLE_PICTURE_COPY_LENGTH_MIN != {COPY_LENGTH_MIN}",
        '    #error "a src/title_picture.h kódjai eltérnek a pack_title_picture.py-éitől"',
        "#endif",
        "",
        "#pragma data(title_data)",
        "",
        "const uint8_t title_picture_packed[] = {",
    ]
    for start in range(0, len(packed), BYTES_PER_ROW):
        lines.append("    " + " ".join(f"0x{value:02x}," for value in packed[start:start + BYTES_PER_ROW]))
    lines += [
        "};",
        "",
        "#pragma data(data)",
        "",
        "#ifdef DEVMODE",
        f"    const uint16_t title_picture_checksum = 0x{checksum:04x};",
        "#endif",
    ]
    return lines


def is_output_up_to_date(picture_path, output_path):
    if not os.path.exists(output_path):
        return False
    output_time = os.path.getmtime(output_path)
    return output_time > os.path.getmtime(picture_path) and output_time > os.path.getmtime(os.path.abspath(__file__))


def main():
    if len(sys.argv) != 3:
        raise PictureError("hasznalat: pack_title_picture.py <kep.png> <kimenet.c>")
    picture_path = sys.argv[1]
    output_path = sys.argv[2]

    if is_output_up_to_date(picture_path, output_path):
        return

    width, height, pixels = read_png(picture_path)
    bitmap = convert_to_bitmap(get_lit_pixels(picture_path, width, height, pixels))
    packed = pack(bitmap)
    if unpack(packed, len(bitmap)) != bitmap:
        raise PictureError("a visszabontott kep nem egyezik")

    temporary_path = output_path + ".tmp"
    with open(temporary_path, "w", encoding="utf-8") as file:
        file.write("\n".join(build_output_lines(picture_path, height // CELL_SIZE, packed, calculate_checksum(bitmap))) + "\n")
    os.replace(temporary_path, output_path)

    print(f"Cimkep tomoritve: {len(bitmap)} -> {len(packed)} bajt")


if __name__ == "__main__":
    try:
        main()
    except PictureError as error:
        print(f"HIBA: {error}", file=sys.stderr)
        sys.exit(1)
