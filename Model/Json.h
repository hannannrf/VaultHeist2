#pragma once
#include <string>
#include "DynArray.h"

// JsonValue: a very small JSON reader for the level files.
// Supports objects, arrays, strings, whole numbers, true/false and null.
class JsonValue {
public:
    static const int TYPE_NULL = 0;
    static const int TYPE_BOOL = 1;
    static const int TYPE_NUMBER = 2;
    static const int TYPE_STRING = 3;
    static const int TYPE_ARRAY = 4;
    static const int TYPE_OBJECT = 5;

    JsonValue();
    ~JsonValue();

    int type;
    int number;
    bool flag;
    std::string text;
    DynArray<JsonValue*> items;     // array items or object values
    DynArray<std::string> keys;     // object keys (same order as items)

    // Read a whole JSON text. Returns nullptr and sets 'error' if the text is wrong.
    static JsonValue* parse(const std::string& source, std::string& error);

    // Object helpers with default values.
    JsonValue* get(const std::string& key) const;
    int getInt(const std::string& key, int fallback) const;
    std::string getString(const std::string& key, const std::string& fallback) const;
    DynArray<int> getIntArray(const std::string& key) const;

private:
    // JsonValue owns its children, so it must not be copied.
    JsonValue(const JsonValue&);
    JsonValue& operator=(const JsonValue&);
};
