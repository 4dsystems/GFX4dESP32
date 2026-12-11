// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 4D Systems Pty Ltd

#include "TextWindowX.h"

TextWindowX::TextWindowX(gfx4desp32* gfxInstance, size_t maxCells) {
  _gfx = gfxInstance;
  _maxCells = maxCells;
  _cellCount = 0;
  _cells = nullptr;

  _winX = 0;
  _winY = 0;
  _winW = 100;
  _winH = 100;
  _curX = 0;
  _curY = 0;
  _lineHeight = 16;

  _fgColor = 0xFFFF;  // WHITE
  _bgColor = 0x0000;  // BLACK
  _borderColor = 0x0000;
  _hasBorder = false;
  _autoScroll = true;

  _fontType = TWX_FONT_SYS;
  _sysFontId = 1;
  _fontPtr = nullptr;
  _fontFlag = true;

  _cmdLen = 0;
  _cmdCursor = 0;
  _inputStartCell = 0;
  _cmdBuf[0] = '\0';
  _cmdReady = false;

  _cursorEnabled = false;
  _cursorVisible = false;
  _cursorBlinkMs = 500;
  _lastBlinkMs = 0;
  _escState = 0;

  _wordWrap = true;
  _justWrapped = false;
  
  _histCount = 0;
  _histIndex = -1;
  _cmdDraft[0] = '\0';
}

TextWindowX::~TextWindowX() {
  if (_cells) {
    free(_cells);
    _cells = nullptr;
  }
}

/****************************************************************************/
/*!
  @brief  creates a Text Window with given parameters
  @param  x - x top left position of Text Window
  @param  y - y top left position of Text Window
  @param  w - width of Text Window
  @param  h - height of Text Window
  @param  bgColor - background color
  @param  fgColor - foreground text color 
  @param  borderColor - sets optional border color. if no border needed set to bgColor  
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::create(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t bgColor, uint16_t fgColor, uint16_t borderColor) {
  _winX = x;
  _winY = y;
  _winW = w;
  _winH = h;
  _bgColor = bgColor;
  _fgColor = fgColor;

  if (!_cells && _maxCells > 0) {
    _cells = (TWXCharCell*)ps_malloc(_maxCells * sizeof(TWXCharCell));
    if (!_cells) {
      _cells = (TWXCharCell*)malloc(_maxCells * sizeof(TWXCharCell));
    }
  }

  if (borderColor != 0 && borderColor != bgColor) {
    _borderColor = borderColor;
    _hasBorder = true;
  } else {
    _hasBorder = false;
  }
  _isCreated = true;
  clear();
}

void TextWindowX::drawFrameAndClear(void) {
  if (!_gfx) return;
  if (_hasBorder) {
    _gfx->Rectangle(_winX - 1, _winY - 1, _winX + _winW, _winY + _winH, _borderColor);
  }
  _gfx->RectangleFilled(_winX, _winY, _winX + _winW - 1, _winY + _winH - 1, _bgColor);
}

/****************************************************************************/
/*!
  @brief  clears the Text Window area to background color
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::clear(void) {
  _cursorVisible = false;
  _cellCount = 0;
  _inputStartCell = 0;
  _curX = _winX;
  _curY = _winY;
  _gfx->storeTextParameters();
  applyActiveFont();
  _gfx->restoreTextParameters();
  _lineHeight = measureFontHeight();
  drawFrameAndClear();
}

/****************************************************************************/
/*!
  @brief  sets the system font
  @param  sysFont - 1 or 2 as system fonts
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::setFont(uint8_t sysFont) {
    bool wasVisible = _cursorVisible;
    if (wasVisible) drawCursor(false);

    _fontType = TWX_FONT_SYS;
    _sysFontId = sysFont;
    _fontPtr = nullptr;

    uint16_t h = measureFontHeight('W');
    if (_curX == _winX) {
        _lineHeight = h;
    } else if (h > _lineHeight) {
        _lineHeight = h;
    }

    if (_autoScroll && (_curY + _lineHeight > _winY + _winH)) {
        uint16_t overflow = (_curY + _lineHeight) - (_winY + _winH);
        scrollUp(overflow);
    }

    if (wasVisible) drawCursor(true);
}

/****************************************************************************/
/*!
  @brief  sets fonts created in Workshop
  @param  font - typically named IFont1, IFont ...
  @param  flag - true if using a compressed font in program flash 
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::setFont(const uint8_t* font, bool flag) {
    bool wasVisible = _cursorVisible;
    if (wasVisible) drawCursor(false);

    _fontType = TWX_FONT_PTR;
    _fontPtr = font;
    _fontFlag = flag;

    uint16_t h = measureFontHeight('W');
    if (_curX == _winX) {
        _lineHeight = h;
    } else if (h > _lineHeight) {
        _lineHeight = h;
    }

    if (_autoScroll && (_curY + _lineHeight > _winY + _winH)) {
        uint16_t overflow = (_curY + _lineHeight) - (_winY + _winH);
        scrollUp(overflow);
    }

    if (wasVisible) drawCursor(true);
}

/****************************************************************************/
/*!
  @brief  set background and foreground color of text
  @param  fgColor - foreground text color
  @param  bgColor - background text color 
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::setColors(uint16_t fgColor, uint16_t bgColor) {
  _fgColor = fgColor;
  _bgColor = bgColor;
}

/****************************************************************************/
/*!
  @brief  set just foreground color of text
  @param  fgColor - foreground text color
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::setTextColor(uint16_t fgColor) {
  _fgColor = fgColor;
}

/****************************************************************************/
/*!
  @brief  set just background color of text
  @param  bgColor - background text color 
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::setBackgroundColor(uint16_t bgColor) {
  _bgColor = bgColor;
}

/****************************************************************************/
/*!
  @brief  enable auto scrolling text
  @param  enable - bool, true to enable. Enabled as default
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::setAutoScroll(bool enable) {
  _autoScroll = enable;
}

/****************************************************************************/
/*!
  @brief  set if rectangular cursor is shown
  @param  enable - bool, true to enable. Disabled as default
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::setCursorEnabled(bool enable) {
  if (_cursorVisible && !enable) {
    drawCursor(false);
  }
  _cursorEnabled = enable;
  if (enable) {
    _lastBlinkMs = millis();
    drawCursor(true);
  }
}

/****************************************************************************/
/*!
  @brief  set blink rate of cursor
  @param  ms - time between blinks in milliseconds
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::setCursorBlinkRate(uint16_t ms) {
  _cursorBlinkMs = ms;
}

/****************************************************************************/
/*!
  @brief  used in user code main loop to blink the cursor
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::updateCursor(void) {
  if (!_cursorEnabled || _cursorBlinkMs == 0) return;
  if (millis() - _lastBlinkMs >= _cursorBlinkMs) {
    _lastBlinkMs = millis();
    drawCursor(!_cursorVisible);
  }
}

void TextWindowX::beginInput(void) {
  _inputStartCell = _cellCount;
  _cmdLen = 0;
  _cmdCursor = 0;
  _cmdBuf[0] = '\0';
  if (_cursorEnabled) {
    _lastBlinkMs = millis();
    drawCursor(true);
  }
}

void TextWindowX::applyActiveFont(void) {
  if (!_gfx) return;

  if (_fontType == TWX_FONT_PTR && _fontPtr != nullptr) {
    _gfx->Font(_fontPtr, _fontFlag);
  } else {
    _gfx->Font(_sysFontId);
  }
}

void TextWindowX::applyCellFont(const TWXCharCell& cell) {
  if (!_gfx) return;

  if (cell.fontType == TWX_FONT_PTR && cell.fontPtr != nullptr) {
    _gfx->Font(cell.fontPtr, cell.fontFlag);
  } else {
    _gfx->Font(cell.sysFontId);
  }
}

uint16_t TextWindowX::measureFontHeight(char c) {
    if (!_gfx) return 16;
    _gfx->storeTextParameters();
	_gfx->TextWrap(false);
    applyActiveFont();
    uint16_t h = _gfx->charHeight(c);
    _gfx->restoreTextParameters();
    return (h > 0) ? h : 16;
}

void TextWindowX::pushCell(const TWXCharCell& cell) {
  if (!_cells || _maxCells == 0) return;

  if (_cellCount >= _maxCells) {
    memmove(&_cells[0], &_cells[1], (_maxCells - 1) * sizeof(TWXCharCell));
    _cellCount = _maxCells - 1;
    if (_inputStartCell > 0) _inputStartCell--;
  }
  _cells[_cellCount++] = cell;
}

void TextWindowX::newLine(void) {
    _curX = _winX;
    _curY += _lineHeight;
    _lineHeight = measureFontHeight('W');

    if (_curY + _lineHeight > _winY + _winH) {
        if (_autoScroll) {
            uint16_t overflow = (_curY + _lineHeight) - (_winY + _winH);
            scrollUp(overflow);
        } else {
            _curY = _winY;
        }
    }
}

void TextWindowX::scrollUp(uint16_t pixels) {
  if (!_gfx || pixels == 0) return;
    int fb = _gfx->GetFrameBuffer();
    _gfx->DrawToframebuffer(WIDGET_BUFFER);
    _gfx->DrawFrameBufferAreaXY(fb, _winX, _winY + pixels, _winX + _winW - 1, _winY + _winH - 1, _winX, _winY);
    _gfx->RectangleFilled(_winX, _winY + _winH - pixels, _winX + _winW - 1, _winY + _winH - 1, _bgColor);
    _gfx->DrawToframebuffer(fb);
    _gfx->DrawFrameBufferArea(WIDGET_BUFFER, _winX, _winY, _winX + _winW - 1, _winY + _winH - 1);

  if (_cells && _cellCount > 0) {
    size_t writeIdx = 0;
    size_t dropped = 0;
    for (size_t i = 0; i < _cellCount; i++) {
      _cells[i].y -= pixels;
      if (_cells[i].y >= _winY) {
        _cells[writeIdx++] = _cells[i];
      } else {
        dropped++;
      }
    }
    _cellCount = writeIdx;
    if (_inputStartCell >= dropped) {
      _inputStartCell -= dropped;
    } else {
      _inputStartCell = 0;
    }
  }

  _curY -= pixels;
  if (_curY < _winY) _curY = _winY;
}

void TextWindowX::backspace(void) {
  if (!_gfx || !_cells || _cellCount == 0) return;

  TWXCharCell last = _cells[--_cellCount];

  if (last.ch == '\n') {
    _curX = last.x;
    _curY = last.y;
    return;
  }

  _gfx->RectangleFilled(last.x, last.y, last.x + last.width - 1, last.y + last.height - 1, last.bgColor);
 
  _curX = last.x;
  _curY = last.y;
}

void TextWindowX::restore(void) {
    if (!_gfx) return;

    bool wasVisible = _cursorVisible;
    _cursorVisible = false;

    drawFrameAndClear();
    if (!_cells || _cellCount == 0) return;

    for (size_t i = 0; i < _cellCount; i++) {
        const TWXCharCell& c = _cells[i];
        if (c.ch == '\n') continue;

        drawGlyphXY(c.x, c.y, c.ch, c.fgColor, c.bgColor, &c);
    }

    if (wasVisible) drawCursor(true);
}

void TextWindowX::drawCursor(bool show) {
    if (!_gfx || !_isCreated || _cursorVisible == show) return;

    // Only use end-of-line block cursor when _cmdCursor is actually at the end of typed input
if (_cmdCursor < _cmdLen && _cells && _cellCount >= _cmdLen) {
        size_t inputBase = _cellCount - _cmdLen;
        size_t targetIdx = inputBase + _cmdCursor;

        // If _inputStartCell drifted or landed on '\n', find the actual start of the current input
        if (targetIdx >= _cellCount) {
            targetIdx = (_cellCount >= _cmdLen) ? (_cellCount - _cmdLen + _cmdCursor) : 0;
        }
        while (targetIdx < _cellCount && _cells[targetIdx].ch == '\n') {
            targetIdx++;
        }

        if (targetIdx < _cellCount) {
            const TWXCharCell& c = _cells[targetIdx];
            if (c.width > 0 && c.height > 0 &&
                c.x >= _winX && c.y >= _winY &&
                c.x + c.width <= _winX + _winW && c.y + c.height <= _winY + _winH) {

                if (show) {
                    _gfx->RectangleFilled(c.x, c.y, c.x + c.width - 1, c.y + c.height - 1, c.fgColor);
                    drawGlyphXY(c.x, c.y, c.ch, c.bgColor, c.fgColor, &c);
                } else {
                    _gfx->RectangleFilled(c.x, c.y, c.x + c.width - 1, c.y + c.height - 1, c.bgColor);
                    drawGlyphXY(c.x, c.y, c.ch, c.fgColor, c.bgColor, &c);
                }
                _cursorVisible = show;
                return;
            }
        }
    }

    // End-of-line block cursor at (_curX, _curY)
    _gfx->storeTextParameters();
	_gfx->TextWrap(false);
    applyActiveFont();
    int16_t curW = (int16_t)_gfx->charWidth(' ');
    int16_t curH = (int16_t)_gfx->charHeight('W');
    _gfx->restoreTextParameters();
    if (curW <= 0) curW = 8;
    if (curH <= 0) curH = 16;

    int16_t cx = _curX;
    int16_t cy = _curY;

    if (cx + curW > _winX + _winW) {
        cx = _winX;
        cy += _lineHeight;
    }
    if (cx < _winX || cy < _winY || cx + curW > _winX + _winW || cy + curH > _winY + _winH) {
        return;
    }

    uint16_t color = show ? _fgColor : _bgColor;
    _gfx->RectangleFilled(cx, cy, cx + curW - 1, cy + curH - 1, color);

    _cursorVisible = show;
}

void TextWindowX::moveEditCursor(int16_t delta) {
  drawCursor(false);
  if (delta < 0) {
    size_t step = (size_t)(-delta);
    _cmdCursor = (_cmdCursor > step) ? (_cmdCursor - step) : 0;
  } else if (delta > 0) {
    size_t step = (size_t)delta;
    _cmdCursor = (_cmdCursor + step < _cmdLen) ? (_cmdCursor + step) : _cmdLen;
  }
  if (_cursorEnabled) {
    _lastBlinkMs = millis();
    drawCursor(true);
  }
}
void TextWindowX::insertCharAtCursor(char c) {
    if (_cmdLen >= TWX_MAX_CMD_LEN - 1) return;
    drawCursor(false);

    // Compute exact start of editable input in _cells BEFORE modifying _cmdLen
    size_t inputBase = (_cells && _cellCount >= _cmdLen) ? (_cellCount - _cmdLen) : _cellCount;

    // 1. Insert character into _cmdBuf at _cmdCursor
    memmove(&_cmdBuf[_cmdCursor + 1], &_cmdBuf[_cmdCursor], _cmdLen - _cmdCursor + 1);
    _cmdBuf[_cmdCursor] = c;
    _cmdLen++;

    // 2. Fast path: appending at the end of the line
    if (_cmdCursor == _cmdLen - 1) {
        _cmdCursor++;
        _isKeyInput = true;
        write((uint8_t)c);
        _isKeyInput = false;
        if (_cursorEnabled) {
            _lastBlinkMs = millis();
            drawCursor(true);
        }
        return;
    }

    // 3. Mid-line insertion: insert at (inputBase + _cmdCursor) and reflow tail
    size_t insertIdx = inputBase + _cmdCursor;
    if (_cells && _cellCount < _maxCells) {
        if (insertIdx > _cellCount) insertIdx = _cellCount;
        memmove(&_cells[insertIdx + 1], &_cells[insertIdx], (_cellCount - insertIdx) * sizeof(TWXCharCell));
        _cellCount++;

        uint16_t newH = measureFontHeight(c);
        _cells[insertIdx] = {
            c, _winX, _winY,
            0, // width = 0 so reflowInputFrom() does not erase before drawing
            newH,
            _fgColor, _bgColor,
            _fontType, _sysFontId, _fontPtr, _fontFlag
        };
    }

    _cmdCursor++;
    reflowInputFrom(insertIdx);

    if (_cursorEnabled) {
        _lastBlinkMs = millis();
        drawCursor(true);
    }
}

void TextWindowX::deleteCharAtCursor(bool forwardDelete) {
    if (_cmdLen == 0) return;
    if (!forwardDelete && _cmdCursor == 0) return;
    if (forwardDelete && _cmdCursor >= _cmdLen) return;

    drawCursor(false);

    // Compute exact start of editable input in _cells BEFORE modifying _cmdLen
    size_t inputBase = (_cells && _cellCount >= _cmdLen) ? (_cellCount - _cmdLen) : _cellCount;
    size_t delPos = forwardDelete ? _cmdCursor : (_cmdCursor - 1);

    // 1. Remove character from _cmdBuf
    memmove(&_cmdBuf[delPos], &_cmdBuf[delPos + 1], _cmdLen - delPos);
    _cmdLen--;
    if (!forwardDelete) _cmdCursor--;

    // 2. Fast path: deleting the final character at the end of the line
    if (delPos == _cmdLen) {
        backspace();
        if (_cursorEnabled) {
            _lastBlinkMs = millis();
            drawCursor(true);
        }
        return;
    }

    // 3. Mid-line delete: erase old tail, remove cell at (inputBase + delPos), and reflow
    size_t delCellIdx = inputBase + delPos;
    if (_cells && delCellIdx < _cellCount) {
        for (size_t i = delCellIdx; i < _cellCount; i++) {
            const TWXCharCell& oldC = _cells[i];
            if (oldC.ch != '\n' && oldC.width > 0) {
                _gfx->RectangleFilled(oldC.x, oldC.y, oldC.x + oldC.width - 1, oldC.y + oldC.height - 1, oldC.bgColor);
            }
        }

        memmove(&_cells[delCellIdx], &_cells[delCellIdx + 1], (_cellCount - delCellIdx - 1) * sizeof(TWXCharCell));
        _cellCount--;
    }

    reflowInputFrom(delCellIdx);

    if (_cursorEnabled) {
        _lastBlinkMs = millis();
        drawCursor(true);
    }
}

void TextWindowX::reflowInputFrom(size_t cellOffset) {
    if (!_gfx || !_cells || cellOffset > _cellCount) return;

    if (cellOffset > 0 && cellOffset <= _cellCount) {
        const TWXCharCell& prev = _cells[cellOffset - 1];
        if (prev.ch == '\n') {
            _curX = _winX;
            _curY = prev.y + prev.height;
        } else {
            _curX = prev.x + prev.width;
            _curY = prev.y;
        }
    } else {
        _curX = _winX;
        _curY = _winY;
    }

    for (size_t i = cellOffset; i < _cellCount; i++) {
        const TWXCharCell& oldC = _cells[i];
        if (oldC.ch != '\n' && oldC.width > 0) {
            _gfx->RectangleFilled(oldC.x, oldC.y, oldC.x + oldC.width - 1, oldC.y + oldC.height - 1, oldC.bgColor);
        }
    }

    for (size_t i = cellOffset; i < _cellCount; i++) {
        TWXCharCell& c = _cells[i];
        if (c.ch == '\n') continue;

        _gfx->storeTextParameters();
		_gfx->TextWrap(false);
		_gfx->TextWrap(false);
        applyCellFont(c);
        c.width = (uint16_t)_gfx->charWidth(c.ch);
        _gfx->restoreTextParameters();

        if (_curX + c.width > _winX + _winW) {
            newLine();
        }

        drawGlyphXY(_curX, _curY, c.ch, c.fgColor, c.bgColor, &c);

        c.x = _curX;
        c.y = _curY;
        _curX += c.width;
    }
}

size_t TextWindowX::write(const uint8_t *buffer, size_t size) {
    if (!_gfx || !buffer || size == 0) return 0;

    // Hide cursor once before printing the entire string
    bool wasVisible = _cursorVisible;
    if (wasVisible) drawCursor(false);

    // Temporarily suppress cursor drawing during bulk string output
    bool prevEnabled = _cursorEnabled;
    _cursorEnabled = false;

    size_t n = 0;
    for (size_t i = 0; i < size; i++) {
        n += write(buffer[i]);
    }

    _cursorEnabled = prevEnabled;
    if (!_isKeyInput) {
        _inputStartCell = _cellCount;
    }

    // Restore cursor once at the final resting position
    if (wasVisible && _cursorEnabled) {
        _lastBlinkMs = millis();
        drawCursor(true);
    }
    return n;
}

/****************************************************************************/
/*!
  @brief  write a single character at cursor position in Text window
  @param  c - ASCII character
  @returns nothing
*/
/****************************************************************************/
size_t TextWindowX::write(uint8_t c) {
  if (!_gfx) return 0;
  bool wasVisible = _cursorVisible;
  if (wasVisible) drawCursor(false);
  // Handle Backspace (BS / DEL)
  if (c == '\b' || c == 0x7F) {
    if (_cmdLen > 0) {
      _cmdLen--;
      _cmdBuf[_cmdLen] = '\0';
      backspace();
    }
    if (wasVisible) drawCursor(true);
    return 1;
  }
  // Handle Carriage Return: return cursor to left margin without drawing cursor yet
    if (c == '\r') {
        _curX = _winX;
        _justWrapped = false;
        return 1;
    }

    // Handle Line Feed: advance to next line
    if (c == '\n') {
        _justWrapped = false;
        TWXCharCell nlCell = { '\n', _curX, _curY, 0, _lineHeight, _fgColor, _bgColor, _fontType, _sysFontId, _fontPtr, _fontFlag };
        pushCell(nlCell);
        newLine();
        if (!_isKeyInput) {
            _inputStartCell = _cellCount;
        }
        if (wasVisible && _cursorEnabled) drawCursor(true);
        return 1;
    }
  // Ignore non-printable control characters
  if (c < 0x20) return 0;
  // Skip trailing space immediately following an automatic word wrap
  if (_justWrapped && c == ' ') {
    _justWrapped = false;
    if (wasVisible) drawCursor(true);
    return 1;
  }
  _justWrapped = false;
  _gfx->storeTextParameters();
  _gfx->TextWrap(false);
    applyActiveFont();
    uint16_t charW = _gfx->charWidth((char)c);
    uint16_t charH = _gfx->charHeight((char)c);
    _gfx->restoreTextParameters();
    if (charH == 0) charH = 16;

    if (charH > _lineHeight) {
        _lineHeight = charH;
        if (_autoScroll && (_curY + _lineHeight > _winY + _winH)) {
            uint16_t overflow = (_curY + _lineHeight) - (_winY + _winH);
            scrollUp(overflow);
        }
    }

    if (_curX + charW > _winX + _winW) {
        if (c == ' ') {
            newLine();
            _justWrapped = true;
            if (wasVisible && _cursorEnabled) drawCursor(true);
            return 1;
        } else if (!_wordWrap || !wrapCurrentWord(charW)) {
            newLine();
        }
    }
    drawGlyphXY(_curX, _curY, (char)c, _fgColor, _bgColor);
  TWXCharCell cell = {
    (char)c,
    _curX,
    _curY,
    charW,
    charH,
    _fgColor,
    _bgColor,
    _fontType,
    _sysFontId,
    _fontPtr,
    _fontFlag
  };
  pushCell(cell);
  _curX += charW;
    if (!_isKeyInput) {
        _inputStartCell = _cellCount;
    }
    if (wasVisible) drawCursor(true);
    return 1;
}

/****************************************************************************/
/*!
  @brief  check to see if a CR terminated cammand has been entered
  @returns true if command has been entered
*/
/****************************************************************************/
bool TextWindowX::commandAvailable(void) {
  return _cmdReady;
}

/****************************************************************************/
/*!
  @brief  gets the stored string of available command
  @returns - string containing command
*/
/****************************************************************************/
String TextWindowX::readCommand(void) {
  _cmdReady = false;
  return _lastCmd;
}

void TextWindowX::clearCommandBuffer(void) {
  _cmdLen = 0;
  _cmdCursor = 0;
  _cmdBuf[0] = '\0';
  _cmdReady = false;
}

/****************************************************************************/
/*!
  @brief  enable word wrapping
  @param  enable - bool, true to enable. Enabled as default
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::setWordWrap(bool enable) {
  _wordWrap = enable;
}

bool TextWindowX::wrapCurrentWord(uint16_t incomingCharW) {
    if (!_gfx || !_cells || _cellCount == 0) return false;

    size_t wordStart = _cellCount;
    uint16_t wordWidth = 0;

    while (wordStart > 0) {
        const TWXCharCell& prev = _cells[wordStart - 1];
        if (prev.ch == '\n' || prev.ch == ' ' || prev.y != _curY) {
            break;
        }
        wordStart--;
        wordWidth += prev.width;
    }

    if (wordStart == _cellCount || (wordWidth + incomingCharW > (uint16_t)_winW)) {
        return false;
    }

    size_t wordLen = _cellCount - wordStart;

    for (size_t i = wordStart; i < _cellCount; i++) {
        const TWXCharCell& c = _cells[i];
        _gfx->RectangleFilled(c.x, c.y, c.x + c.width - 1, c.y + c.height - 1, c.bgColor);
    }

    newLine();

    if (_cellCount >= wordLen) {
        wordStart = _cellCount - wordLen;
    } else {
        wordStart = 0;
    }

    for (size_t i = wordStart; i < _cellCount; i++) {
        TWXCharCell& c = _cells[i];
        drawGlyphXY(_curX, _curY, c.ch, c.fgColor, c.bgColor, &c);
        c.x = _curX;
        c.y = _curY;
        _curX += c.width;
    }

    return true;
}

/****************************************************************************/
/*!
  @brief  clear text window to background color
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::Cls(void) {
  clearCommandBuffer();
  clear();
}

/****************************************************************************/
/*!
  @brief  clear screen to new background color
  @param  bgColor - background color
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::Cls(uint16_t bgColor) {
  _bgColor = bgColor;
  clearCommandBuffer();
  clear();
}

/****************************************************************************/
/*!
  @brief  input method to distinguish between commands and written (write / print) data
  @param  c - can be serial or on screen keyboardd etc..
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::keyIn(uint8_t c) {
  // 1. ANSI escape sequence decoder (ESC [ D / C / H / F / 3~)
  if (_escState == 1) {
    _escState = (c == '[') ? 2 : 0;
    return;
  }
  if (_escState == 2) {
        _escState = 0;
        if (c == 'A') { recallHistory(-1); return; }                                  // Up Arrow
        if (c == 'B') { recallHistory(+1); return; }                                  // Down Arrow
        if (c == 'D') { moveEditCursor(-1); return; }                                 // Left Arrow
        if (c == 'C') { moveEditCursor(+1); return; }                                 // Right Arrow
        if (c == 'H') { moveEditCursor(-(int16_t)_cmdCursor); return; }               // Home
        if (c == 'F') { moveEditCursor((int16_t)(_cmdLen - _cmdCursor)); return; }    // End
        if (c == '3') { _escState = 3; return; }                                      // Forward Delete (ESC [ 3 ~)
        return;
    }
  if (_escState == 3) {
    _escState = 0;
    if (c == '~') deleteCharAtCursor(true);
    return;
  }
  if (c == 0x1B) {  // ESC
    _escState = 1;
    return;
  }
  // 2. Single-byte cursor & edit keys
  if (c == TWX_KEY_UP || c == TWX_KEY_UP_UART)    { recallHistory(-1); return; }
    if (c == TWX_KEY_DOWN || c == TWX_KEY_DOWN_UART)  { recallHistory(+1); return; }
    if (c == TWX_KEY_LEFT || c == TWX_KEY_LEFT_UART)  { moveEditCursor(-1); return; }
    if (c == TWX_KEY_RIGHT || c == TWX_KEY_RIGHT_UART) { moveEditCursor(+1); return; }
    if (c == TWX_KEY_HOME)  { moveEditCursor(-(int16_t)_cmdCursor); return; }
    if (c == TWX_KEY_END)   { moveEditCursor((int16_t)(_cmdLen - _cmdCursor)); return; }
    if (c == TWX_KEY_DEL)   { deleteCharAtCursor(true); return; }
    if (c == '\b' || c == 0x7F) { deleteCharAtCursor(false); return; }

    // 3. Enter / Carriage Return: latch command, save to history, and start new line
    if (c == '\r') {
        drawCursor(false);
        _cmdBuf[_cmdLen] = '\0';
        _lastCmd = String(_cmdBuf);
        pushCommandHistory(_cmdBuf);
        _cmdReady = true;
        _cmdLen = 0;
        _cmdCursor = 0;
        _cmdBuf[0] = '\0';
        _isKeyInput = true;
        write('\n');
        _isKeyInput = false;
        _inputStartCell = _cellCount;
        if (_cursorEnabled) {
            _lastBlinkMs = millis();
            drawCursor(true);
        }
        return;
    }
  // 4. Printable character: insert at active cursor position
  if (c >= 0x20) {
    insertCharAtCursor((char)c);
  }
}

/****************************************************************************/
/*!
  @brief  Move text cursor to different location
  @param  col - coloumn based on current font size
  @param  row - row based on current font size
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::MoveTo(uint16_t col, uint16_t row) {
    if (!_gfx) return;

    bool wasVisible = _cursorVisible;
    if (wasVisible) drawCursor(false);

    _gfx->storeTextParameters();
	_gfx->TextWrap(false);
    applyActiveFont();
    uint16_t cellW = _gfx->charWidth('0');
    if (cellW == 0) cellW = _gfx->charWidth('W');
    if (cellW == 0) cellW = 8;
    uint16_t cellH = _gfx->charHeight('W');
    if (cellH == 0) cellH = 16;
    _gfx->restoreTextParameters();

    int16_t targetX = _winX + (col * cellW);
    int16_t targetY = _winY + (row * cellH);

    if (targetX >= _winX + _winW) targetX = _winX + _winW - 1;
    if (targetY >= _winY + _winH) targetY = _winY + _winH - 1;

    _curX = targetX;
    _curY = targetY;
    _lineHeight = cellH;
    _justWrapped = false;

    if (wasVisible) drawCursor(true);
}

/****************************************************************************/
/*!
  @brief  Move text cursor to different location as literal x and y co-ordinates 
  @param  col - x position of text cursor
  @param  row - y position of text cursor
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::MoveToXY(int16_t x, int16_t y) {
    bool wasVisible = _cursorVisible;
    if (wasVisible) drawCursor(false);

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= _winW) x = _winW - 1;
    if (y >= _winH) y = _winH - 1;

    _curX = _winX + x;
    _curY = _winY + y;
    _justWrapped = false;

    uint16_t h = measureFontHeight('W');
    if (h > _lineHeight) _lineHeight = h;

    if (wasVisible) drawCursor(true);
}

/****************************************************************************/
/*!
  @brief  print a character string at column and row position
  @param  col - coloumn based on current font size
  @param  row - row based on current font size
  @param  str - character string to be printed
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::printAt(uint16_t col, uint16_t row, const char* str) {
  if (!str) return;
  MoveTo(col, row);
  print(str);
}

/****************************************************************************/
/*!
  @brief  print a string at column and row position
  @param  col - coloumn based on current font size
  @param  row - row based on current font size
  @param  str - string to be printed
  @returns nothing
*/
/****************************************************************************/
void TextWindowX::printAt(uint16_t col, uint16_t row, const String& str) {
  MoveTo(col, row);
  print(str);
}

void TextWindowX::pushCommandHistory(const char* cmd) {
    if (!cmd || cmd[0] == '\0') return;

    // Avoid storing consecutive duplicate commands
    if (_histCount > 0 && strcmp(_cmdHistory[_histCount - 1], cmd) == 0) {
        _histIndex = -1;
        return;
    }

    if (_histCount < TWX_CMD_HISTORY_MAX) {
        strncpy(_cmdHistory[_histCount], cmd, TWX_MAX_CMD_LEN - 1);
        _cmdHistory[_histCount][TWX_MAX_CMD_LEN - 1] = '\0';
        _histCount++;
    } else {
        // Shift oldest command out when ring buffer is full
        memmove(&_cmdHistory[0], &_cmdHistory[1], (TWX_CMD_HISTORY_MAX - 1) * TWX_MAX_CMD_LEN);
        strncpy(_cmdHistory[TWX_CMD_HISTORY_MAX - 1], cmd, TWX_MAX_CMD_LEN - 1);
        _cmdHistory[TWX_CMD_HISTORY_MAX - 1][TWX_MAX_CMD_LEN - 1] = '\0';
    }

    _histIndex = -1;
}

void TextWindowX::replaceCurrentInput(const char* text) {
    if (!_gfx) return;
    drawCursor(false);

    // 1. Erase all existing characters of the current input line
    size_t inputBase = (_cells && _cellCount >= _cmdLen) ? (_cellCount - _cmdLen) : _cellCount;
    if (_cells && inputBase < _cellCount) {
        for (size_t i = inputBase; i < _cellCount; i++) {
            const TWXCharCell& oldC = _cells[i];
            if (oldC.ch != '\n' && oldC.width > 0) {
                _gfx->RectangleFilled(oldC.x, oldC.y, oldC.x + oldC.width - 1, oldC.y + oldC.height - 1, oldC.bgColor);
            }
        }

        // Restore cursor coordinates back to the start of the input line
        if (inputBase > 0) {
            const TWXCharCell& prev = _cells[inputBase - 1];
            if (prev.ch == '\n') {
                _curX = _winX;
                _curY = prev.y + prev.height;
            } else {
                _curX = prev.x + prev.width;
                _curY = prev.y;
            }
        } else {
            _curX = _winX;
            _curY = _winY;
        }

        _cellCount = inputBase;
    }

    // 2. Reset active command buffer and stream the recalled text onto the line
    _cmdLen = 0;
    _cmdCursor = 0;
    _cmdBuf[0] = '\0';

    if (text) {
        size_t len = strlen(text);
        if (len >= TWX_MAX_CMD_LEN) len = TWX_MAX_CMD_LEN - 1;

        _isKeyInput = true;
        for (size_t i = 0; i < len; i++) {
            _cmdBuf[_cmdLen++] = text[i];
            write((uint8_t)text[i]);
        }
        _isKeyInput = false;
        _cmdBuf[_cmdLen] = '\0';
        _cmdCursor = _cmdLen;
    }

    if (_cursorEnabled) {
        _lastBlinkMs = millis();
        drawCursor(true);
    }
}

void TextWindowX::recallHistory(int16_t direction) {
    if (_histCount == 0) return;

    // Direction -1 = Up Arrow (older command)
    if (direction < 0) {
        if (_histIndex == -1) {
            // Save current unfinished input before browsing history
            strncpy(_cmdDraft, _cmdBuf, TWX_MAX_CMD_LEN - 1);
            _cmdDraft[TWX_MAX_CMD_LEN - 1] = '\0';
            _histIndex = (int16_t)_histCount - 1;
        } else if (_histIndex > 0) {
            _histIndex--;
        } else {
            return; // Already at oldest entry
        }
        replaceCurrentInput(_cmdHistory[_histIndex]);
    }
    // Direction +1 = Down Arrow (newer command / back to draft)
    else if (direction > 0) {
        if (_histIndex == -1) return; // Already on live input

        if (_histIndex < (int16_t)_histCount - 1) {
            _histIndex++;
            replaceCurrentInput(_cmdHistory[_histIndex]);
        } else {
            // Returned past the newest history item: restore saved live draft
            _histIndex = -1;
            replaceCurrentInput(_cmdDraft);
        }
    }
}

void TextWindowX::drawGlyphXY(int16_t x, int16_t y, char ch, uint16_t fg, uint16_t bg, const TWXCharCell* cell) {
    if (!_gfx) return;

    _gfx->storeTextParameters();
	_gfx->TextWrap(false);
    if (cell != nullptr) {
        applyCellFont(*cell);
    } else {
        applyActiveFont();
    }

    _gfx->TextColor(fg, bg);
    _gfx->putchXY(x, y, ch);

    _gfx->restoreTextParameters();
}
