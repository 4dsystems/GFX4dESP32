// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 4D Systems Pty Ltd

#ifndef _TEXT_WINDOW_X_H_
#define _TEXT_WINDOW_X_H_

#include <Arduino.h>
#include <Print.h>
#include "gfx4desp32.h"

#define TWX_DEFAULT_HISTORY 2048
#define TWX_MAX_CMD_LEN     256

// Single-byte cursor & edit control codes (in addition to ANSI ESC [ sequences)
#define TWX_KEY_LEFT        0x11
#define TWX_KEY_RIGHT       0x12
#define TWX_KEY_DEL         0x10
#define TWX_KEY_HOME        0x01
#define TWX_KEY_END         0x05

#define TWX_KEY_LEFT_UART	0x82
#define TWX_KEY_RIGHT_UART	0x83
#define TWX_KEY_UP_UART		0x80
#define TWX_KEY_DOWN_UART	0x81


// Command history capacity & single-byte Up/Down codes (in addition to ANSI ESC [ A / B)
#define TWX_CMD_HISTORY_MAX 16
#define TWX_KEY_UP          0x13
#define TWX_KEY_DOWN        0x14

enum TWXFontType : uint8_t {
    TWX_FONT_NONE = 0,
    TWX_FONT_SYS,       // gfx.Font(uint8_t)
    TWX_FONT_PTR        // gfx.Font(const uint8_t*, bool)
};

struct TWXCharCell {
    char ch;
    int16_t x;
    int16_t y;
    uint16_t width;
    uint16_t height;
    uint16_t fgColor;
    uint16_t bgColor;
    TWXFontType fontType;
    uint8_t sysFontId;
    const uint8_t* fontPtr;
    bool fontFlag;
};

class TextWindowX : public Print {
  public:
    TextWindowX(gfx4desp32* gfxInstance, size_t maxCells = TWX_DEFAULT_HISTORY);
    ~TextWindowX();
 
    // Window creation and control
    void create(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t bgColor, uint16_t fgColor, uint16_t borderColor = 0);
    void clear(void);
    void restore(void);
    void backspace(void);

    // Selectable font wrappers (supports both system IDs and custom font pointers)
    void setFont(uint8_t sysFont);
    void setFont(const uint8_t* font, bool flag = true);

    // Colors and visibility
    void setColors(uint16_t fgColor, uint16_t bgColor);
    void setTextColor(uint16_t fgColor);
    void setBackgroundColor(uint16_t bgColor);
    void setAutoScroll(bool enable);

    // Command capture & interactive line editing
    bool commandAvailable(void);
    String readCommand(void);
    void clearCommandBuffer(void);
    void beginInput(void);                  // Locks everything printed so far as read-only prompt
    void setCursorEnabled(bool enable);     // Show/hide inverse blinking cursor
    void setCursorBlinkRate(uint16_t ms);   // Set cursor blink interval (default 500 ms)
    void updateCursor(void);                // Call in loop() to animate cursor blink
    void keyIn(uint8_t c);                  // Feed keyboard / Serial input bytes

    // Layout & positioning helpers
    void setWordWrap(bool enable);
    void Cls(void);
    void Cls(uint16_t bgColor);
    void MoveTo(uint16_t col, uint16_t row);     // Character column & row (0-based)
    void MoveToXY(int16_t x, int16_t y);         // Pixel-exact window-relative coordinates
    void printAt(uint16_t col, uint16_t row, const char* str);
    void printAt(uint16_t col, uint16_t row, const String& str);

    // Transparent background compositing
	void clearCommandHistory(void);

    // Print override (routes all print/println/printf calls)
    virtual size_t write(uint8_t c) override;
    virtual size_t write(const uint8_t *buffer, size_t size) override;
    using Print::write;

  private:
    gfx4desp32* _gfx;
    TWXCharCell* _cells;
    size_t _maxCells;
    size_t _cellCount;
    char _cmdHistory[TWX_CMD_HISTORY_MAX][TWX_MAX_CMD_LEN];
    char _cmdDraft[TWX_MAX_CMD_LEN];
    size_t _histCount;
    int16_t _histIndex; // -1 = editing live draft; 0 .. _histCount-1 = browsing history

    void drawGlyphXY(int16_t x, int16_t y, char ch, uint16_t fg, uint16_t bg, const TWXCharCell* cell = nullptr);
	void pushCommandHistory(const char* cmd);
    void recallHistory(int16_t direction); // -1 = older (Up), +1 = newer (Down)
    void replaceCurrentInput(const char* text);
    // Window geometry
    int16_t _winX;
    int16_t _winY;
    int16_t _winW;
    int16_t _winH;
    int16_t _curX;
    int16_t _curY;
    uint16_t _lineHeight;

    // Styling
    uint16_t _fgColor;
    uint16_t _bgColor;
    uint16_t _borderColor;
    bool _hasBorder;
    bool _autoScroll;

    // Active font state
    TWXFontType _fontType;
    uint8_t _sysFontId;
    const uint8_t* _fontPtr;
    bool _fontFlag;

    // Command line & cursor editing state
    char _cmdBuf[TWX_MAX_CMD_LEN];
    size_t _cmdLen;
    size_t _cmdCursor;
    size_t _inputStartCell;
    String _lastCmd;
    bool _cmdReady;
	bool _isCreated = false;
    bool _isKeyInput = false;

    bool _cursorEnabled;
    bool _cursorVisible;
    uint16_t _cursorBlinkMs;
    uint32_t _lastBlinkMs;
    uint8_t _escState;

    // Internal helpers
    void applyActiveFont(void);
    void applyCellFont(const TWXCharCell& cell);
    uint16_t measureFontHeight(char c = 'W');
    void newLine(void);
    void scrollUp(uint16_t pixels);
    void pushCell(const TWXCharCell& cell);
    void drawFrameAndClear(void);

    void drawCursor(bool show);
    void moveEditCursor(int16_t delta);
    void insertCharAtCursor(char c);
    void deleteCharAtCursor(bool forwardDelete);
    void reflowInputFrom(size_t cellOffset);

    bool _wordWrap;
    bool _justWrapped;
    bool wrapCurrentWord(uint16_t incomingCharW);
    //void MergeFrameBufferAreasPPA(uint8_t fbto, uint8_t fbfrom1, uint8_t fbfrom2, int x, int y, int ww, int hh, int alph);
};

#endif // _TEXT_WINDOW_X_H_