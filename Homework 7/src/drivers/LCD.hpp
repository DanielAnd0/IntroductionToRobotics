
#pragma once

#include <cstdint>

void lcdWriteNibble(uint8_t value);
void lcdWriteByte(uint8_t value, bool data);
void lcdCommand(uint8_t command);
void lcdData(uint8_t value);
void lcdSetCursor(uint8_t column, uint8_t row);
void lcdPrint(const char *text);
void configureLcd();
void lcdCreateChar(uint8_t slot, const uint8_t pattern[8]);
