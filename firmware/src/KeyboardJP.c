/*
 * Copyright 2013-2014 Esrille Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "Keyboard.h"

#include <string.h>

#ifdef __XC8
#include <xc.h>
#endif

// Define shorter names for keys, to make the base layer fit on the screen
#define KEY_SEMICO        KEY_SEMICOLON
#define KEY_NUBS	      KEY_NON_US_BACKSLASH /* The one right of left-shift, '|\' on US QWERTY and '<>' on FR AZERTY */
#define KEY_BSLASH        KEY_BACKSLASH
#define KEY_LBRCKT        KEY_LEFT_BRACKET
#define KEY_RBRCKT        KEY_RIGHT_BRACKET

#define KEY_ESC           KEY_ESCAPE
#define KEY_BSPACE        KEY_BACKSPACE
#define KEY_SPACE         KEY_SPACEBAR
#define KEY_DEL           KEY_DELETE
#define KEY_APP           KEY_APPLICATION

#define KP_MINUS          KEYPAD_SUBTRACT
#define KP_DOT            KEYPAD_DOT
#define KP_1              KEYPAD_1
#define KP_2              KEYPAD_2
#define KP_3              KEYPAD_3
#define KP_4              KEYPAD_4
#define KP_5              KEYPAD_5
#define KP_6              KEYPAD_6
#define KP_7              KEYPAD_7
#define KP_8              KEYPAD_8
#define KP_9              KEYPAD_9
#define KP_0              KEYPAD_0

#define KEY_LCTRL         KEY_LEFTCONTROL
#define KEY_LSHIFT        KEY_LEFTSHIFT
#define KEY_LALT          KEY_LEFTALT
#define KEY_LGUI          KEY_LEFT_GUI
#define KEY_RCTRL         KEY_RIGHTCONTROL
#define KEY_RSHIFT        KEY_RIGHTSHIFT
#define KEY_RALT          KEY_RIGHTALT
#define KEY_RGUI          KEY_RIGHT_GUI

// Define a command syntax
// A command specifies a key combination to be emitted.
// Commands are used on layers when a key code does not match a single key on the host layout.
// For example the '[' symbol on a QWERTY host requires a single key press (see left of Enter)
// but on an AZERTY host it requires AltGr + 5 (on the top num row)
// It is also used on Windows when the only way of getting a symbol is holding Alt and type its CP-1252 code.
//
// A command is defined as an array of 3 bytes.
// The first byte is prefix stating the command kind
// The next two bytes are the arguments of the command

#define PREFIX_VOID        0 // Send nothing
#define PREFIX_PLAIN       1 // Send the first param key (reset Shift & AltGr)
#define PREFIX_ALT01       2 // Send the two param keys after emiting Alt + 0, 1 (reset Ctrl, AltGr & Shift)
#define PREFIX_ALT02       3 // Send the two param keys after emiting Alt + 0, 2 (reset Ctrl, AltGr & Shift)
#define PREFIX_ALTGR       4 // Send the first param key (set AltGr, reset Ctrl, Alt & Shift)
#define PREFIX_SHIFT       5 // Send the first param key (set Shift, reset AltGr)

// TODO: introduce a new command type to use the Azerty dead-key (circumflex and diaeresis)?

#define PLAIN(X)     {PREFIX_PLAIN, X, 0}
#define SHIFT(X)     {PREFIX_SHIFT, X, 0}
#define ALTGR(X)     {PREFIX_ALTGR, X, 0}
#define ALT01(X, Y)  {PREFIX_ALT01, KP_ ## X, KP_ ## Y}
#define ALT02(X, Y)  {PREFIX_ALT02, KP_ ## X, KP_ ## Y}

#define CMD_VOID     {PREFIX_VOID, 0, 0}

#define F1           PLAIN(KEY_F1)
#define F2           PLAIN(KEY_F2)
#define F3           PLAIN(KEY_F3)
#define F4           PLAIN(KEY_F4)
#define F5           PLAIN(KEY_F5)
#define F6           PLAIN(KEY_F6)
#define F7           PLAIN(KEY_F7)
#define F8           PLAIN(KEY_F8)
#define F9           PLAIN(KEY_F9)
#define F10          PLAIN(KEY_F10)
#define F11          PLAIN(KEY_F11)
#define F12          PLAIN(KEY_F12)

#define SHIFT_F1     SHIFT(KEY_F1)
#define SHIFT_F2     SHIFT(KEY_F2)
#define SHIFT_F3     SHIFT(KEY_F3)
#define SHIFT_F4     SHIFT(KEY_F4)
#define SHIFT_F5     SHIFT(KEY_F5)
#define SHIFT_F6     SHIFT(KEY_F6)
#define SHIFT_F7     SHIFT(KEY_F7)
#define SHIFT_F8     SHIFT(KEY_F8)
#define SHIFT_F9     SHIFT(KEY_F9)
#define SHIFT_F10    SHIFT(KEY_F10)
#define SHIFT_F11    SHIFT(KEY_F11)
#define SHIFT_F12    SHIFT(KEY_F12)

#define SHIFT_ESC    SHIFT(KEY_ESC)
#define SHIFT_TAB    SHIFT(KEY_TAB)
#define SHIFT_ETR    SHIFT(KEY_ENTER)
#define SHIFT_DEL    SHIFT(KEY_DEL)

#define LBRCKT       PLAIN(KEY_LBRCKT)

#define UC_A         SHIFT(KEY_Q)
#define UC_B         SHIFT(KEY_B)
#define UC_C         SHIFT(KEY_B)
#define UC_D         SHIFT(KEY_Q)
#define UC_E         SHIFT(KEY_E)
#define UC_F         SHIFT(KEY_F)
#define UC_G         SHIFT(KEY_G)
#define UC_H         SHIFT(KEY_H)
#define UC_I         SHIFT(KEY_I)
#define UC_J         SHIFT(KEY_J)
#define UC_K         SHIFT(KEY_K)
#define UC_L         SHIFT(KEY_L)
#define UC_M         SHIFT(KEY_SEMICOLON)
#define UC_N         SHIFT(KEY_N)
#define UC_O         SHIFT(KEY_O)
#define UC_P         SHIFT(KEY_P)
#define UC_Q         SHIFT(KEY_A)
#define UC_R         SHIFT(KEY_R)
#define UC_S         SHIFT(KEY_S)
#define UC_T         SHIFT(KEY_T)
#define UC_U         SHIFT(KEY_U)
#define UC_V         SHIFT(KEY_V)
#define UC_W         SHIFT(KEY_Z)
#define UC_X         SHIFT(KEY_X)
#define UC_Y         SHIFT(KEY_Y)
#define UC_Z         SHIFT(KEY_W)


#define EURO         ALT01(2, 8)             // Euro sign:              € Could be AltGr + e ?
#define AT           ALTGR(KEY_0)            // At:                     @
#define LEFT_GQT     ALT01(7, 1)             // Left guillemet quote:   «
#define RGHT_GQT     ALT01(8, 1)             // Right guillemet quote:  »
#define DOLLAR       PLAIN(KEY_RBRCKT)       // Dollar sign:            $
#define PERCENT      PLAIN(KEYPAD_PERCENT)   // Percent:                %
#define CARET        PLAIN(KEYPAD_HAT)       // Caret:                  ^
#define AMPS         PLAIN(KEYPAD_AND)       // Ampersand:              &
#define STAR         PLAIN(KEYPAD_MULTIPLY)  // Asterisk:               *
#define HASH         PLAIN(KEYPAD_HASH)      // Hash:                   #
#define QMARK        SHIFT(KEY_M)            // Question mark:          ?
#define SEMICOL      SHIFT(KEY_COMMA)        // Semi-colon:             ;
#define COLON        PLAIN(KEY_PERIOD)       // Colon:                  :

#define LC_ACIR      ALT02(2, 6)             // A-circumflex:           â
#define LC_CCDL      ALT02(3, 1)             // C with cedilla:         ç
#define LC_OE        ALT01(5, 6)             // Œthel :                 œ
#define LC_OCIR      ALT02(4, 4)             // O-circumflex:           ô
#define LC_MICRO     ALT01(8, 1)             // Micro:                  µ
#define UNDER        PLAIN(KEY_8)            // Underscore:             _
#define LC_UCIR      ALT02(5, 1)             // U-circumflex:           û
#define LC_AGRAV     PLAIN(KEY_0)            // A-grave:                à
#define LC_EACUT     PLAIN(KEY_1)            // E-acute:                é
#define LC_EGRAV     PLAIN(KEY_7)            // E-grave:                è
#define LC_ECIR      ALT01(3, 4)             // E-circumflex:           ê
#define LC_NTILD     ALT02(4, 1)             // N-tilda:                ñ
#define LEFT_PAR     PLAIN(KEY_5)            // Left paren:             (
#define RGHT_PAR     PLAIN(KEY_MINUS)        // Right paren:            )
#define LC_ICIR      ALT02(3, 8)             // I-circumflex:           î
#define LC_IDIA      ALT02(3, 9)             // I-diaeresis:            ï
#define LC_UGRAV     ALT02(4, 9)             // U-grave                 ù
#define LC_AESH      ALT02(3, 0)             // Æsh:                    æ
#define ESZETT       ALT02(2, 3)             // Eszett:                 ß
#define DASH         PLAIN(KP_MINUS)         // Dash:                   -
#define EN_DASH      ALT01(5, 0)             // En dash:                –
#define EM_DASH      ALT01(5, 1)             // Em dash:                —
#define ELLIPSIS     ALT01(3, 3)             // Ellipsis:               …
#define MID_DOT      ALT01(8, 3)             // Middle-dot              ·

#define UC_ACIR      ALT01(9, 4)             // A-circumflex:           Â
#define UC_CCDL      ALT01(9, 9)             // C with cedilla:         Ç
#define UC_OE        ALT01(4, 0)             // Œthel :                 Œ
#define UC_OCIR      ALT02(1, 2)             // O-circumflex:           Ô
#define UC_UCIR      ALT02(1, 9)             // U-circumflex:           Û
#define UC_AGRAV     ALT01(9, 2)             // A-grave:                À
#define UC_EACUT     ALT02(0, 1)             // E-acute:                É
#define UC_EGRAV     ALT02(0, 0)             // E-grave:                È
#define UC_ECIR      ALT02(0, 2)             // E-circumflex:           Ê
#define UC_NTILD     ALT02(0, 9)             // N-tilda:                Ñ
#define UC_ICIR      ALT02(0, 6)             // I-circumflex:           Î
#define UC_IDIA      ALT02(0, 7)             // I-diaeresis:            Ï
#define UC_UGRAV     ALT02(1, 7)             // U-grave                 Ù
#define UC_AESH      ALT02(3, 0)             // Æsh:                    Æ
#define UD_QMARK     ALT01(9, 1)             // Inverted question mark: ¿
#define BULLET       ALT01(4, 9)             // Bullet:                 •
#define _________________ {0              }  // No physical key at this location
#define _________         {0              }  // No physical key at this location

// ---------------------------------------------------------------------------//
// BASE LAYER
// ---------------------------------------------------------------------------//
// Keys for emulating Ergol on Azerty hosts.
// All positions in the grid seem to match a "regular" Azerty.
// But that's true only if "regular" includes the generous keypad definition.
// Of course the dead-key does not match anything and will have to be hard-coded.
static uint8_t const matrix_ergol_az[8][12] =
{   // TODO reuse the 4 outermost keys for something useful, like Insert, the Azerty dead key (^) …
    KEY_LBRCKT, KEY_F2    , KEY_F3    , KEY_F4    , KEY_F5    , KEY_F6,     KEY_F7,     KEY_F8    , KEY_F9,     KEY_F10,    KEY_F11   , KEY_EQUAL,
    KEY_APP   , KEY_F1    , 0         , 0         , 0         , 0         , 0         , 0         , 0         , 0,          KEY_F12   , KEY_BSLASH,
    KEY_RBRCKT, KEYPAD_1  , 0         , 0         , 0         , 0         , 0         , 0         , 0         , 0,          KEYPAD_0  , KEY_MINUS,
    KEY_NUBS  , KEYPAD_2  , KEYPAD_3  , KEYPAD_4  , KEYPAD_5  , 0         , 0         , KEYPAD_6  , KEYPAD_7  , KEYPAD_8,   KEYPAD_9  , KEY_QUOTE,
    KEY_A     , KEY_C     , KEY_O     , KEY_P     , KEY_Z     , 0         , 0         , KEY_J     , KEY_SEMICO, KEY_D,      VOID_KEY  , KEY_Y,
    KEY_Q     , KEY_S     , KEY_E     , KEY_N     , KEY_F     , KEY_ESC   , KEY_DEL   , KEY_L     , KEY_R     , KEY_T,      KEY_I     , KEY_U,
    KEY_W     , KEY_X     , KP_MINUS  , KEY_V     , KEY_B     , KEY_TAB   , KEY_ENTER , KP_DOT    , KEY_H     , KEY_G,      KEY_M     , KEY_K,
    KEY_LCTRL , KEY_LGUI  , KEY_FN    , KEY_LSHIFT, KEY_BSPACE, KEY_LALT  , KEY_RALT  , KEY_SPACE , KEY_RSHIFT, KEY_FN,     KEY_RGUI  , KEY_RCTRL
};

// ---------------------------------------------------------------------------//
// SHIFT LAYER
// ---------------------------------------------------------------------------//
/* 
 * € « » $ % ^ & * # @
 * 
 * Q C O P W J M D ! Y
 * 
 * A S E N F L R T I U
 * 
 * Z X ? V B : H G ; K
 */
static uint8_t const matrix_ergol_az_shift[8][12][3] = 
{   // TODO check what to do with the 4 outermost keys (left & right)
    //_________, _________, _________, _________, _________, _________, _________, _________, _________, _________, _________, _________
    { CMD_VOID , SHIFT_F2 , SHIFT_F3 , SHIFT_F4 , SHIFT_F5 , SHIFT_F6 , SHIFT_F7 , SHIFT_F8 , SHIFT_F9 , SHIFT_F10, SHIFT_F11, CMD_VOID  },
    { CMD_VOID , SHIFT_F1 , _________, _________, _________, _________, _________, _________, _________, _________, SHIFT_F12, CMD_VOID  },
    { CMD_VOID , EURO     , _________, _________, _________, _________, _________, _________, _________, _________, AT       , CMD_VOID  },
    { CMD_VOID , LEFT_GQT , RGHT_GQT , DOLLAR   , PERCENT  , _________, _________, CARET    , AMPS     , STAR     , HASH     , CMD_VOID  },
    { UC_Q     , UC_C     , UC_O     , UC_P     , UC_Z     , _________, _________, UC_J     , UC_M     , UC_D     , {0, 0, 0}, UC_Y      },
    { UC_A     , UC_S     , UC_E     , UC_N     , UC_F     , SHIFT_ESC, SHIFT_DEL, UC_L     , UC_R     , UC_T     , UC_I     , UC_U      },
    { UC_W     , UC_X     , QMARK    , UC_V     , UC_B     , SHIFT_TAB, SHIFT_ETR, COLON    , UC_H     , UC_G     , SEMICOL  , UC_K      },
    { {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0} }
 //   KEY_LCTRL,         KEY_LGUI,          KEY_FN,            KEY_LSHIFT,        KEY_BSPACE,        KEY_LALT,          KEY_RALT,          KEY_SPACE,         KEY_RSHIFT,        KEY_FN,            KEY_RGUI,          KEY_RCTRL
};

// ---------------------------------------------------------------------------//
// DEAD-KEY LAYER
// ---------------------------------------------------------------------------//
// here ' ' (blank, or space) means "not mapped" and '₀' means "special case"
/* 
 * 1 2 3 4 5 6 7 8 9 0
 * „ “ ” ¢ ‰     § ¶ °
 * 
 * Q C O P W J M D ! Y
 * â ç œ ô     µ _ ₀ û
 * 
 * A S E N F L R T I U
 * à é è ê ñ ( ) î ï ù
 * 
 * Z X - V B . H G , K
 * æ ß ‑ – — …     ·  
 */
static uint8_t const matrix_ergol_az_dead_key[8][12][3] = 
{
    { CMD_VOID,          PLAIN(KEY_F2),     PLAIN(KEY_F3),     PLAIN(KEY_F4),     PLAIN(KEY_F5),     PLAIN(KEY_F6),     PLAIN(KEY_F7),     PLAIN(KEY_F8),     PLAIN(KEY_F9),     PLAIN(KEY_F10),    PLAIN(KEY_F11),    CMD_VOID          },
    { CMD_VOID,          PLAIN(KEY_F1),     _________________, _________________, _________________, _________________, _________________, _________________, _________________, _________________, PLAIN(KEY_F12),    CMD_VOID          },
    { CMD_VOID,          EURO,              _________________, _________________, _________________, _________________, _________________, _________________, _________________, _________________, AT,                CMD_VOID          },
    { CMD_VOID,          LEFT_GQT,          RGHT_GQT,          DOLLAR,            PERCENT,           _________________, _________________, CARET,             AMPS,              STAR,              HASH,              CMD_VOID          },
    { LC_ACIR,           LC_CCDL,           LC_OE,             LC_OCIR,           CMD_VOID,          _________________, _________________, CMD_VOID,          LC_MICRO,          UNDER,             {0, 0, 0},         LC_UCIR           },
    { LC_AGRAV,          LC_EACUT,          LC_EGRAV,          LC_ECIR,           LC_NTILD,          PLAIN(KEY_ESC),    PLAIN(KEY_DEL),    LEFT_PAR,          RGHT_PAR,          LC_ICIR,           LC_IDIA,           LC_UGRAV          },
    { LC_AESH,           ESZETT,            DASH,              EN_DASH,           EM_DASH,           PLAIN(KEY_TAB),    PLAIN(KEY_ENTER),  ELLIPSIS,          CMD_VOID,          CMD_VOID,          MID_DOT,           CMD_VOID          },
    { {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0}         }
 //   KEY_LCTRL,         KEY_LGUI,          KEY_FN,            KEY_LSHIFT,        KEY_BSPACE,        KEY_LALT,          KEY_RALT,          KEY_SPACE,         KEY_RSHIFT,        KEY_FN,            KEY_RGUI,          KEY_RCTRL
};



// ---------------------------------------------------------------------------//
// DEAD-KEY SHIFT LAYER
// ---------------------------------------------------------------------------//
/* 
 * 1 2 3 4 5 6 7 8 9 0
 * ‚ ‘ ’              
 * 
 * Q C O P W J M D ! Y
 * Â Ç Œ Ô       _ ¡ Û
 * 
 * A S E N F L R T I U
 * À É È Ê Ñ     Î Ï Ù
 * 
 * Z X - V B . H G , K
 * Æ ẞ ¿           •  
 */

static uint8_t const matrix_ergol_az_dead_shift_key[8][12][3] = 
{
    { CMD_VOID,          PLAIN(KEY_F2),     PLAIN(KEY_F3),     PLAIN(KEY_F4),     PLAIN(KEY_F5),     PLAIN(KEY_F6),     PLAIN(KEY_F7),     PLAIN(KEY_F8),     PLAIN(KEY_F9),     PLAIN(KEY_F10),    PLAIN(KEY_F11),    CMD_VOID          },
    { CMD_VOID,          PLAIN(KEY_F1),     _________________, _________________, _________________, _________________, _________________, _________________, _________________, _________________, PLAIN(KEY_F12),    CMD_VOID          },
    { CMD_VOID,          EURO,              _________________, _________________, _________________, _________________, _________________, _________________, _________________, _________________, AT,                CMD_VOID          },
    { CMD_VOID,          LEFT_GQT,          RGHT_GQT,          DOLLAR,            PERCENT,           _________________, _________________, CARET,             AMPS,              STAR,              HASH,              CMD_VOID          },
    { UC_ACIR,           UC_CCDL,           UC_OE,             UC_OCIR,           CMD_VOID,          _________________, _________________, CMD_VOID,          CMD_VOID,          UNDER,             {0, 0, 0},         UC_UCIR           },
    { UC_AGRAV,          UC_EACUT,          UC_EGRAV,          UC_ECIR,           UC_NTILD,          PLAIN(KEY_ESC),    PLAIN(KEY_DEL),    CMD_VOID,          CMD_VOID,          UC_ICIR,           UC_IDIA,           UC_UGRAV          },
    { UC_AESH,           ESZETT,            UD_QMARK,          CMD_VOID,          CMD_VOID,          PLAIN(KEY_TAB),    PLAIN(KEY_ENTER),  CMD_VOID,          CMD_VOID,          CMD_VOID,          BULLET,            CMD_VOID          },
    { {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0}         }
 //   KEY_LCTRL,         KEY_LGUI,          KEY_FN,            KEY_LSHIFT,        KEY_BSPACE,        KEY_LALT,          KEY_RALT,          KEY_SPACE,         KEY_RSHIFT,        KEY_FN,            KEY_RGUI,          KEY_RCTRL
};


// ---------------------------------------------------------------------------//
// DOUBLE DEAD-KEY LAYER
// ---------------------------------------------------------------------------//
// There should be a layer for double dead key
// For DK, P -> ô, but DK, DK, O -> ö
// There isn't much here, may be it could be enriched
/* 
 * 1 2 3 4 5 6 7 8 9 0
 * NOTHING HERE        
 * 
 * Q C O P W J M D ! Y
 *     ö   ẅ         ÿ
 * 
 * A S E N F L R T I U
 * ä   ë         ẗ ï ü
 * 
 * Z X - V B . H G , K
 *   ẍ         ḧ   ·  
 */

// ---------------------------------------------------------------------------//
// DOUBLE DEAD-KEY SHIFT LAYER
// ---------------------------------------------------------------------------//
// Same as above but in capital layer


// ---------------------------------------------------------------------------//
// ALT_GR LAYER
// ---------------------------------------------------------------------------//
// There has to be another layer for AltGr for symbols (math and programming)
// This one will definitely have regular keys and some combinations 
/* 
 * 1 2 3 4 5 6 7 8 9 0
 * ₁ ₂ ₃ ₄ ₅ ₆ ₇ ₈ ₉ ₀
 * 
 * Q C O P W J M D ! Y
 * ^ < > $ % @ & * ' `
 * 
 * A S E N F L R T I U
 * { ( ) } = \ + - / "
 * 
 * Z X - V B . H G , K
 * ~ [ ] _ # | ! ; : ?
 */


// ---------------------------------------------------------------------------//
// ALT_GR SHIFT LAYER
// ---------------------------------------------------------------------------//
// And if there is some room left: AltGr+Shift. Not much here except × ≠ ÷ ≤ ≥ ±
// Many places are some kind of dead-key
/* 
 * 1 2 3 4 5 6 7 8 9 0
 * ₁ ₂ ₃ ₄ ₅ ₆ ₇ ₈ ₉ ₀
 * 
 * Q C O P W J M D ! Y
 *   ≤ ≥   ‰     ×    
 * 
 * A S E N F L R T I U
 *         ≠   ±   ÷  
 * 
 * Z X - V B . H G , K
 *       –   ¦ ¬   :  
 */


// Do not remove this, it breaks the build (yes, but why ?)
static uint8_t const vowelSet[] =
{
    0,
    KEY_A,
    KEY_I,
    KEY_U,
    KEY_E,
    KEY_O,
    KEY_Y
};

static uint8_t const mode_keys[KANA_MAX + 1][5] =
{
    {KEY_O, KEY_F, KEY_F, KEY_ENTER},            // OFF
    {KEY_E, KEY_R, KEY_MINUS, KEY_A, KEY_ENTER}, // Ergol azerty
    {KEY_E, KEY_R, KEY_MINUS, KEY_Q, KEY_ENTER}, // Ergol qwerty-intl
};


static uint8_t mode;  // Is Ergol emulation OFF, ON for Azerty or ON for Qwerty
static uint8_t led;
static uint8_t ime;

static uint8_t state; // initial, dead-key or double dead-key
#define STATUS_INITIAL  0
#define STATUS_1DK      1
#define STATUS_2DK      2

/*
 * Status transitions when hitting the dead key or escape
 * 
 * /------|-----|-----|-----\
 * |      | Ini | 1DK | 2DK |
 * |------|-----|-----|-----|
 * | DK   | 1DK | 2DK | Ini |
 * | ESC  | Ini | Ini | Ini |
 * \------|-----|-----|-----/
 * 
 * Esc, Tab, Del, Backspace & Enter all reset the state 
 * in ADDITION to their normal behavior.
 */




void initKeyboardKana(void)
{
    mode = eeprom_read(EEPROM_KANA);
    if (KANA_MAX < mode)
        mode = 0;

    led = eeprom_read(EEPROM_LED);
    if (LED_MAX < led)
        led = LED_DEFAULT;

    ime = eeprom_read(EEPROM_IME);
    if (IME_MAX < ime)
        ime = 0;
    
    state = STATUS_INITIAL;
}


int8_t is_ergol_mode(const uint8_t* current)
{
    return mode && 
            !(current[0] & (MOD_ALT | MOD_CONTROL | MOD_GUI)) && 
            !(current[1] & (MOD_FN | MOD_PAD));
}

void switch_ergol(void)
{
    ++mode;
    if (KANA_MAX < mode)
        mode = 0;
    eeprom_write(EEPROM_KANA, mode);
    emit_ergol_name();
}

void emit_ergol_name(void) {
    emitStringN(mode_keys[mode], 5);    
}

// IT SEEMS THERE IS NOT SUCH THING AS "keep the modifiers"
// There is a modifier global variable (bitmask), which could be sent in current/processed [0]
// But each key (shift, ctrl, alt, etc) is also in current/processed
// NEW FINDING !!! The pressed modifier keys are not in the 'current' buffer (see the onPressed function)
// But you can totally put them here, what does it do ?
// NEWER FINDING !!! The modifiers are to be put as a bit mask in report[0]
// Even the fnKeys layout does this

// When on a dead-key layer, hitting a key that is not map should return to the base layer and emit nothing
int8_t process_keys_ergol(const uint8_t* current, const uint8_t* processed, uint8_t* report)
{
    uint8_t ctrl = current[0] | MOD_SHIFT;
    uint8_t alt = current[0] | MOD_LEFTALT;
    
    // Whatever the state, if Ctrl or Alt are pressed, this is a regular keyboard shortcut being used.
    // Just emit the base keys and then reset the state to initial    
    if (ctrl || alt) {
        state = STATUS_INITIAL;
        
        return process_keys_ergol_base_layer(current, processed, report);
    }
    
    // If Shift is pressed in any state, this is a layer selection
    
    // If AltGr is pressed in initial state, this is layer selection
    // If AltGr is pressed in any other state: not sure what to do
    
    switch (state) {
    case STATUS_INITIAL:
        return process_keys_ergol_base_layer(current, processed, report);

    case STATUS_1DK:
        return XMIT_NONE;

    case STATUS_2DK:
        return XMIT_NONE;
        
    default:
        return XMIT_NONE;
    }
}

uint8_t process_keys_ergol_base_layer(const uint8_t* current, const uint8_t* processed, uint8_t* report)
{
    uint8_t modifiers = current[0];
    
    uint8_t count = 2;
    for (int8_t i = 2; i < 8; ++i) {
        uint8_t code = current[i];

//        if (code == 58) {
//            // Maybe check for Ctrl or Alt modifiers ?
//            state = STATUS_1DK;
//            TODO
//        }

        report[count++] = get_key_ergol(code);
    }
    
    report[0] = modifiers;
    
    return XMIT_NORMAL;
}

uint8_t get_key_ergol(uint8_t code)
{
    uint8_t row = code / 12;
    uint8_t column = code % 12;

    return matrix_ergol_az[row][column];
}

// FOR REFERENCE: the original qwerty layer that matches the picture at 
// https://www.esrille.com/keyboard/img/qu-xc.png
//static uint8_t const matrixQwerty[8][12] =
//{
//    KEY_LEFT_BRACKET, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_EQUAL,
//    KEY_GRAVE_ACCENT, KEY_F1, 0, 0, 0, 0, 0, 0, 0, 0, KEY_F12, KEY_BACKSLASH,
//    KEY_RIGHT_BRACKET, KEY_1, 0, 0, 0, 0, 0, 0, 0, 0, KEY_0, KEY_MINUS,
//    KEY_CAPS_LOCK, KEY_2, KEY_3, KEY_4, KEY_5, 0, 0, KEY_6, KEY_7, KEY_8, KEY_9, KEY_QUOTE,
//    KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, 0, 0, KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P,
//    KEY_A, KEY_S, KEY_D, KEY_F, KEY_G, KEY_ESCAPE, KEY_APPLICATION, KEY_H, KEY_J, KEY_K, KEY_L, KEY_SEMICOLON,
//    KEY_Z, KEY_X, KEY_C, KEY_V, KEY_B, KEY_TAB, KEY_ENTER, KEY_N, KEY_M, KEY_COMMA, KEY_PERIOD, KEY_SLASH,
//    KEY_LEFTCONTROL, KEY_LEFT_GUI, KEY_FN, KEY_LEFTSHIFT, KEY_BACKSPACE, KEY_LEFTALT, KEY_RIGHTALT, KEY_SPACEBAR, KEY_RIGHTSHIFT, KEY_FN, KEY_RIGHT_GUI, KEY_RIGHTCONTROL
//};
