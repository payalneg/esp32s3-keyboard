#include "keyboard_ui.h"
#include "ble_hid.h"
#include "cyrillic_font.h"
#include <Arduino.h>

KeyboardUI kbdUI;

// ---- HID Keycodes ----
#define HID_KEY_A     0x04
#define HID_KEY_B     0x05
#define HID_KEY_C     0x06
#define HID_KEY_D     0x07
#define HID_KEY_E     0x08
#define HID_KEY_F     0x09
#define HID_KEY_G     0x0A
#define HID_KEY_H     0x0B
#define HID_KEY_I     0x0C
#define HID_KEY_J     0x0D
#define HID_KEY_K     0x0E
#define HID_KEY_L     0x0F
#define HID_KEY_M     0x10
#define HID_KEY_N     0x11
#define HID_KEY_O     0x12
#define HID_KEY_P     0x13
#define HID_KEY_Q     0x14
#define HID_KEY_R     0x15
#define HID_KEY_S     0x16
#define HID_KEY_T     0x17
#define HID_KEY_U     0x18
#define HID_KEY_V     0x19
#define HID_KEY_W     0x1A
#define HID_KEY_X     0x1B
#define HID_KEY_Y     0x1C
#define HID_KEY_Z     0x1D
#define HID_KEY_1     0x1E
#define HID_KEY_2     0x1F
#define HID_KEY_3     0x20
#define HID_KEY_4     0x21
#define HID_KEY_5     0x22
#define HID_KEY_6     0x23
#define HID_KEY_7     0x24
#define HID_KEY_8     0x25
#define HID_KEY_9     0x26
#define HID_KEY_0     0x27
#define HID_KEY_ENTER    0x28
#define HID_KEY_BACKSP   0x2A
#define HID_KEY_SPACE    0x2C
#define HID_KEY_MINUS    0x2D
#define HID_KEY_EQUAL    0x2E
#define HID_KEY_LBRACK   0x2F
#define HID_KEY_RBRACK   0x30
#define HID_KEY_BSLASH   0x31
#define HID_KEY_SCOLON   0x33
#define HID_KEY_QUOTE    0x34
#define HID_KEY_COMMA    0x36
#define HID_KEY_DOT      0x37
#define HID_KEY_SLASH    0x38
#define HID_KEY_DELETE   0x4C
#define HID_KEY_ESC      0x29
#define HID_KEY_F1       0x3A
#define HID_KEY_F2       0x3B
#define HID_KEY_F3       0x3C
#define HID_KEY_F4       0x3D
#define HID_KEY_F5       0x3E
#define HID_KEY_F6       0x3F
#define HID_KEY_F7       0x40
#define HID_KEY_F8       0x41
#define HID_KEY_F9       0x42
#define HID_KEY_F10      0x43
#define HID_KEY_F11      0x44
#define HID_KEY_F12      0x45
#define HID_KEY_INSERT   0x49
#define HID_KEY_HOME     0x4A
#define HID_KEY_PGUP     0x4B
#define HID_KEY_END      0x4D
#define HID_KEY_PGDN     0x4E
#define HID_KEY_RIGHT    0x4F
#define HID_KEY_LEFT     0x50
#define HID_KEY_DOWN     0x51
#define HID_KEY_UP       0x52

// ---- Common layout constants ----
#define KH 33   // key height (reduced from 35 to fit shortcut bar)
#define KG 1    // gap
#define ROW0_Y 22
#define ROW1_Y 56
#define ROW2_Y 90
#define ROW3_Y 124

// Shortcut bar constants
#define SBAR_BTN_Y  1
#define SBAR_BTN_H  18
#define SBAR_CAD_X  90
#define SBAR_CAD_W  64
#define SBAR_ASH_X  142
#define SBAR_ASH_W  48

// Flags
#define KF_SHIFT      1
#define KF_BKSP       2
#define KF_ENTER      4
#define KF_NUMROW     8
#define KF_SPACE      16
#define KF_SHIFTED    32  // auto-apply shift modifier (for symbol keys)
#define KF_ABC        64  // return to previous alpha layout
#define KF_MOD_TOGGLE 128 // modifier toggle (hidKeycode = modifier bit)

// ========================================================================
// ---- Layout: EN keyboard (4 rows, 10+9+9+6 keys) ----
// ========================================================================
#define EN_KW 30  // English key width
#define EN_R0X(i) (5 + (i) * (EN_KW + KG))
#define EN_R1X(i) (20 + (i) * (EN_KW + KG))

static const KeyDef enKeysRow0[] = {
    { EN_R0X(0), ROW0_Y, EN_KW, KH, HID_KEY_Q, 'Q', 255, 0 },
    { EN_R0X(1), ROW0_Y, EN_KW, KH, HID_KEY_W, 'W', 255, 0 },
    { EN_R0X(2), ROW0_Y, EN_KW, KH, HID_KEY_E, 'E', 255, 0 },
    { EN_R0X(3), ROW0_Y, EN_KW, KH, HID_KEY_R, 'R', 255, 0 },
    { EN_R0X(4), ROW0_Y, EN_KW, KH, HID_KEY_T, 'T', 255, 0 },
    { EN_R0X(5), ROW0_Y, EN_KW, KH, HID_KEY_Y, 'Y', 255, 0 },
    { EN_R0X(6), ROW0_Y, EN_KW, KH, HID_KEY_U, 'U', 255, 0 },
    { EN_R0X(7), ROW0_Y, EN_KW, KH, HID_KEY_I, 'I', 255, 0 },
    { EN_R0X(8), ROW0_Y, EN_KW, KH, HID_KEY_O, 'O', 255, 0 },
    { EN_R0X(9), ROW0_Y, EN_KW, KH, HID_KEY_P, 'P', 255, 0 },
};
static const KeyDef enKeysRow1[] = {
    { EN_R1X(0), ROW1_Y, EN_KW, KH, HID_KEY_A, 'A', 255, 0 },
    { EN_R1X(1), ROW1_Y, EN_KW, KH, HID_KEY_S, 'S', 255, 0 },
    { EN_R1X(2), ROW1_Y, EN_KW, KH, HID_KEY_D, 'D', 255, 0 },
    { EN_R1X(3), ROW1_Y, EN_KW, KH, HID_KEY_F, 'F', 255, 0 },
    { EN_R1X(4), ROW1_Y, EN_KW, KH, HID_KEY_G, 'G', 255, 0 },
    { EN_R1X(5), ROW1_Y, EN_KW, KH, HID_KEY_H, 'H', 255, 0 },
    { EN_R1X(6), ROW1_Y, EN_KW, KH, HID_KEY_J, 'J', 255, 0 },
    { EN_R1X(7), ROW1_Y, EN_KW, KH, HID_KEY_K, 'K', 255, 0 },
    { EN_R1X(8), ROW1_Y, EN_KW, KH, HID_KEY_L, 'L', 255, 0 },
};
static const KeyDef enKeysRow2[] = {
    { EN_R0X(0),  ROW2_Y, EN_KW, KH, 0,              0,   255, KF_SHIFT },
    { EN_R0X(1),  ROW2_Y, EN_KW, KH, HID_KEY_Z, 'Z', 255, 0 },
    { EN_R0X(2),  ROW2_Y, EN_KW, KH, HID_KEY_X, 'X', 255, 0 },
    { EN_R0X(3),  ROW2_Y, EN_KW, KH, HID_KEY_C, 'C', 255, 0 },
    { EN_R0X(4),  ROW2_Y, EN_KW, KH, HID_KEY_V, 'V', 255, 0 },
    { EN_R0X(5),  ROW2_Y, EN_KW, KH, HID_KEY_B, 'B', 255, 0 },
    { EN_R0X(6),  ROW2_Y, EN_KW, KH, HID_KEY_N, 'N', 255, 0 },
    { EN_R0X(7),  ROW2_Y, EN_KW, KH, HID_KEY_M, 'M', 255, 0 },
    { EN_R0X(8),  ROW2_Y, 44,    KH, HID_KEY_BACKSP, 0, 255, KF_BKSP },
};
static const KeyDef enKeysRow3[] = {
    { 3,   ROW3_Y, 33,  KH, MOD_LCTRL,     0,   255, KF_MOD_TOGGLE },
    { 38,  ROW3_Y, 33,  KH, MOD_LALT,      0,   255, KF_MOD_TOGGLE },
    { 73,  ROW3_Y, 33,  KH, MOD_LGUI,      0,   255, KF_MOD_TOGGLE },
    { 108, ROW3_Y, 42,  KH, 0,             0,   255, KF_NUMROW },
    { 152, ROW3_Y, 100, KH, HID_KEY_SPACE, ' ', 255, KF_SPACE },
    { 254, ROW3_Y, 63,  KH, HID_KEY_ENTER, 0,   255, KF_ENTER },
};

// ========================================================================
// ---- Layout: RU keyboard (4 rows, 11+11+11+6 keys, all bitmap) ----
// Row 0: Й Ц У К Е Н Г Ш Щ З Х
// Row 1: Ф Ы В А П Р О Л Д Ж Э
// Row 2: ⇧ Я Ч С М И Т Ь Б Ю ⌫
// Row 3: [Ctl][Alt][Win][123][Space][Enter]
// ========================================================================
#define RU_KW 27  // Russian key width (11 keys per row)
#define RU_R0X(i) (5 + (i) * (RU_KW + KG))

// Russian key: uses cyrIdx for bitmap, hidKeycode for HID output
struct RuKeyDef {
    int16_t x, y, w, h;
    uint8_t hidKeycode;
    uint8_t cyrIdx;    // CyrIdx enum for bitmap (255 = special key)
    uint8_t flags;
};

static const RuKeyDef ruKeysRow0[] = {
    { RU_R0X(0),  ROW0_Y, RU_KW, KH, HID_KEY_Q, CYR_J,    0 }, // Й
    { RU_R0X(1),  ROW0_Y, RU_KW, KH, HID_KEY_W, CYR_TS,   0 }, // Ц
    { RU_R0X(2),  ROW0_Y, RU_KW, KH, HID_KEY_E, CYR_U,    0 }, // У
    { RU_R0X(3),  ROW0_Y, RU_KW, KH, HID_KEY_R, CYR_K,    0 }, // К
    { RU_R0X(4),  ROW0_Y, RU_KW, KH, HID_KEY_T, CYR_JE,   0 }, // Е
    { RU_R0X(5),  ROW0_Y, RU_KW, KH, HID_KEY_Y, CYR_EN,   0 }, // Н
    { RU_R0X(6),  ROW0_Y, RU_KW, KH, HID_KEY_U, CYR_G,    0 }, // Г
    { RU_R0X(7),  ROW0_Y, RU_KW, KH, HID_KEY_I, CYR_SH,   0 }, // Ш
    { RU_R0X(8),  ROW0_Y, RU_KW, KH, HID_KEY_O, CYR_SHCH, 0 }, // Щ
    { RU_R0X(9),  ROW0_Y, RU_KW, KH, HID_KEY_P, CYR_Z,    0 }, // З
    { RU_R0X(10), ROW0_Y, RU_KW, KH, HID_KEY_LBRACK, CYR_KH, 0 }, // Х
};
static const RuKeyDef ruKeysRow1[] = {
    { RU_R0X(0),  ROW1_Y, RU_KW, KH, HID_KEY_A, CYR_F,     0 }, // Ф
    { RU_R0X(1),  ROW1_Y, RU_KW, KH, HID_KEY_S, CYR_Y,     0 }, // Ы
    { RU_R0X(2),  ROW1_Y, RU_KW, KH, HID_KEY_D, CYR_VE,    0 }, // В
    { RU_R0X(3),  ROW1_Y, RU_KW, KH, HID_KEY_F, CYR_A,     0 }, // А
    { RU_R0X(4),  ROW1_Y, RU_KW, KH, HID_KEY_G, CYR_P,     0 }, // П
    { RU_R0X(5),  ROW1_Y, RU_KW, KH, HID_KEY_H, CYR_ER,    0 }, // Р
    { RU_R0X(6),  ROW1_Y, RU_KW, KH, HID_KEY_J, CYR_O,     0 }, // О
    { RU_R0X(7),  ROW1_Y, RU_KW, KH, HID_KEY_K, CYR_L,     0 }, // Л
    { RU_R0X(8),  ROW1_Y, RU_KW, KH, HID_KEY_L, CYR_D,     0 }, // Д
    { RU_R0X(9),  ROW1_Y, RU_KW, KH, HID_KEY_SCOLON, CYR_ZH, 0 }, // Ж
    { RU_R0X(10), ROW1_Y, RU_KW, KH, HID_KEY_QUOTE, CYR_E_REV, 0 }, // Э
};
// Row 2: Shift(27) + 9 letters(27 each) + Bksp(35)
#define RU_R2_START 3
#define RU_R2X(i) (RU_R2_START + (i) * (RU_KW + KG))
#define RU_BKSP_X  (RU_R2X(10))
#define RU_BKSP_W  (320 - RU_BKSP_X - 3)

static const RuKeyDef ruKeysRow2[] = {
    { RU_R2X(0), ROW2_Y, RU_KW,   KH, 0,              255,      KF_SHIFT }, // Shift
    { RU_R2X(1), ROW2_Y, RU_KW,   KH, HID_KEY_Z,      CYR_YA,   0 }, // Я
    { RU_R2X(2), ROW2_Y, RU_KW,   KH, HID_KEY_X,      CYR_CH,   0 }, // Ч
    { RU_R2X(3), ROW2_Y, RU_KW,   KH, HID_KEY_C,      CYR_ES,   0 }, // С
    { RU_R2X(4), ROW2_Y, RU_KW,   KH, HID_KEY_V,      CYR_EM,   0 }, // М
    { RU_R2X(5), ROW2_Y, RU_KW,   KH, HID_KEY_B,      CYR_I,    0 }, // И
    { RU_R2X(6), ROW2_Y, RU_KW,   KH, HID_KEY_N,      CYR_TE,   0 }, // Т
    { RU_R2X(7), ROW2_Y, RU_KW,   KH, HID_KEY_M,      CYR_SOFT, 0 }, // Ь
    { RU_R2X(8), ROW2_Y, RU_KW,   KH, HID_KEY_COMMA,  CYR_BE,   0 }, // Б
    { RU_R2X(9), ROW2_Y, RU_KW,   KH, HID_KEY_DOT,    CYR_YU,   0 }, // Ю
    { RU_BKSP_X, ROW2_Y, RU_BKSP_W, KH, HID_KEY_BACKSP, 255, KF_BKSP }, // Bksp
};
// Row 3: Ctl / Alt / Win / 123 / Space / Enter
static const RuKeyDef ruKeysRow3[] = {
    { 3,   ROW3_Y, 33,  KH, MOD_LCTRL,     255, KF_MOD_TOGGLE },
    { 38,  ROW3_Y, 33,  KH, MOD_LALT,      255, KF_MOD_TOGGLE },
    { 73,  ROW3_Y, 33,  KH, MOD_LGUI,      255, KF_MOD_TOGGLE },
    { 108, ROW3_Y, 42,  KH, 0,             255, KF_NUMROW },
    { 152, ROW3_Y, 100, KH, HID_KEY_SPACE, 255, KF_SPACE },
    { 254, ROW3_Y, 63,  KH, HID_KEY_ENTER, 255, KF_ENTER },
};

#define RU_ROW0_COUNT 11
#define RU_ROW1_COUNT 11
#define RU_ROW2_COUNT 11
#define RU_ROW3_COUNT 6

// ========================================================================
// ---- Media layout ----
// ========================================================================
static const MediaKeyDef mediaKeys[] = {
    {   5, 22, 100, 60, 0x00EA, "Vol-"  },
    { 110, 22, 100, 60, 0x00E9, "Vol+"  },
    { 215, 22, 100, 60, 0x00E2, "Mute"  },
    {   5, 86, 100, 60, 0x00B6, "Prev"  },
    { 110, 86, 100, 60, 0x00CD, "Play"  },
    { 215, 86, 100, 60, 0x00B5, "Next"  },
};
#define MEDIA_KEY_COUNT 6

// ========================================================================
// ---- Number/Symbol layout (LAYOUT_NUM) ----
// ========================================================================
struct NumKeyDef {
    int16_t x, y, w, h;
    uint8_t hidKeycode;
    uint8_t flags;
    char    label[4];
};

#define NUM_KW 30
#define NUM_R0X(i) (5 + (i) * (NUM_KW + KG))
#define NUM_R1X(i) (20 + (i) * (NUM_KW + KG))

static const NumKeyDef numKeysRow0[] = {
    { NUM_R0X(0), ROW0_Y, NUM_KW, KH, HID_KEY_1, 0, "1" },
    { NUM_R0X(1), ROW0_Y, NUM_KW, KH, HID_KEY_2, 0, "2" },
    { NUM_R0X(2), ROW0_Y, NUM_KW, KH, HID_KEY_3, 0, "3" },
    { NUM_R0X(3), ROW0_Y, NUM_KW, KH, HID_KEY_4, 0, "4" },
    { NUM_R0X(4), ROW0_Y, NUM_KW, KH, HID_KEY_5, 0, "5" },
    { NUM_R0X(5), ROW0_Y, NUM_KW, KH, HID_KEY_6, 0, "6" },
    { NUM_R0X(6), ROW0_Y, NUM_KW, KH, HID_KEY_7, 0, "7" },
    { NUM_R0X(7), ROW0_Y, NUM_KW, KH, HID_KEY_8, 0, "8" },
    { NUM_R0X(8), ROW0_Y, NUM_KW, KH, HID_KEY_9, 0, "9" },
    { NUM_R0X(9), ROW0_Y, NUM_KW, KH, HID_KEY_0, 0, "0" },
};
static const NumKeyDef numKeysRow1[] = {
    { NUM_R1X(0), ROW1_Y, NUM_KW, KH, HID_KEY_MINUS,  0,          "-" },
    { NUM_R1X(1), ROW1_Y, NUM_KW, KH, HID_KEY_SLASH,  0,          "/" },
    { NUM_R1X(2), ROW1_Y, NUM_KW, KH, HID_KEY_SCOLON, KF_SHIFTED, ":" },
    { NUM_R1X(3), ROW1_Y, NUM_KW, KH, HID_KEY_SCOLON, 0,          ";" },
    { NUM_R1X(4), ROW1_Y, NUM_KW, KH, HID_KEY_9,      KF_SHIFTED, "(" },
    { NUM_R1X(5), ROW1_Y, NUM_KW, KH, HID_KEY_0,      KF_SHIFTED, ")" },
    { NUM_R1X(6), ROW1_Y, NUM_KW, KH, HID_KEY_7,      KF_SHIFTED, "&" },
    { NUM_R1X(7), ROW1_Y, NUM_KW, KH, HID_KEY_2,      KF_SHIFTED, "@" },
    { NUM_R1X(8), ROW1_Y, NUM_KW, KH, HID_KEY_1,      KF_SHIFTED, "!" },
};
static const NumKeyDef numKeysRow2[] = {
    { NUM_R0X(0), ROW2_Y, NUM_KW, KH, HID_KEY_DOT,    0,          "." },
    { NUM_R0X(1), ROW2_Y, NUM_KW, KH, HID_KEY_COMMA,  0,          "," },
    { NUM_R0X(2), ROW2_Y, NUM_KW, KH, HID_KEY_SLASH,  KF_SHIFTED, "?" },
    { NUM_R0X(3), ROW2_Y, NUM_KW, KH, HID_KEY_QUOTE,  0,          "'" },
    { NUM_R0X(4), ROW2_Y, NUM_KW, KH, HID_KEY_QUOTE,  KF_SHIFTED, "\"" },
    { NUM_R0X(5), ROW2_Y, NUM_KW, KH, HID_KEY_MINUS,  KF_SHIFTED, "_" },
    { NUM_R0X(6), ROW2_Y, NUM_KW, KH, HID_KEY_EQUAL,  KF_SHIFTED, "+" },
    { NUM_R0X(7), ROW2_Y, NUM_KW, KH, HID_KEY_EQUAL,  0,          "=" },
    { NUM_R0X(8), ROW2_Y, 44,     KH, HID_KEY_BACKSP, KF_BKSP,    "<-" },
};
static const NumKeyDef numKeysRow3[] = {
    { 3,   ROW3_Y, 33,  KH, MOD_LCTRL,     KF_MOD_TOGGLE, "Ctl" },
    { 38,  ROW3_Y, 33,  KH, MOD_LALT,      KF_MOD_TOGGLE, "Alt" },
    { 73,  ROW3_Y, 33,  KH, MOD_LGUI,      KF_MOD_TOGGLE, "Win" },
    { 108, ROW3_Y, 42,  KH, 0,             KF_ABC,        "ABC" },
    { 152, ROW3_Y, 100, KH, HID_KEY_SPACE, KF_SPACE,      "   " },
    { 254, ROW3_Y, 63,  KH, HID_KEY_ENTER, KF_ENTER,      "Ent" },
};

#define NUM_ROW0_COUNT 10
#define NUM_ROW1_COUNT 9
#define NUM_ROW2_COUNT 9
#define NUM_ROW3_COUNT 6

// ========================================================================
// ---- Function/Navigation layout (LAYOUT_FN) ----
// Row 0: F1  F2  F3  F4  F5  F6
// Row 1: F7  F8  F9  F10 F11 F12
// Row 2: Ins Hom PgU Del End PgD
// Row 3: ABC Esc <-  Dn  Up  ->
// ========================================================================
#define FN_KW 50
#define FN_X(i) (5 + (i) * (FN_KW + KG))

static const NumKeyDef fnKeysRow0[] = {
    { FN_X(0), ROW0_Y, FN_KW, KH, HID_KEY_F1,  0, "F1"  },
    { FN_X(1), ROW0_Y, FN_KW, KH, HID_KEY_F2,  0, "F2"  },
    { FN_X(2), ROW0_Y, FN_KW, KH, HID_KEY_F3,  0, "F3"  },
    { FN_X(3), ROW0_Y, FN_KW, KH, HID_KEY_F4,  0, "F4"  },
    { FN_X(4), ROW0_Y, FN_KW, KH, HID_KEY_F5,  0, "F5"  },
    { FN_X(5), ROW0_Y, FN_KW, KH, HID_KEY_F6,  0, "F6"  },
};
static const NumKeyDef fnKeysRow1[] = {
    { FN_X(0), ROW1_Y, FN_KW, KH, HID_KEY_F7,  0, "F7"  },
    { FN_X(1), ROW1_Y, FN_KW, KH, HID_KEY_F8,  0, "F8"  },
    { FN_X(2), ROW1_Y, FN_KW, KH, HID_KEY_F9,  0, "F9"  },
    { FN_X(3), ROW1_Y, FN_KW, KH, HID_KEY_F10, 0, "F10" },
    { FN_X(4), ROW1_Y, FN_KW, KH, HID_KEY_F11, 0, "F11" },
    { FN_X(5), ROW1_Y, FN_KW, KH, HID_KEY_F12, 0, "F12" },
};
static const NumKeyDef fnKeysRow2[] = {
    { FN_X(0), ROW2_Y, FN_KW, KH, HID_KEY_INSERT, 0, "Ins" },
    { FN_X(1), ROW2_Y, FN_KW, KH, HID_KEY_HOME,   0, "Hom" },
    { FN_X(2), ROW2_Y, FN_KW, KH, HID_KEY_PGUP,   0, "PgU" },
    { FN_X(3), ROW2_Y, FN_KW, KH, HID_KEY_DELETE,  0, "Del" },
    { FN_X(4), ROW2_Y, FN_KW, KH, HID_KEY_END,     0, "End" },
    { FN_X(5), ROW2_Y, FN_KW, KH, HID_KEY_PGDN,    0, "PgD" },
};
static const NumKeyDef fnKeysRow3[] = {
    { FN_X(0), ROW3_Y, FN_KW, KH, 0,             KF_ABC, "ABC" },
    { FN_X(1), ROW3_Y, FN_KW, KH, HID_KEY_ESC,   0,      "Esc" },
    { FN_X(2), ROW3_Y, FN_KW, KH, HID_KEY_LEFT,  0,      "<-"  },
    { FN_X(3), ROW3_Y, FN_KW, KH, HID_KEY_DOWN,  0,      "Dn"  },
    { FN_X(4), ROW3_Y, FN_KW, KH, HID_KEY_UP,    0,      "Up"  },
    { FN_X(5), ROW3_Y, FN_KW, KH, HID_KEY_RIGHT, 0,      "->"  },
};

#define FN_ROW_COUNT 6

// ======== Implementation ========

void KeyboardUI::init() {
    _layout = LAYOUT_EN;
    _shift = false;
    _ctrl = false;
    _alt = false;
    _win = false;
    pressedKeyIdx = -1;
}

void KeyboardUI::setLayout(KeyboardLayout layout) {
    _layout = layout;
    pressedKeyIdx = -1;
}

void KeyboardUI::cycleLayout() {
    // Hardware button cycles: EN -> RU -> MEDIA -> EN (NUM excluded, only via "123" button)
    switch (_layout) {
        case LAYOUT_EN:    _prevAlphaLayout = LAYOUT_EN; _layout = LAYOUT_RU;    break;
        case LAYOUT_RU:    _prevAlphaLayout = LAYOUT_RU; _layout = LAYOUT_MEDIA; break;
        case LAYOUT_NUM:   _layout = LAYOUT_MEDIA; break;
        case LAYOUT_MEDIA: _layout = LAYOUT_FN;    break;
        case LAYOUT_FN:    _layout = LAYOUT_EN;    break;
    }
    pressedKeyIdx = -1;
    _shift = false;
    _ctrl = false;
    _alt = false;
    _win = false;
}

// ---- Drawing helpers ----

void KeyboardUI::drawKey(TFT_eSprite &spr, int16_t x, int16_t y, int16_t w, int16_t h,
                         const char* label, bool pressed, uint16_t bg, uint16_t fg) {
    uint16_t fillColor = pressed ? TFT_WHITE : bg;
    uint16_t textColor = pressed ? TFT_BLACK : fg;

    spr.fillRoundRect(x, y, w, h, 3, fillColor);
    spr.drawRoundRect(x, y, w, h, 3, TFT_DARKGREY);

    if (label && label[0]) {
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(textColor);
        spr.drawString(label, x + w / 2, y + h / 2, 2);
    }
}

void KeyboardUI::drawCyrLabel(TFT_eSprite &spr, int16_t cx, int16_t cy,
                               uint8_t idx, uint16_t color) {
    // Draw centered: bitmap is 16x24 at 1:1 scale
    drawCyrBitmap(spr, cx - CYRBMP_W / 2, cy - CYRBMP_H / 2, idx, color);
}

// ---- Modifier key label helper ----
static const char* modLabel(uint8_t modBit) {
    if (modBit == MOD_LCTRL) return "Ctl";
    if (modBit == MOD_LALT)  return "Alt";
    if (modBit == MOD_LGUI)  return "Win";
    return "?";
}

bool KeyboardUI::isModActive(uint8_t modBit) const {
    if (modBit == MOD_LCTRL) return _ctrl;
    if (modBit == MOD_LALT)  return _alt;
    if (modBit == MOD_LGUI)  return _win;
    return false;
}

void KeyboardUI::drawStatusBar(TFT_eSprite &spr, bool bleConnected, uint8_t batteryPercent) {
    // BLE status
    spr.setTextDatum(TL_DATUM);
    spr.setTextColor(bleConnected ? TFT_GREEN : TFT_RED, TFT_BLACK);
    spr.drawString(bleConnected ? "BT:ON" : "BT:--", 4, 3, 2);

    // Shortcut buttons
    bool cadPressed = (pressedKeyIdx == 400);
    spr.fillRoundRect(SBAR_CAD_X, SBAR_BTN_Y, SBAR_CAD_W, SBAR_BTN_H, 2,
                       cadPressed ? TFT_WHITE : 0x2945);
    spr.drawRoundRect(SBAR_CAD_X, SBAR_BTN_Y, SBAR_CAD_W, SBAR_BTN_H, 2, TFT_DARKGREY);
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(cadPressed ? TFT_BLACK : TFT_ORANGE);
    spr.drawString("CtrlAltDel", SBAR_CAD_X + SBAR_CAD_W / 2, SBAR_BTN_Y + SBAR_BTN_H / 2, 2);

    bool ashPressed = (pressedKeyIdx == 401);
    spr.fillRoundRect(SBAR_ASH_X, SBAR_BTN_Y, SBAR_ASH_W, SBAR_BTN_H, 2,
                       ashPressed ? TFT_WHITE : 0x2945);
    spr.drawRoundRect(SBAR_ASH_X, SBAR_BTN_Y, SBAR_ASH_W, SBAR_BTN_H, 2, TFT_DARKGREY);
    spr.setTextColor(ashPressed ? TFT_BLACK : TFT_CYAN);
    spr.drawString("EN/RU", SBAR_ASH_X + SBAR_ASH_W / 2, SBAR_BTN_Y + SBAR_BTN_H / 2, 2);

    // Active modifiers indicator
    String mods;
    if (_ctrl)  mods += "C";
    if (_alt)   mods += "A";
    if (_shift) mods += "S";
    if (_win)   mods += "W";
    if (mods.length() > 0) {
        spr.setTextDatum(TC_DATUM);
        spr.setTextColor(TFT_YELLOW);
        spr.drawString(mods.c_str(), 230, 3, 2);
    }

    // Layout name
    spr.setTextDatum(TR_DATUM);
    const char* layoutName = "EN";
    if (_layout == LAYOUT_RU)    layoutName = "RU";
    if (_layout == LAYOUT_NUM)   layoutName = "NUM";
    if (_layout == LAYOUT_MEDIA) layoutName = "MED";
    if (_layout == LAYOUT_FN)    layoutName = "FN";
    spr.setTextColor(TFT_WHITE, TFT_BLACK);
    spr.drawString(layoutName, 316, 3, 2);

    // Battery icon
    {
        int16_t bx = 252, by = 6;
        spr.drawRect(bx, by, 14, 7, TFT_DARKGREY);
        spr.fillRect(bx + 14, by + 2, 2, 3, TFT_DARKGREY);
        int fillW = constrain((int)(10.0f * batteryPercent / 100.0f), 0, 10);
        uint16_t batColor = (batteryPercent <= 20) ? TFT_RED : (batteryPercent <= 50) ? TFT_YELLOW : TFT_GREEN;
        if (fillW > 0) spr.fillRect(bx + 2, by + 2, fillW, 3, batColor);
    }

    spr.drawFastHLine(0, 20, 320, TFT_DARKGREY);
}

// ---- iPhone-style touch tracking (visual only, no HID action) ----

static bool hitRect(int16_t tx, int16_t ty, int16_t x, int16_t y, int16_t w, int16_t h) {
    return tx >= x && tx < x + w && ty >= y && ty < y + h;
}

void KeyboardUI::trackTouch(int16_t tx, int16_t ty) {
    _popup.active = false;
    _popup.label[0] = '\0';
    _popup.cyrIdx = 255;

    // Shortcut bar — no popup
    if (ty < 20) {
        if (hitRect(tx, ty, SBAR_CAD_X, SBAR_BTN_Y, SBAR_CAD_W, SBAR_BTN_H)) {
            pressedKeyIdx = 400;
        } else if (hitRect(tx, ty, SBAR_ASH_X, SBAR_BTN_Y, SBAR_ASH_W, SBAR_BTN_H)) {
            pressedKeyIdx = 401;
        } else {
            pressedKeyIdx = -1;
        }
        return;
    }

    // MEDIA — keys are big, no popup needed
    if (_layout == LAYOUT_MEDIA) {
        for (int i = 0; i < MEDIA_KEY_COUNT; i++) {
            const MediaKeyDef &mk = mediaKeys[i];
            if (hitRect(tx, ty, mk.x, mk.y, mk.w, mk.h)) {
                pressedKeyIdx = 100 + i;
                return;
            }
        }
        pressedKeyIdx = -1;
        return;
    }

    // FN — keys are big, no popup needed
    if (_layout == LAYOUT_FN) {
        auto check = [&](const NumKeyDef* keys, int count, int off) -> bool {
            for (int i = 0; i < count; i++) {
                if (hitRect(tx, ty, keys[i].x, keys[i].y, keys[i].w, keys[i].h)) {
                    pressedKeyIdx = 500 + off + i;
                    return true;
                }
            }
            return false;
        };
        if (check(fnKeysRow0, FN_ROW_COUNT, 0))  return;
        if (check(fnKeysRow1, FN_ROW_COUNT, 6))  return;
        if (check(fnKeysRow2, FN_ROW_COUNT, 12)) return;
        if (check(fnKeysRow3, FN_ROW_COUNT, 18)) return;
        pressedKeyIdx = -1;
        return;
    }

    // NUM
    if (_layout == LAYOUT_NUM) {
        auto check = [&](const NumKeyDef* keys, int count, int off) -> bool {
            for (int i = 0; i < count; i++) {
                const NumKeyDef &k = keys[i];
                if (hitRect(tx, ty, k.x, k.y, k.w, k.h)) {
                    pressedKeyIdx = 200 + off + i;
                    if (!(k.flags & (KF_BKSP | KF_ENTER | KF_SPACE | KF_ABC | KF_MOD_TOGGLE))) {
                        _popup.active = true;
                        _popup.x = k.x; _popup.y = k.y;
                        _popup.w = k.w; _popup.h = k.h;
                        strncpy(_popup.label, k.label, 7);
                        _popup.label[7] = '\0';
                    }
                    return true;
                }
            }
            return false;
        };
        if (check(numKeysRow0, NUM_ROW0_COUNT, 0))  return;
        if (check(numKeysRow1, NUM_ROW1_COUNT, 10)) return;
        if (check(numKeysRow2, NUM_ROW2_COUNT, 19)) return;
        if (check(numKeysRow3, NUM_ROW3_COUNT, 28)) return;
        pressedKeyIdx = -1;
        return;
    }

    // RU
    if (_layout == LAYOUT_RU) {
        auto check = [&](const RuKeyDef* keys, int count, int off) -> bool {
            for (int i = 0; i < count; i++) {
                const RuKeyDef &k = keys[i];
                if (hitRect(tx, ty, k.x, k.y, k.w, k.h)) {
                    pressedKeyIdx = 300 + off + i;
                    if (!(k.flags & (KF_SHIFT | KF_BKSP | KF_ENTER | KF_SPACE | KF_NUMROW | KF_MOD_TOGGLE))
                        && k.cyrIdx != 255) {
                        _popup.active = true;
                        _popup.x = k.x; _popup.y = k.y;
                        _popup.w = k.w; _popup.h = k.h;
                        _popup.cyrIdx = k.cyrIdx;
                    }
                    return true;
                }
            }
            return false;
        };
        if (check(ruKeysRow0, RU_ROW0_COUNT, 0))  return;
        if (check(ruKeysRow1, RU_ROW1_COUNT, 11)) return;
        if (check(ruKeysRow2, RU_ROW2_COUNT, 22)) return;
        if (check(ruKeysRow3, RU_ROW3_COUNT, 33)) return;
        pressedKeyIdx = -1;
        return;
    }

    // EN
    auto check = [&](const KeyDef* keys, int count, int off) -> bool {
        for (int i = 0; i < count; i++) {
            const KeyDef &k = keys[i];
            if (hitRect(tx, ty, k.x, k.y, k.w, k.h)) {
                pressedKeyIdx = off + i;
                if (!(k.flags & (KF_SHIFT | KF_BKSP | KF_ENTER | KF_SPACE | KF_NUMROW | KF_MOD_TOGGLE))
                    && k.enLabel) {
                    _popup.active = true;
                    _popup.x = k.x; _popup.y = k.y;
                    _popup.w = k.w; _popup.h = k.h;
                    _popup.label[0] = k.enLabel;
                    _popup.label[1] = '\0';
                }
                return true;
            }
        }
        return false;
    };
    if (check(enKeysRow0, 10, 0))  return;
    if (check(enKeysRow1, 9, 10))  return;
    if (check(enKeysRow2, 9, 19))  return;
    if (check(enKeysRow3, 6, 28))  return;
    pressedKeyIdx = -1;
}

void KeyboardUI::clearPopup() {
    _popup.active = false;
}

// ---- Popup drawing (iPhone-style enlarged key preview) ----

void KeyboardUI::drawPopup(TFT_eSprite &spr) {
    if (!_popup.active) return;

    bool isCyr = (_popup.cyrIdx != 255);
    const int16_t POP_W = isCyr ? 56 : 50;
    const int16_t POP_H = isCyr ? 78 : 52;

    // Show popup to the side of the key (right if left-half, left if right-half)
    int16_t keyCx = _popup.x + _popup.w / 2;
    int16_t px, py;

    if (keyCx < 160) {
        px = _popup.x + _popup.w + 20;  // right of the key, further away
    } else {
        px = _popup.x - POP_W - 20;     // left of the key, further away
    }
    // Clamp to screen
    if (px < 2) px = 2;
    if (px + POP_W > 318) px = 318 - POP_W;

    // Vertically centered on the key
    py = _popup.y + _popup.h / 2 - POP_H / 2;
    if (py < 1) py = 1;
    if (py + POP_H > 169) py = 169 - POP_H;

    // Popup body
    spr.fillRoundRect(px, py, POP_W, POP_H, 5, TFT_WHITE);
    spr.drawRoundRect(px, py, POP_W, POP_H, 5, 0x6B6D);

    // Label
    int16_t cx = px + POP_W / 2;
    int16_t cy = py + POP_H / 2;

    if (isCyr) {
        int16_t bx = cx - (CYRBMP_W * 3) / 2;
        int16_t by = cy - (CYRBMP_H * 3) / 2;
        drawCyrBitmapScaled(spr, bx, by, _popup.cyrIdx, TFT_BLACK, 3);
    } else if (_popup.label[0]) {
        spr.setTextDatum(MC_DATUM);
        spr.setTextColor(TFT_BLACK);
        spr.setTextSize(2);
        spr.drawString(_popup.label, cx, cy, 4);
        spr.setTextSize(1);
    }
}

// ---- Main draw ----

void KeyboardUI::draw(TFT_eSprite &spr, bool bleConnected, uint8_t batteryPercent) {
    drawStatusBar(spr, bleConnected, batteryPercent);

    uint16_t keyBg  = 0x4208; // medium grey
    uint16_t specBg = 0x2945; // darker grey for specials

    // ---- MEDIA ----
    if (_layout == LAYOUT_MEDIA) {
        for (int i = 0; i < MEDIA_KEY_COUNT; i++) {
            const MediaKeyDef &mk = mediaKeys[i];
            bool pressed = (pressedKeyIdx == (100 + i));
            drawKey(spr, mk.x, mk.y, mk.w, mk.h, mk.label,
                    pressed, specBg, TFT_WHITE);
        }
    }
    // ---- FN ----
    else if (_layout == LAYOUT_FN) {
        auto drawFnRow = [&](const NumKeyDef* keys, int count, int rowOffset) {
            for (int i = 0; i < count; i++) {
                const NumKeyDef &k = keys[i];
                bool pressed = (pressedKeyIdx == (500 + rowOffset + i));
                uint16_t bg = (k.flags & KF_ABC) ? specBg : keyBg;
                drawKey(spr, k.x, k.y, k.w, k.h, k.label, pressed, bg, TFT_WHITE);
            }
        };
        drawFnRow(fnKeysRow0, FN_ROW_COUNT, 0);
        drawFnRow(fnKeysRow1, FN_ROW_COUNT, 6);
        drawFnRow(fnKeysRow2, FN_ROW_COUNT, 12);
        drawFnRow(fnKeysRow3, FN_ROW_COUNT, 18);
    }
    // ---- NUM ----
    else if (_layout == LAYOUT_NUM) {
        auto drawNumRow = [&](const NumKeyDef* keys, int count, int rowOffset) {
            for (int i = 0; i < count; i++) {
                const NumKeyDef &k = keys[i];
                bool pressed = (pressedKeyIdx == (200 + rowOffset + i));
                uint16_t bg = (k.flags & (KF_BKSP | KF_ENTER | KF_ABC | KF_MOD_TOGGLE)) ? specBg : keyBg;
                if (k.flags & KF_ENTER) bg = TFT_BLUE;
                if (k.flags & KF_MOD_TOGGLE) {
                    if (isModActive(k.hidKeycode)) bg = TFT_BLUE;
                }
                drawKey(spr, k.x, k.y, k.w, k.h, k.label, pressed, bg, TFT_WHITE);
            }
        };
        drawNumRow(numKeysRow0, NUM_ROW0_COUNT, 0);
        drawNumRow(numKeysRow1, NUM_ROW1_COUNT, 10);
        drawNumRow(numKeysRow2, NUM_ROW2_COUNT, 19);
        drawNumRow(numKeysRow3, NUM_ROW3_COUNT, 28);
    }
    // ---- RU ----
    else if (_layout == LAYOUT_RU) {
        auto drawRuRow = [&](const RuKeyDef* keys, int count, int rowOffset) {
            for (int i = 0; i < count; i++) {
                const RuKeyDef &k = keys[i];
                bool pressed = (pressedKeyIdx == (300 + rowOffset + i));

                if (k.flags & KF_SHIFT) {
                    drawKey(spr, k.x, k.y, k.w, k.h,
                            _shift ? "SH*" : "SH", pressed, _shift ? TFT_BLUE : specBg, TFT_WHITE);
                } else if (k.flags & KF_MOD_TOGGLE) {
                    bool active = isModActive(k.hidKeycode);
                    drawKey(spr, k.x, k.y, k.w, k.h, modLabel(k.hidKeycode),
                            pressed, active ? TFT_BLUE : specBg, TFT_WHITE);
                } else if (k.flags & KF_BKSP) {
                    drawKey(spr, k.x, k.y, k.w, k.h, "<-", pressed, specBg, TFT_WHITE);
                } else if (k.flags & KF_ENTER) {
                    drawKey(spr, k.x, k.y, k.w, k.h, "Ent", pressed, TFT_BLUE, TFT_WHITE);
                } else if (k.flags & KF_NUMROW) {
                    drawKey(spr, k.x, k.y, k.w, k.h, "123", pressed, specBg, TFT_WHITE);
                } else if (k.flags & KF_SPACE) {
                    drawKey(spr, k.x, k.y, k.w, k.h, "   ", pressed, keyBg, TFT_WHITE);
                } else {
                    // Cyrillic letter — always bitmap
                    uint16_t fillC = pressed ? TFT_WHITE : keyBg;
                    uint16_t textC = pressed ? TFT_BLACK : TFT_WHITE;
                    spr.fillRoundRect(k.x, k.y, k.w, k.h, 3, fillC);
                    spr.drawRoundRect(k.x, k.y, k.w, k.h, 3, TFT_DARKGREY);
                    drawCyrLabel(spr, k.x + k.w / 2, k.y + k.h / 2, k.cyrIdx, textC);
                }
            }
        };
        drawRuRow(ruKeysRow0, RU_ROW0_COUNT, 0);
        drawRuRow(ruKeysRow1, RU_ROW1_COUNT, 11);
        drawRuRow(ruKeysRow2, RU_ROW2_COUNT, 22);
        drawRuRow(ruKeysRow3, RU_ROW3_COUNT, 33);
    }
    // ---- EN ----
    else {
        auto drawEnRow = [&](const KeyDef* keys, int count, int rowOffset) {
            for (int i = 0; i < count; i++) {
                const KeyDef &k = keys[i];
                bool pressed = (pressedKeyIdx == (rowOffset + i));
                uint16_t bg = (k.flags) ? specBg : keyBg;
                char label[2] = {0, 0};

                if (k.flags & KF_SHIFT) {
                    drawKey(spr, k.x, k.y, k.w, k.h,
                            _shift ? "SH*" : "SH", pressed, _shift ? TFT_BLUE : specBg, TFT_WHITE);
                } else if (k.flags & KF_MOD_TOGGLE) {
                    bool active = isModActive(k.hidKeycode);
                    drawKey(spr, k.x, k.y, k.w, k.h, modLabel(k.hidKeycode),
                            pressed, active ? TFT_BLUE : specBg, TFT_WHITE);
                } else if (k.flags & KF_BKSP) {
                    drawKey(spr, k.x, k.y, k.w, k.h, "<-н", pressed, specBg, TFT_WHITE);
                } else if (k.flags & KF_ENTER) {
                    drawKey(spr, k.x, k.y, k.w, k.h, "Ent", pressed, TFT_BLUE, TFT_WHITE);
                } else if (k.flags & KF_NUMROW) {
                    drawKey(spr, k.x, k.y, k.w, k.h, "123", pressed, specBg, TFT_WHITE);
                } else if (k.flags & KF_SPACE) {
                    drawKey(spr, k.x, k.y, k.w, k.h, "   ", pressed, keyBg, TFT_WHITE);
                } else {
                    label[0] = k.enLabel;
                    drawKey(spr, k.x, k.y, k.w, k.h, label, pressed, keyBg, TFT_WHITE);
                }
            }
        };
        drawEnRow(enKeysRow0, 10, 0);
        drawEnRow(enKeysRow1, 9,  10);
        drawEnRow(enKeysRow2, 9,  19);
        drawEnRow(enKeysRow3, 6,  28);
    }

    // Popup overlay (drawn last, on top of everything)
    drawPopup(spr);
}

// ---- Hit-test ----

int KeyboardUI::handleTouch(int16_t tx, int16_t ty, uint8_t &modifier, uint16_t &consumerCode) {
    modifier = 0;
    consumerCode = 0;

    // ---- Shortcut bar (top area) ----
    if (ty < 20) {
        // Ctrl+Alt+Del
        if (tx >= SBAR_CAD_X && tx < SBAR_CAD_X + SBAR_CAD_W &&
            ty >= SBAR_BTN_Y && ty < SBAR_BTN_Y + SBAR_BTN_H) {
            pressedKeyIdx = 400;
            modifier = MOD_LCTRL | MOD_LALT;
            return HID_KEY_DELETE;
        }
        // Alt+Shift (Windows language switch) — instant press+release
        if (tx >= SBAR_ASH_X && tx < SBAR_ASH_X + SBAR_ASH_W &&
            ty >= SBAR_BTN_Y && ty < SBAR_BTN_Y + SBAR_BTN_H) {
            pressedKeyIdx = 401;
            modifier = MOD_LALT | MOD_LSHIFT;
            return -4; // instant modifier combo (not sticky)
        }
        pressedKeyIdx = -1;
        return 0;
    }

    // ---- MEDIA ----
    if (_layout == LAYOUT_MEDIA) {
        for (int i = 0; i < MEDIA_KEY_COUNT; i++) {
            const MediaKeyDef &mk = mediaKeys[i];
            if (tx >= mk.x && tx < mk.x + mk.w && ty >= mk.y && ty < mk.y + mk.h) {
                pressedKeyIdx = 100 + i;
                consumerCode = mk.consumerCode;
                return -2;
            }
        }
        pressedKeyIdx = -1;
        return 0;
    }

    // ---- FN ----
    if (_layout == LAYOUT_FN) {
        auto checkFnRow = [&](const NumKeyDef* keys, int count, int rowOffset) -> int {
            for (int i = 0; i < count; i++) {
                const NumKeyDef &k = keys[i];
                if (tx >= k.x && tx < k.x + k.w && ty >= k.y && ty < k.y + k.h) {
                    pressedKeyIdx = 500 + rowOffset + i;
                    if (k.flags & KF_ABC) {
                        _layout = _prevAlphaLayout;
                        pressedKeyIdx = -1;
                        return -1;
                    }
                    if (_shift) modifier |= MOD_LSHIFT;
                    if (_ctrl)  { modifier |= MOD_LCTRL; _ctrl = false; }
                    if (_alt)   { modifier |= MOD_LALT;  _alt = false; }
                    if (_win)   { modifier |= MOD_LGUI;  _win = false; }
                    return k.hidKeycode;
                }
            }
            return 0;
        };
        int result;
        result = checkFnRow(fnKeysRow0, FN_ROW_COUNT, 0);   if (result != 0) return result;
        result = checkFnRow(fnKeysRow1, FN_ROW_COUNT, 6);   if (result != 0) return result;
        result = checkFnRow(fnKeysRow2, FN_ROW_COUNT, 12);  if (result != 0) return result;
        result = checkFnRow(fnKeysRow3, FN_ROW_COUNT, 18);  if (result != 0) return result;
        pressedKeyIdx = -1;
        return 0;
    }

    // ---- NUM ----
    if (_layout == LAYOUT_NUM) {
        auto checkNumRow = [&](const NumKeyDef* keys, int count, int rowOffset) -> int {
            for (int i = 0; i < count; i++) {
                const NumKeyDef &k = keys[i];
                if (tx >= k.x && tx < k.x + k.w && ty >= k.y && ty < k.y + k.h) {
                    pressedKeyIdx = 200 + rowOffset + i;
                    if (k.flags & KF_ABC) {
                        _layout = _prevAlphaLayout;
                        pressedKeyIdx = -1;
                        return -1;
                    }
                    if (k.flags & KF_MOD_TOGGLE) {
                        if (k.hidKeycode == MOD_LCTRL) _ctrl = !_ctrl;
                        else if (k.hidKeycode == MOD_LALT) _alt = !_alt;
                        else if (k.hidKeycode == MOD_LGUI) _win = !_win;
                        modifier = 0;
                        if (_ctrl) modifier |= MOD_LCTRL;
                        if (_alt) modifier |= MOD_LALT;
                        if (_win) modifier |= MOD_LGUI;
                        if (_shift) modifier |= MOD_LSHIFT;
                        return -3;
                    }
                    if (k.flags & KF_SHIFTED) modifier |= MOD_LSHIFT;
                    if (_shift) modifier |= MOD_LSHIFT;
                    if (_ctrl)  { modifier |= MOD_LCTRL; _ctrl = false; }
                    if (_alt)   { modifier |= MOD_LALT;  _alt = false; }
                    if (_win)   { modifier |= MOD_LGUI;  _win = false; }
                    return k.hidKeycode;
                }
            }
            return 0;
        };
        int result;
        result = checkNumRow(numKeysRow0, NUM_ROW0_COUNT, 0);   if (result != 0) return result;
        result = checkNumRow(numKeysRow1, NUM_ROW1_COUNT, 10);  if (result != 0) return result;
        result = checkNumRow(numKeysRow2, NUM_ROW2_COUNT, 19);  if (result != 0) return result;
        result = checkNumRow(numKeysRow3, NUM_ROW3_COUNT, 28);  if (result != 0) return result;
        pressedKeyIdx = -1;
        return 0;
    }

    // ---- RU ----
    if (_layout == LAYOUT_RU) {
        auto checkRuRow = [&](const RuKeyDef* keys, int count, int rowOffset) -> int {
            for (int i = 0; i < count; i++) {
                const RuKeyDef &k = keys[i];
                if (tx >= k.x && tx < k.x + k.w && ty >= k.y && ty < k.y + k.h) {
                    pressedKeyIdx = 300 + rowOffset + i;
                    if (k.flags & KF_SHIFT) {
                        _shift = !_shift;
                        modifier = 0;
                        if (_ctrl) modifier |= MOD_LCTRL;
                        if (_alt) modifier |= MOD_LALT;
                        if (_win) modifier |= MOD_LGUI;
                        if (_shift) modifier |= MOD_LSHIFT;
                        return -3;
                    }
                    if (k.flags & KF_MOD_TOGGLE) {
                        if (k.hidKeycode == MOD_LCTRL) _ctrl = !_ctrl;
                        else if (k.hidKeycode == MOD_LALT) _alt = !_alt;
                        else if (k.hidKeycode == MOD_LGUI) _win = !_win;
                        modifier = 0;
                        if (_ctrl) modifier |= MOD_LCTRL;
                        if (_alt) modifier |= MOD_LALT;
                        if (_win) modifier |= MOD_LGUI;
                        if (_shift) modifier |= MOD_LSHIFT;
                        return -3;
                    }
                    if (k.flags & KF_NUMROW) {
                        _prevAlphaLayout = LAYOUT_RU;
                        _layout = LAYOUT_NUM;
                        pressedKeyIdx = -1;
                        return -1;
                    }
                    if (_shift) modifier |= MOD_LSHIFT;
                    if (_ctrl)  { modifier |= MOD_LCTRL; _ctrl = false; }
                    if (_alt)   { modifier |= MOD_LALT;  _alt = false; }
                    if (_win)   { modifier |= MOD_LGUI;  _win = false; }
                    return k.hidKeycode;
                }
            }
            return 0;
        };
        int result;
        result = checkRuRow(ruKeysRow0, RU_ROW0_COUNT, 0);   if (result != 0) return result;
        result = checkRuRow(ruKeysRow1, RU_ROW1_COUNT, 11);  if (result != 0) return result;
        result = checkRuRow(ruKeysRow2, RU_ROW2_COUNT, 22);  if (result != 0) return result;
        result = checkRuRow(ruKeysRow3, RU_ROW3_COUNT, 33);  if (result != 0) return result;
        pressedKeyIdx = -1;
        return 0;
    }

    // ---- EN ----
    auto checkEnRow = [&](const KeyDef* keys, int count, int rowOffset) -> int {
        for (int i = 0; i < count; i++) {
            const KeyDef &k = keys[i];
            if (tx >= k.x && tx < k.x + k.w && ty >= k.y && ty < k.y + k.h) {
                pressedKeyIdx = rowOffset + i;
                if (k.flags & KF_SHIFT) {
                    _shift = !_shift;
                    modifier = 0;
                    if (_ctrl) modifier |= MOD_LCTRL;
                    if (_alt) modifier |= MOD_LALT;
                    if (_win) modifier |= MOD_LGUI;
                    if (_shift) modifier |= MOD_LSHIFT;
                    return -3;
                }
                if (k.flags & KF_MOD_TOGGLE) {
                    if (k.hidKeycode == MOD_LCTRL) _ctrl = !_ctrl;
                    else if (k.hidKeycode == MOD_LALT) _alt = !_alt;
                    else if (k.hidKeycode == MOD_LGUI) _win = !_win;
                    modifier = 0;
                    if (_ctrl) modifier |= MOD_LCTRL;
                    if (_alt) modifier |= MOD_LALT;
                    if (_win) modifier |= MOD_LGUI;
                    if (_shift) modifier |= MOD_LSHIFT;
                    return -3;
                }
                if (k.flags & KF_NUMROW) {
                    _prevAlphaLayout = LAYOUT_EN;
                    _layout = LAYOUT_NUM;
                    pressedKeyIdx = -1;
                    return -1;
                }
                if (_shift) modifier |= MOD_LSHIFT;
                if (_ctrl)  { modifier |= MOD_LCTRL; _ctrl = false; }
                if (_alt)   { modifier |= MOD_LALT;  _alt = false; }
                if (_win)   { modifier |= MOD_LGUI;  _win = false; }
                return k.hidKeycode;
            }
        }
        return 0;
    };
    int result;
    result = checkEnRow(enKeysRow0, 10, 0);   if (result != 0) return result;
    result = checkEnRow(enKeysRow1, 9,  10);  if (result != 0) return result;
    result = checkEnRow(enKeysRow2, 9,  19);  if (result != 0) return result;
    result = checkEnRow(enKeysRow3, 6,  28);  if (result != 0) return result;

    pressedKeyIdx = -1;
    return 0;
}
