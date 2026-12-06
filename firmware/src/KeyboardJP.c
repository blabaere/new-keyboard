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

// Define shorter names for keys, to make at least the base layer more readable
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

#define PREFIX_FORWD       0 // Send the first param key, (keep any modifier)
// IT SEEMS THERE IS NOT SUCH THING AS "keep the modifiers"
// There is a modifier global variable (bitmask), which could be sent in current/processed [0]
// But each key (shift, ctrl, alt, etc) is also in current/processed
// NEW FINDING !!! The pressed modifier keys are not in the 'current' buffer (see the onPressed function)
// But you can totally put them here, what does it do ?
// NEWER FINDING !!! The modifiers are to be put as a bit mask in report[0]
// Even the fnKeys layout does this

#define PREFIX_PLAIN       1 // Send the first param key (reset Shift & AltGr)
#define PREFIX_ALT01       2 // Send the two param keys after emiting Alt + 0, 1 (reset any previous modifier)
#define PREFIX_ALT02       3 // Send the two param keys after emiting Alt + 0, 2 (reset any previous modifier)
#define PREFIX_ALTGR       4 // Send the first param key with AltGr modifier (reset any previous modifier)
#define PREFIX_SHIFT       5 // Send the first param key (set Shift & reset AltGr)

#define FORWD(X)    {PREFIX_FORWD, X, 0}
#define PLAIN(X)    {PREFIX_PLAIN, X, 0}
#define ALT01(X, Y) {PREFIX_ALT01, KP_ ## X, KP_ ## Y}
#define ALT02(X, Y) {PREFIX_ALT02, KP_ ## X, KP_ ## Y}
#define ALTGR(X)    {PREFIX_ALTGR, X, 0}
#define SHIFT(X)    {PREFIX_SHIFT, X, 0}

#define CMD_EURO     ALT01(2, 8)             // Euro sign:              €
#define CMD_AT       ALTGR(KEY_0)            // At:                     @
#define CMD_LGQT     ALT01(7, 1)             // Left guillemet quote:   «
#define CMD_RGQT     ALT01(8, 1)             // Right guillemet quote:  »
#define CMD_DOLLAR   PLAIN(KEY_RBRCKT)       // Dollar sign:            $
#define CMD_PERCNT   PLAIN(KEYPAD_PERCENT)   // Percent:                %
#define CMD_CARET    PLAIN(KEYPAD_HAT)       // Caret:                  ^
#define CMD_AMPS     PLAIN(KEYPAD_AND)       // Ampersand:              &
#define CMD_STAR     PLAIN(KEYPAD_MULTIPLY)  // Asterisk:               *
#define CMD_HASH     PLAIN(KEYPAD_HASH)      // Hash:                   #
//#define CMD_SEMICOL  SHIFT(KEY_COMMA)        // Semi-colon:             ;
// ---------------------------------------------------------------------------//
// BASE LAYER
// ---------------------------------------------------------------------------//
// Keys for emulating Ergol on Azerty hosts.
// All positions in the grid seem to match a "regular" Azerty .
// But that's true only if "regular" includes the generous keypad definition.
// Of course the dead-key does not match but this one will have to be hard-code
static uint8_t const matrix_ergol_az[8][12] =
{   // TODO reuse the 4 outermost keys for something useful, like Insert …
    KEY_LBRCKT, KEY_F2,     KEY_F3,     KEY_F4,     KEY_F5,     KEY_F6,     KEY_F7,     KEY_F8,     KEY_F9,     KEY_F10,    KEY_F11,    KEY_EQUAL,
    KEY_APP,    KEY_F1,     0,          0,          0,          0,          0,          0,          0,          0,          KEY_F12,    KEY_BSLASH,
    KEY_RBRCKT, KEYPAD_1,   0,          0,          0,          0,          0,          0,          0,          0,          KEYPAD_0,   KEY_MINUS,
    KEY_NUBS,   KEYPAD_2,   KEYPAD_3,   KEYPAD_4,   KEYPAD_5,   0,          0,          KEYPAD_6,   KEYPAD_7,   KEYPAD_8,   KEYPAD_9,   KEY_QUOTE,
    KEY_A,      KEY_C,      KEY_O,      KEY_P,      KEY_Z,      0,          0,          KEY_J,      KEY_SEMICO ,KEY_D,      VOID_KEY,   KEY_Y,
    KEY_Q,      KEY_S,      KEY_E,      KEY_N,      KEY_F,      KEY_ESC,    KEY_DEL,    KEY_L,      KEY_R,      KEY_T,      KEY_I,      KEY_U,
    KEY_W,      KEY_X,      KP_MINUS,   KEY_V,      KEY_B,      KEY_TAB,    KEY_ENTER,  KP_DOT,     KEY_H,      KEY_G,      KEY_M,      KEY_K,
    KEY_LCTRL,  KEY_LGUI,   KEY_FN,     KEY_LSHIFT, KEY_BSPACE, KEY_LALT,   KEY_RALT,   KEY_SPACE,  KEY_RSHIFT, KEY_FN,     KEY_RGUI,   KEY_RCTRL
};

// ---------------------------------------------------------------------------//
// SHIFT LAYER
// ---------------------------------------------------------------------------//
// IT SEEMS LIKE THE SHIFT MODIFIER WILL NEED SOME SPECIAL HANDLING TOO
// Otherwise, how is "Shift + 1" supposed to result in "€" ?
/* 
 * € « » $ % ^ & * # @
 * 
 * Q C O P W J M D ! Y
 * 
 * A S E N F L R T I U
 * 
 * Z X ? V B : H G ; K
 */
// Maybe the whole "FORWRD" idea does not hold ?
// Maybe there should be a "SHIFT" command instead ?
// Not sure but likely. What to do when being sent Ctrl+Shift+Whatever ?
// That probably means we can't handle a keyboard shortcut that requires a key/symbol sitting on the shift layer 
// And the interpreter must always set the shift modifier according to the layer definition

static uint8_t const matrix_ergol_az_shift[8][12][3] = 
{
    { FORWD(KEY_LBRCKT), FORWD(KEY_F2),     FORWD(KEY_F3),     FORWD(KEY_F4),     FORWD(KEY_F5),     FORWD(KEY_F6),     FORWD(KEY_F7),     FORWD(KEY_F8),     FORWD(KEY_F9),     FORWD(KEY_F10),    FORWD(KEY_F11),    FORWD(KEY_EQUAL)  },
    { FORWD(KEY_APP),    FORWD(KEY_F1),     {0              }, {0              }, {0              }, {0              }, {0              }, {0              }, {0          },     {0           },    FORWD(KEY_F12),    FORWD(KEY_BSLASH) },
    { FORWD(KEY_RBRCKT), CMD_EURO,          {0              }, {0              }, {0              }, {0              }, {0              }, {0              }, {0          },     {0           },    CMD_AT,            FORWD(KEY_MINUS)  },
    { FORWD(KEY_NUBS),   CMD_LGQT,          CMD_RGQT,          CMD_DOLLAR,        CMD_PERCNT,        {0              }, {0              }, CMD_CARET,         CMD_AMPS,          CMD_STAR,          CMD_HASH,          FORWD(KEY_QUOTE)  },
    { FORWD(KEY_A),      FORWD(KEY_C),      FORWD(KEY_O),      FORWD(KEY_P),      FORWD(KEY_Z),      {0              }, {0              }, FORWD(KEY_J),      FORWD(KEY_SEMICO), FORWD(KEY_D),      {0, 0, 0},         FORWD(KEY_Y)      },
    { FORWD(KEY_Q),      FORWD(KEY_S),      FORWD(KEY_E),      FORWD(KEY_N),      FORWD(KEY_F),      FORWD(KEY_ESC),    FORWD(KEY_DEL),    FORWD(KEY_L),      FORWD(KEY_R),      FORWD(KEY_T),      FORWD(KEY_I),      FORWD(KEY_U)      },
    { FORWD(KEY_W),      FORWD(KEY_X),      FORWD(KEY_M),      FORWD(KEY_V),      FORWD(KEY_B),      FORWD(KEY_TAB),    FORWD(KEY_ENTER),  FORWD(KEY_M),      FORWD(KEY_H),      FORWD(KEY_G),      PLAIN(KEY_PERIOD), FORWD(KEY_K)      },
    { {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0},         {0, 0, 0}         }
 //   KEY_LCTRL,         KEY_LGUI,          KEY_FN,            KEY_LSHIFT,        KEY_BSPACE,        KEY_LALT,          KEY_RALT,          KEY_SPACE,         KEY_RSHIFT,        KEY_FN,            KEY_RGUI,          KEY_RCTRL
};

// ---------------------------------------------------------------------------//
// DEAD-KEY LAYER
// ---------------------------------------------------------------------------//
// What is needed here is not a single key code per cell but a key combination
// for example where 'à' is expected, there should be something that would generate the sequence Alt + 0,2,2,4
// But some cells should be empty, or maybe a regular key code
// All symbols in CP-1252 are combinations starting with Alt + 0,1 or Alt + 0,2

// This means a value in that kind of layer is command stating which modifiers should be set and which keys should be emitted.
// Three bytes should be enough to represent everything: prefix, x & y
// First byte: a prefix stating how to interpret the next two bytes
//  - BASIC: just pass the value of x, keeping the modifiers unchanged
//  - ALT01: expand to Left Alt + 0, 1, x, y
//  - ALT02: expand to Left Alt + 0, 2, x, y
//  - ALTGR: expand to Right Alt + x

// So for example to type 'a', the complex value should be { 0, KEY_Q, 0}
// The first 0 means regular key without any modifier
// KEY_Q because this is what maps to 'a' in Azerty
// And then 0 as a filler, should not be read by the interpreter

// Example with combo, 'à' should be {3, 2, 4}
// First bit set to 1 to indicate an Alt combo
// Second bit set to 1 to indicate Alt + 0,2 as opposed to Alt + 0,1
// Every other bit set to 0 so the first byte is 3, which should be interpreted as an Alt02 combo
// The next bytes are 2, 4 because we want to emit Alt + 0, 2, 2, 4

// Non-breaking space should be {1, 6, 0} because we want to emit Alt + 0, 1, 6, 0

#define CMD_ACIR     ALT02(2, 6)             // A-circumflex: â
#define CMD_CCDL     ALT02(3, 1)             // C with cedilla: ç
#define CMD_OE       ALT01(5, 6)             // Œthel : œ
#define CMD_OCIR     ALT02(4, 4)             // O-circumflex: ô
#define CMD_MICRO    ALT01(8, 1)             // Micro: µ
#define CMD_UCIR     ALT02(5, 1)             // U-circumflex: û
#define CMD_AGRAV    PLAIN(KEY_0)            // A-grave: à
#define CMD_EACUT    PLAIN(KEY_1)            // E-acute: é
#define CMD_EGRAV    PLAIN(KEY_7)            // E-grave: è
#define CMD_ECIR     ALT01(3, 4)             // E-circumflex: ê
#define CMD_NTILD    ALT02(4, 1)             // N-tilda: ñ



static uint8_t const matrix_ergol_az_dead_key[8][12][3] = 
{
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{0, 0, 0}, {0, 0, 0}, {0      }, {0      }, {0      }, {0      }, {0      }, {0      }, {0      }, {0      }, {0, 0, 0}, {0, 0, 0}},
    {{0, 0, 0}, {0, 0, 0}, {0      }, {0      }, {0      }, {0      }, {0      }, {0      }, {0      }, {0      }, {0, 0, 0}, {0, 0, 0}},
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0      }, {0      }, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0      }, {0      }, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}
};

// here ' ' means "not mapped" and '₀' means "special case"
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
