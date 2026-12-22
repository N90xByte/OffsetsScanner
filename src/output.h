#pragma once
#include "scanner.h"
#include <string>

std::wstring OffsetsFilePath(const std::wstring& procName);
void WriteOffsetsFile(const ScanResult& r);