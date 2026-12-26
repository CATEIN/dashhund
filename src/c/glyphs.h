#pragma once

// Capital letters as strokes on an 8 x 12 grid, drawn to the same angle rules as the icons.
// Each stroke is a run of x,y pairs (y in hex); a space starts a new stroke.
#define GLYPH_W 8
#define GLYPH_H 12

static const char *const GLYPHS[26] = {
  "0C033050838C 0787",               // A
  "0060828466888A6C0C00 0666",       // B
  "82602002" "0A2C6C8A",             // C
  "00508389" "5C0C00",               // D
  "80000C8C 0666",                   // E
  "80000C 0666",                     // F
  "826020020A2C6C8A8757",            // G
  "000C 808C 0686",                  // H
  "404C 1070 1C7C",                  // I
  "808A6C2C0A08",                    // J
  "000C 80268C 0626",                // K
  "000C8C",                          // L
  "0C0044808C",                      // M
  "1C107C70",                        // N
  "2060828A6C2C0A0220",              // O
  "0C00608285" "6707",               // P
  "2060828A6C2C0A0220 598C",         // Q
  "0C00608285" "6707 378C",          // R
  "826020020426" "66888A6C2C0A",     // S
  "0080 404C",                       // T
  "000A2C6C8A80",                    // U
  "004C80",                          // V
  "000C488C80",                      // W
  "107C 701C",                       // X
  "0002468280 464C",                 // Y
  "10701C7C",                        // Z
};

static const char *const NUMBER_GLYPHS[10] = {
  "2060828A6C2C0A0220 3953",               // 0
  "2240 404C 1C7C",                        // 1
  "02206082840C8C",                        // 2
  "022060828466888A6C2C0A 3666",           // 3
  "6C60060888",                            // 4
  "80000565878A6C2C0A",                    // 5
  "826020020A2C6C8A886606",                // 6
  "00802C",                                // 7
  "2060828466888A6C2C0A0826040220 2666",   // 8
  "0A2C6C8A82602002042686",                // 9
};
