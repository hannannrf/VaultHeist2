#include "Json.h"

using namespace std;

// Reader keeps the text and the current position while parsing.
class JsonReader {
public:
    const string& source;
    int pos;
    string error;

    JsonReader(const string& text) : source(text) {
        pos = 0;
    }

    void skipSpaces() {
        while (pos < (int)source.size()) {
            char ch = source[pos];
            if (ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t') {
                pos++;
            } else {
                break;
            }
        }
    }

    bool atEnd() {
        return pos >= (int)source.size();
    }

    char peek() {
        if (atEnd()) return '\0';
        return source[pos];
    }

    bool expectWord(const string& word) {
        if (source.compare(pos, word.size(), word) == 0) {
            pos += (int)word.size();
            return true;
        }
        error = "Expected '" + word + "' at position " + to_string(pos);
        return false;
    }

    bool readString(string& out) {
        // assumes the current character is a quote
        pos++;
        out = "";
        while (!atEnd()) {
            char ch = source[pos];
            pos++;
            if (ch == '"') {
                return true;
            }
            if (ch == '\\') {
                if (atEnd()) break;
                char next = source[pos];
                pos++;
                if (next == 'n') out += '\n';
                else if (next == 't') out += '\t';
                else out += next;  // handles \" \\ and \/
            } else {
                out += ch;
            }
        }
        error = "String is not closed";
        return false;
    }

    JsonValue* readValue() {
        skipSpaces();
        if (atEnd()) {
            error = "Unexpected end of file";
            return nullptr;
        }
        char ch = peek();
        JsonValue* value = new JsonValue();

        if (ch == '{') {
            value->type = JsonValue::TYPE_OBJECT;
            pos++;
            skipSpaces();
            if (peek() == '}') {
                pos++;
                return value;
            }
            while (true) {
                skipSpaces();
                if (peek() != '"') {
                    error = "Expected a key in quotes at position " + to_string(pos);
                    delete value;
                    return nullptr;
                }
                string key;
                if (!readString(key)) {
                    delete value;
                    return nullptr;
                }
                skipSpaces();
                if (peek() != ':') {
                    error = "Expected ':' after key " + key;
                    delete value;
                    return nullptr;
                }
                pos++;
                JsonValue* child = readValue();
                if (child == nullptr) {
                    delete value;
                    return nullptr;
                }
                value->keys.push(key);
                value->items.push(child);
                skipSpaces();
                if (peek() == ',') {
                    pos++;
                } else if (peek() == '}') {
                    pos++;
                    return value;
                } else {
                    error = "Expected ',' or '}' at position " + to_string(pos);
                    delete value;
                    return nullptr;
                }
            }
        }

        if (ch == '[') {
            value->type = JsonValue::TYPE_ARRAY;
            pos++;
            skipSpaces();
            if (peek() == ']') {
                pos++;
                return value;
            }
            while (true) {
                JsonValue* child = readValue();
                if (child == nullptr) {
                    delete value;
                    return nullptr;
                }
                value->items.push(child);
                skipSpaces();
                if (peek() == ',') {
                    pos++;
                } else if (peek() == ']') {
                    pos++;
                    return value;
                } else {
                    error = "Expected ',' or ']' at position " + to_string(pos);
                    delete value;
                    return nullptr;
                }
            }
        }

        if (ch == '"') {
            value->type = JsonValue::TYPE_STRING;
            if (!readString(value->text)) {
                delete value;
                return nullptr;
            }
            return value;
        }

        if (ch == '-' || (ch >= '0' && ch <= '9')) {
            value->type = JsonValue::TYPE_NUMBER;
            bool negative = false;
            if (ch == '-') {
                negative = true;
                pos++;
            }
            int result = 0;
            while (!atEnd() && peek() >= '0' && peek() <= '9') {
                result = result * 10 + (peek() - '0');
                pos++;
            }
            if (negative) {
                result = -result;
            }
            value->number = result;
            return value;
        }

        if (ch == 't') {
            value->type = JsonValue::TYPE_BOOL;
            value->flag = true;
            if (expectWord("true")) return value;
        } else if (ch == 'f') {
            value->type = JsonValue::TYPE_BOOL;
            value->flag = false;
            if (expectWord("false")) return value;
        } else if (ch == 'n') {
            if (expectWord("null")) return value;
        } else {
            error = string("Unexpected character '") + ch + "' at position " + to_string(pos);
        }
        delete value;
        return nullptr;
    }
};

JsonValue::JsonValue() {
    type = TYPE_NULL;
    number = 0;
    flag = false;
}

JsonValue::~JsonValue() {
    for (int i = 0; i < items.size(); i++) {
        delete items[i];
    }
}

JsonValue* JsonValue::parse(const string& source, string& error) {
    JsonReader reader(source);
    JsonValue* result = reader.readValue();
    if (result == nullptr) {
        error = reader.error;
    }
    return result;
}

JsonValue* JsonValue::get(const string& key) const {
    for (int i = 0; i < keys.size(); i++) {
        if (keys[i] == key) {
            return items[i];
        }
    }
    return nullptr;
}

int JsonValue::getInt(const string& key, int fallback) const {
    JsonValue* value = get(key);
    if (value == nullptr || value->type != TYPE_NUMBER) {
        return fallback;
    }
    return value->number;
}

string JsonValue::getString(const string& key, const string& fallback) const {
    JsonValue* value = get(key);
    if (value == nullptr || value->type != TYPE_STRING) {
        return fallback;
    }
    return value->text;
}

DynArray<int> JsonValue::getIntArray(const string& key) const {
    DynArray<int> numbers;
    JsonValue* value = get(key);
    if (value == nullptr || value->type != TYPE_ARRAY) {
        return numbers;
    }
    for (int i = 0; i < value->items.size(); i++) {
        if (value->items[i]->type == TYPE_NUMBER) {
            numbers.push(value->items[i]->number);
        }
    }
    return numbers;
}
