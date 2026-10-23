#pragma once
#include <string>

namespace bc {
// Validate the complete document before the legacy field readers touch state.
// Rejects truncated input, duplicate keys, invalid escapes/numbers and deep nesting.
bool validJsonDocument(const std::string& text);
}
