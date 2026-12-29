/* Layer 2: the horizon, the road, the pit lane, the start line and the mirrors.
 * A row of each is a copy from a wider row that road_first prepares. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "view/view.h"
#include "mem/mem.h"

/* Indexes of the race's palette: tools/art/colours.py. */
#define INK_GROUND 1            /* light, dark */
#define INK_KERB 3              /* red, white */
#define INK_LINE 5
#define INK_ROAD 6              /* light, dark */
#define INK_DASH 8
#define INK_LANE 9
#define INK_WORN 10             /* the road where the wheels go, light and dark */

#define ROW 768                 /* a row of the road. Its middle is at MIDDLE */
#define MIDDLE 384
#define IN_PAGE 10

typedef struct {
    uint8_t page;
    uint16_t at;                /* in MMU1: the pixel at the left edge of a straight road */
} row_t;
BANK_ARRAY(row_t, rows, 2 * LINES);         /* dark, then light */
/* What a row of the mirrors has in each picture: twice the way, and 1 for a light row. */
#define UNKNOWN 0x7FFF
BANK_ARRAY(int16_t, mirror_way, 2 * FRAMES);
/* The rows of each picture that a car in the mirrors covers, and what its cars were. */
BANK_ARRAY(uint8_t, covered, 2 * FRAMES);
static uint16_t behind_was[2];
static uint16_t distant;                        /* the horizon's place, 512 pixels of 16 parts */
static uint16_t far_shown[2];
static const uint16_t backs_room[6] = { PIC_BACK_MOUNTAINS, PIC_BACK_PEAKS, PIC_BACK_TREES, PIC_BACK_CITY, PIC_BACK_PALMS, PIC_BACK_HILLS };
BANK_TABLE(uint16_t, backs);

/* A row that is the same on both sides of its middle: `n` pixels from `at` on. */
static void both(uint8_t *middle, uint16_t at, uint16_t n, uint8_t v)
{
    memset(middle + at, v, n);
    memset(middle - at - n, v, n);
}

/* The half width of the road in a row, to the inner side of its line. */
#define HALF(r) ((uint8_t)(((r) << 1) + 6))

static void road_row(uint8_t *p, uint8_t r, uint8_t light)
{
    uint8_t half = HALF(r), n = 1 + (r >> 2), dark = light ? 0 : 1;
    uint8_t *middle = p + MIDDLE;

    memset(p, INK_GROUND + dark, ROW);
    both(middle, half, n, INK_KERB + light);
    both(middle, 0, half, INK_ROAD + dark);
    n = half >> 2;
    both(middle, n + 1, n, INK_WORN + dark);
    n = 1 + (r >> 4);
    both(middle, half - n, n, INK_LINE);
    if (light)
        both(middle, 0, n, INK_DASH);
}

static void mirror_row(uint8_t *p, uint8_t m, uint8_t light)
{
    uint8_t half = 5 + (m << 1), dark = light ? 0 : 1;

    memset(p, INK_GROUND + dark, 256);
    p += 128;
    both(p, 0, half, INK_ROAD + dark);
    both(p, half, 1 + (m >> 2), INK_KERB + light);
    if (light)
        both(p, 0, 1, INK_DASH);
}

void *road_first(void)
{
    uint8_t n, k, r, x, size;
    uint16_t at;
    uint8_t *p;

    orig_take(0x8440, rows_near, sizeof rows_near);
    orig_take(0x8490, rows_lane, sizeof rows_lane);
    for (n = 0; n != 2 * LINES; ++n) {
        rows[n].page = PAGE_ROAD + n / IN_PAGE;
        at = (n % IN_PAGE) * ROW;
        rows[n].at = FROM + MIDDLE - 128 + at;
        ZXN_WRITE_MMU0(rows[n].page);
        r = n < LINES ? n : n - LINES;
        road_row(SP_PTR(TO + at), r, n >= LINES);
        depth[r] = (uint8_t)(26880 / (uint16_t)(r + 18));
    }
    ZXN_WRITE_MMU0(PAGE_PLAIN);
    for (k = 0; k != 2; ++k)
        for (n = 0; n != FRAMES; ++n)
            mirror_row(SP_PTR(TO + ((uint16_t)(uint8_t)(n + (k ? FRAMES : 0)) << 8)), n, k);
    memset(SP_PTR(TO + 0x1C00), INK_LANE, 256);
    /* The start line: squares that are as wide as a row is near. */
    for (n = 0; n != 2 * LINES; ++n) {
        ZXN_WRITE_MMU0(PAGE_CHEQUER + (n >> 5));
        p = SP_PTR(TO + ((uint16_t)(n & 31) << 8));
        r = n < LINES ? n : n - LINES;
        size = HALF(r) >> 3;
        k = n < LINES;
        for (x = 128, r = size; x; --x) {
            p[127 + (uint8_t)(129 - x)] = p[(uint8_t)(x - 1)] = k ? INK_LINE : 0;
            if (!--r) {
                r = size;
                k = !k;
            }
        }
    }
    windows_back();
    return 0;
}

/* Every row of the mirrors is drawn again. */
static void mirrors_first(void)
{
    uint8_t n;

    for (n = 0; n != 2 * FRAMES; ++n) {
        mirror_way[n] = UNKNOWN;
        covered[n] = 0;
    }
    behind_was[0] = behind_was[1] = 0;
}

/* 0x7AFC: the ground of a circuit is grass or sand. The original has three
 * colours for the horizon and the ground. */
void road_colours(void)
{
    uint8_t c[3], n;
    uint16_t a;

    orig_take(0x7AFC + 3 * race.circuit, c, 3);
    ZXN_NEXTREG(0x43, 0x10);
    for (n = 0; n != 2; ++n) {
        ZXN_NEXTREGA(0x40, INK_GROUND + n);
        ZXN_NEXTREGA(0x41, (c[2] & 7) == 6 ? n ? 0xD5 : 0xF9 : n ? 0x50 : 0x74);
    }
    ZXN_NEXTREG(0x43, 0x00);
    /* 0x7ADC: the horizon. Its picture is 2K of the original's bank 4. */
    orig_take(0x7ADC + (race.circuit << 1), &a, 2);
    pic_get(backs[(uint8_t)((uint8_t)(a >> 8) >> 3) & 7], &back_pic);
    distant = 0;
    far_shown[0] = far_shown[1] = 0xFFFF;
    mirrors_first();
}

/* The way of each row of the road and the mirrors, between those of the last two
 * passes. */
void road_make(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    push ix
    ld ix,_way
    ld hl,_was                  ; both start with their edges
    ld de,_now
    ld b,62                     ; the rows of the road, then of the mirrors
make_next:
    push bc
    ld a,(de)
    inc de
    push de
    ld e,(hl)
    inc hl
    push hl
    sub a,e
    ld c,a                      ; the difference
    ld a,e
    add a,a
    ld l,a
    sbc a,a
    ld h,a                      ; hl = twice the old edge
    ld a,(_part)
    ld d,a
    ld a,c
    or a,a
    jp m,make_less
    ld e,a
    mul d,e
    ex de,hl
    add hl,hl
    ld a,h
    ex de,hl
    add hl,a
    jr make_put
make_less:
    neg
    ld e,a
    mul d,e
    ex de,hl
    add hl,hl
    ld a,h
    ex de,hl
    ld e,a
    ld d,0
    or a,a
    sbc hl,de
make_put:
    ld (ix+0),l
    ld (ix+1),h
    inc ix
    inc ix
    pop hl
    pop de
    pop bc
    djnz make_next
    pop ix
    ret
__endasm;
}
/* The same in C:
void road_make(void)
{
    uint8_t r;
    int8_t a, d;

    for (r = 0; r != LINES + FRAMES; ++r) {
        a = was.edge[r];
        d = now.edge[r] - a;
        way[r] = 2 * a + (d < 0 ? -((-d * part) >> 7) : (d * part) >> 7);
    }
}
*/

/* The horizon goes to its place by an eighth of the way in each picture. */
void horizon_draw(void)
{
    uint16_t want = (uint16_t)race.horizon << 6, x, n, at;
    int16_t d = (int16_t)((want - distant) << 3) >> 3;
    uint8_t y, k = base == SPO_PAGE_L2;
    pic_t *p = &back_pic;

    distant = (distant + (d >> 3) + (d > 0 && d < 8)) & 0x1FFF;
    x = distant >> 4;
    if (far_shown[k] == x)
        return;
    far_shown[k] = x;
    n = x > 256 ? 512 - x : 256;
    ZXN_WRITE_MMU0(base);
    ZXN_WRITE_MMU1(p->page);
    at = FROM;
    for (y = 16; y != 32; ++y, at += 512) {
        dma_copy(at + x, TO + ((uint16_t)y << 8), n);
        if (n != 256)
            dma_copy(at, TO + ((uint16_t)y << 8) + n, 256 - n);
    }
}

/* A part of a row, from the row at `from` in MMU1, whose middle is at the
 * road's. left and right are on the screen. */
static void piece(uint8_t r, int16_t left, int16_t right, uint16_t from)
{
    if (left < 0)
        left = 0;
    if (right > 256)
        right = 256;
    if (left < right)
        dma_copy(from + left, (uint16_t)line_at(TOP + r) + left, right - left);
}

/* 0x84D3: the start line lies between two distances. */
static void line_draw(void)
{
    uint8_t n, k, last, half;
    int16_t f, middle;

    if (!was.line_on || !now.line_on)
        return;
    f = between((int16_t)was.line_far << 5, (int16_t)now.line_far << 5);
    n = (uint8_t)(f >> 5);
    if (n < 2 || n > 38)
        return;
    k = (uint8_t)f & 31;
    n = 48 - rows_near[n] - (uint8_t)((uint16_t)(uint8_t)(rows_near[n + 1] - rows_near[n]) * k >> 5);
    last = n + 1 + (n >> 3);
    for (k = 0; n < last && n < LINES; ++n, ++k) {
        half = HALF(n) - 1 - (n >> 4);
        middle = 128 - way[n];
        last = last > LINES ? LINES : last;
        ZXN_WRITE_MMU1(PAGE_CHEQUER + ((uint8_t)(n + (k & (1 + (n >> 5)) ? LINES : 0)) >> 5));
        piece(n, middle - half, middle + half, FROM + ((uint16_t)((n + (k & (1 + (n >> 5)) ? LINES : 0)) & 31) << 8) + way[n]);
    }
}

/* 0x8551 and 0x8683: a lane leaves the road on the right, and comes back. Its
 * left edge is one and a half times the half road from the middle, or less
 * where it joins the road. */
static void lane_draw(void)
{
    /* Static: the compiler reaches them faster than the stack. */
    static uint8_t r, w, b, away, v, x, n, line, page, back;
    static int8_t c;
    static uint16_t part_off, step, square;
    static int16_t left, right, side;
    static uint8_t *to;

    if (!now.pit_on)
        return;
    r = 0;
    b = LINES;
    c = 0;
    part_off = 0xFFFF;
    step = 0;
    back = now.pit_on == 0x80;
    away = was.pit_on ? (uint8_t)between(was.pit_far, now.pit_far) : now.pit_far;
    if (back) {
        if (away > 64 || away < 15)
            return;
        v = rows_lane[away];
        if (away >= 27 && v < LINES)
            r = LINES - v;
        c = (int8_t)rows_lane[away - 15];
    } else if (away > 1) {
        v = LINES - rows_lane[away];         /* wraps: a point nearer than the car */
        if (v < LINES)
            b = v;
        if (!v)
            return;
        step = 0xFFFF / v;
    }
    ZXN_WRITE_MMU1(PAGE_PLAIN);
    line = TOP + r;
    page = 0;
    for (; r != b; ++r, ++line) {
        w = HALF(r);
        side = 128 + w - way[r];
        n = w >> 1;
        if (back) {
            n = 0;
            v = LINES - r;
            left = side + (w >> 1);
            right = left + w;
            if ((int8_t)v > c) {
                v -= c;
                square = ((uint16_t)v * v) >> 3;
                left -= square;
                right -= square >> 1;
                if (left < side)
                    left = side;
            }
        } else if (step) {
            v = (uint8_t)(((uint16_t)(uint8_t)(w + n) * (uint8_t)(part_off >> 8)) >> 8);
            part_off -= step;
            left = side - w + v;
            right = left + w;
            if (left < side)
                left = side;
        } else {
            left = side + n;
            right = left + w;
        }
        if (right <= left || left > 255 || right < 1)
            continue;
        v = line >> 5;
        if (v != page) {
            page = v;
            ZXN_WRITE_MMU0(base + v);
        }
        to = SP_PTR(TO + ((uint16_t)(line & 31) << 8));
        if (left < 0)
            x = 0;
        else {
            x = (uint8_t)left;
        }
        if (right > 256)
            dma_copy(FROM + 0x1C00, (uint16_t)to + x, 256 - x);
        else {
            dma_copy(FROM + 0x1C00, (uint16_t)to + x, right - x);
            to[(uint8_t)(right - 1)] = INK_LINE;
        }
        if (left >= 0)
            to[x] = INK_LINE;
    }
}

/* The rows of the road, light or dark by their depth. The four far ones are
 * light: their stripes are too thin to be seen apart. */
static void rows_copy(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    push ix
    ld ix,_way
    ld hl,(_rows)
    ld de,_depth
    ld b,48
    ld a,(_base)
    inc a
    nextreg 0x50,a
    ld c,0                      ; the line in the page
rows_next:
    push bc
    ld a,(de)
    inc de
    push de
    ld e,a
    ld a,b
    cp a,45
    jr nc,rows_light
    ld a,(_travel)
    add a,e
    and a,64
    ld de,0
    jr z,rows_dark
rows_light:
    ld de,144                   ; 48 records on
rows_dark:
    push hl
    add hl,de
    ld a,(hl)
    nextreg 0x51,a
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld l,(ix+0)
    ld h,(ix+1)
    add hl,de
    inc ix
    inc ix
    ld a,0x7D
    out (0x6B),a
    ld a,l
    out (0x6B),a
    ld a,h
    out (0x6B),a
    xor a,a
    out (0x6B),a
    inc a
    out (0x6B),a                ; 256 bytes
    ld a,0xAD
    out (0x6B),a
    xor a,a
    out (0x6B),a
    ld a,c
    out (0x6B),a
    ld a,0xCF
    out (0x6B),a
    ld a,0x87
    out (0x6B),a
    nop
    pop hl
    inc hl
    inc hl
    inc hl
    pop de
    pop bc
    inc c
    ld a,c
    cp a,32
    jr nz,rows_page
    ld a,(_base)
    add a,2
    nextreg 0x50,a
    ld c,0
rows_page:
    dec b
    jp nz,rows_next
    pop ix
    ret
__endasm;
}
/* The same in C:
static void rows_copy(void)
{
    uint8_t r;
    const row_t *p;

    for (r = 0; r != LINES; ++r) {
        p = rows + r + (r < 4 || (uint8_t)(depth[r] + travel) & 64 ? LINES : 0);
        ZXN_WRITE_MMU1(p->page);
        dma_copy(p->at + way[r], (uint16_t)line_at(TOP + r), 256);
    }
}
*/

void road_draw(void)
{
    rows_copy();
    lane_draw();
    line_draw();
}

/* A row of a car in the mirrors: `w` pixels from `from` to the line in MMU0, at
 * place `x`. A view of 64 pixels starts at 64, and its halves are the two mirrors.
 * Seen are the places from first to left_end and from right_first to end. */
static uint8_t row_w, row_x, row_first, row_left_end, row_right_first, row_end, row_line;
static uint16_t row_from;

static void behind_row(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld hl,(_row_from)
    ld a,(_row_w)
    ld b,a
    ld a,(_row_x)
    ld c,a
    ld a,(_row_line)
    ld d,a
behind_next:
    ld a,(hl)
    inc hl
    cp a,0xE3
    jr z,behind_skip
    push hl
    ld l,85                     ; the wing, or the grey of the rest
    cp a,6
    jr nz,behind_ink
    ld l,70
behind_ink:
    ld a,(_row_first)
    ld e,a
    ld a,c
    cp a,e
    jr c,behind_out
    ld a,(_row_left_end)
    ld e,a
    ld a,c
    cp a,e
    jr c,behind_left
    ld a,(_row_right_first)
    ld e,a
    ld a,c
    cp a,e
    jr c,behind_out
    ld a,(_row_end)
    ld e,a
    ld a,c
    cp a,e
    jr nc,behind_out
    add a,128
    jr behind_put
behind_left:
    sub a,64
behind_put:
    ld e,a
    ld a,l
    ld (de),a
behind_out:
    pop hl
behind_skip:
    inc c
    djnz behind_next
    ld (_row_from),hl
    ret
__endasm;
}
/* The same in C:
static void behind_row(void)
{
    uint8_t n, x = row_x, v, *to = SP_PTR((uint16_t)row_line << 8);

    for (n = row_w; n; --n, ++x) {
        v = *(uint8_t *)SP_PTR(row_from++);
        if (v == PIC_TRANSPARENT)
            continue;
        v = v == 6 ? 70 : 85;
        if (x >= row_first && x < row_left_end)
            to[(uint8_t)(x - 64)] = v;
        else if (x >= row_right_first && x < row_end)
            to[(uint8_t)(x + 128)] = v;
    }
}
*/

/* 0xAA9E: a car behind the player, in both mirrors. */
static void behind_draw(uint8_t n, uint8_t *cover)
{
    static uint8_t v, y, h, cut;

    v = race.mirror[n] >> 1;
    if (v)
        --v;
    /* 0xAA5E: the size of the picture. */
    cut = v > 12 ? 8 : v > 10 ? 7 : v > 8 ? 6 : v > 6 ? 5 : v > 4 ? 4 : v;
    pic_get(PIC_MIRROR_SIZE0 + cut, &mirror_pic);
    row_w = (uint8_t)mirror_pic.w;
    h = (uint8_t)mirror_pic.h;
    row_x = (uint8_t)(96 + (cars[n].x >> 1) - (row_w >> 1));
    y = 14 - v - h;
    ZXN_WRITE_MMU1(mirror_pic.page);
    row_from = FROM + mirror_pic.off;
    for (; h && y < 13; --h, ++y) {
        cut = y < 8 ? 0 : y - 7;
        row_first = cut ? cut + 65 : 64;
        row_end = (uint8_t)(192 - row_first);
        row_left_end = 96 - cut;
        row_right_first = 96 + cut;
        cover[y] = 1;
        row_line = (uint8_t)((uint16_t)line_at(88 + y) >> 8);
        behind_row();
    }
}

/* 0xA8BC and 0xA9A5: a mirror is a half of a view of 64 pixels. */
void mirrors_draw(void)
{
    static uint8_t m, y, cut, left, n, at, phase, k, changed;
    static int16_t shift, place;
    static uint16_t from, to, sum;
    static int16_t *shown_way;
    static uint8_t *cover;

    phase = 212 - travel;
    k = base == SPO_PAGE_L2;
    shown_way = mirror_way + (k ? FRAMES : 0);
    cover = covered + (k ? FRAMES : 0);
    /* With the same rows and the same cars, the picture has it all. */
    sum = 0;
    for (n = 0; n != CARS; ++n)
        if (race.mirror[n] != 0xFF)
            sum = sum * 5 + ((uint16_t)race.mirror[n] << 8) + (uint8_t)cars[n].x + n + 1;
    changed = sum != behind_was[k];
    behind_was[k] = sum;
    for (m = 0; m != FRAMES - 1; ++m) {
        phase -= 12;
        place = way[LINES + m] & ~1;
        if (phase & 64)
            ++place;
        if (shown_way[m] != place) {
            shown_way[m] = place;
            cover[m] = 1;
            changed = 1;
        }
    }
    if (!changed)
        return;
    ZXN_WRITE_MMU1(PAGE_PLAIN);
    for (m = 0, y = 88; m != FRAMES - 1; ++m, ++y) {
        if (!cover[m])
            continue;
        cover[m] = 0;
        place = shown_way[m];
        shift = place >> 1;
        if (shift > 95)
            shift = 95;
        if (shift < -95)
            shift = -95;
        from = FROM + ((uint16_t)(uint8_t)(m + ((uint8_t)place & 1 ? FRAMES : 0)) << 8) + 96 + shift;
        cut = m < 8 ? 0 : m - 7;
        left = cut ? cut + 1 : 0;
        to = (uint16_t)line_at(y) + left;
        n = 32 - left - cut;
        dma_copy(from + left, to, n);
        dma_copy(from + 32 + cut, to - left + 224 + cut, n);
    }
    if (!sum)
        return;
    /* The cars behind, the farthest first. */
    for (m = 32; m; m = at) {
        at = 0;
        for (n = 0; n != CARS; ++n)
            if (race.mirror[n] < m && race.mirror[n] >= at)
                at = race.mirror[n] + 1;
        if (!at)
            return;
        --at;
        for (n = 0; n != CARS; ++n)
            if (race.mirror[n] == at)
                behind_draw(n, cover);
    }
}
