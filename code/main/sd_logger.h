#pragma once
#include <stddef.h>
#include <stdint.h>
#include "types.h"

bool beginSD();
void endSD();
void saveReadingToSD(const Reading &r);
void loadHistoryFromSD(Reading *historyBuf,
                       size_t capacity,
                       size_t &count,
                       size_t &head,
                       uint32_t &seq);
void clearSDData();