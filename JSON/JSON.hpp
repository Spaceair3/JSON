// Library Imports
#pragma once
#include <cstddef> // for std::nullptr_t
#include <cstdint> // for std::size_t
#include <utility> // for std::pair and std::move
#include <string> // for std::string
#include <string_view> // for std::string_view
#include <vector> // for std::vector
#include <unordered_map> // for std::unordered_map
#include <type_traits> // for std::is_integral_v, std::is_signed_v, std::is_floating_point_v
#include <concepts> // for std::convertible_to
#include <ranges> // for std::ranges::range
#include <stdexcept> // for std::runtime_error
#include <cctype> // for std::isxdigit
#include <charconv> // for std::from_chars
#include <climits> // for LLONG_MAX
#include <cstdio> // for std::snprintf

namespace JSON {
    // Forward declarations
    class json;

    typedef std::string str;
    struct arr;
    struct obj;

    enum class datatypes : char;

    std::string json_encode(const json& data, std::size_t indent = 0, std::size_t depth = 0, bool escape_unicode = true);
    json json_parse(std::string_view string);

    // Definitions
    template<typename T>
    concept is_null = std::is_same_v<std::remove_cvref_t<T>, std::nullptr_t>;

    template<typename T>
    concept is_boolean = std::is_same_v<std::remove_cvref_t<T>, bool>;

    template<typename T>
    concept is_number = (std::is_integral_v<std::remove_cvref_t<T>> || std::is_floating_point_v<std::remove_cvref_t<T>>);

    template<typename T>
    concept is_natural = (std::is_integral_v<std::remove_cvref_t<T>> && std::is_unsigned_v<std::remove_cvref_t<T>>);

    template<typename T>
    concept is_integer = (std::is_integral_v<std::remove_cvref_t<T>> && std::is_signed_v<std::remove_cvref_t<T>>);

    template<typename T>
    concept is_decimal = std::is_floating_point_v<std::remove_cvref_t<T>>;

    template<typename T>
    concept is_string = std::convertible_to<T, std::string_view> && !std::is_same_v<std::remove_cvref_t<T>, std::nullptr_t>;

    template <typename T>
    concept is_object = (std::ranges::range<T> && requires {
        typename std::remove_cvref_t<T>::key_type;
        typename std::remove_cvref_t<T>::mapped_type;
    } && is_string<typename std::remove_cvref_t<T>::key_type>) || std::is_same_v<std::remove_cvref_t<T>, obj>;

    template<typename T>
    concept is_array = (std::ranges::range<T> && !is_string<T> && !is_object<T>) || std::is_same_v<std::remove_cvref_t<T>, arr>;

    template<typename T>
    concept is_compatible = is_null<T> || is_boolean<T> || is_number<T> || is_string<T> || is_array<T> || is_object<T>;

    struct arr {
        std::vector<json> values;

        arr() = default;
        template<typename Iter>
        arr(Iter first, Iter last);

        void append(json value);
        json& operator[](long long index);
        const json& operator[](long long index) const;
    };

    struct obj {
        std::unordered_map<std::string_view, std::size_t> indices;
        std::vector<std::pair<std::string, json>> values;

        obj() = default;
        obj(obj&&) noexcept = default;
        obj& operator=(obj&&) noexcept = default;
        obj(const obj& other);
        obj& operator=(const obj& other);

        void rebuild_indices();
        json& operator[](std::string_view key);
        const json& operator[](std::string_view key) const;
    };

    enum class datatypes : char {
        null = 'n', boolean = 'b', number = 'd', string = 's', array = 'a', object = 'o'
    };
    using enum datatypes;

    class json {
    private:
        enum class inner_datatypes : char {
            null = 'n', boolean = 'b', natural = 'u', integer = 'i', decimal = 'd', string = 's', array = 'a', object = 'o'
        };
        union datavalues {
            bool boolean_value;
            unsigned long long natural_value;
            long long integer_value;
            double decimal_value;
            str* string_value;
            arr* array_value;
            obj* object_value;
        };

        inner_datatypes type = inner_datatypes::null;

        datavalues value{false};

        void destroy() noexcept {
            switch (type) {
                case inner_datatypes::string: delete value.string_value; break;
                case inner_datatypes::array: delete value.array_value;  break;
                case inner_datatypes::object: delete value.object_value; break;
                default: break;
            }
            type = inner_datatypes::null;
            value.boolean_value = false;
        }

        void copy_from(const json& other) {
            type = other.type;
            switch (other.type) {
                case inner_datatypes::null: break;
                case inner_datatypes::boolean: value.boolean_value = other.value.boolean_value; break;
                case inner_datatypes::natural: value.natural_value = other.value.natural_value; break;
                case inner_datatypes::integer: value.integer_value = other.value.integer_value; break;
                case inner_datatypes::decimal: value.decimal_value = other.value.decimal_value; break;
                case inner_datatypes::string: value.string_value = new std::string(*other.value.string_value); break;
                case inner_datatypes::array: value.array_value = new arr(*other.value.array_value); break;
                case inner_datatypes::object: value.object_value = new obj(*other.value.object_value); break;
            }
        }   

    public:
        json() noexcept = default;
        
        template<typename T>
        requires is_compatible<T>
        json(T value) {
            if constexpr (is_boolean<T>) {
                type = inner_datatypes::boolean;
                this->value.boolean_value = value;
            } else if constexpr (is_natural<T>) {
                type = inner_datatypes::natural;
                this->value.natural_value = static_cast<unsigned long long>(value);
            } else if constexpr (is_integer<T>) {
                type = inner_datatypes::integer;
                this->value.integer_value = static_cast<long long>(value);
            } else if constexpr (is_decimal<T>) {
                type = inner_datatypes::decimal;
                this->value.decimal_value = static_cast<double>(value);
            } else if constexpr (is_string<T>) {
                type = inner_datatypes::string;
                this->value.string_value = new str(value);
            } else if constexpr (is_array<T>) {
                type = inner_datatypes::array;
                if constexpr (std::is_same_v<std::remove_cvref_t<T>, arr>) {
                    this->value.array_value = new arr(std::move(value));
                } else {
                    this->value.array_value = new arr(std::ranges::begin(value), std::ranges::end(value));
                }
            } else if constexpr (is_object<T>) {
                type = inner_datatypes::object;
                if constexpr (std::is_same_v<std::remove_cvref_t<T>, obj>) {
                    this->value.object_value = new obj(std::move(value));
                } else {
                    auto* o = new obj();
                    o->values.reserve(std::ranges::size(value));
                    for (auto&& [k, v] : value) {
                        o->values.emplace_back(std::string(k), json(std::forward<decltype(v)>(v)));
                    }
                    o->rebuild_indices();
                    this->value.object_value = o;
                }
            } else {
                type = inner_datatypes::null;
                this->value.boolean_value = false;
            }
        }

        ~json() noexcept {
            destroy();
        }

        json(const json& other) {
            copy_from(other);
        }

        json& operator=(const json& other) {
            if (this != &other) {
                json temp(other);
                *this = std::move(temp);
            }
            return *this;
        }

        json(json&& other) noexcept : type(other.type), value(other.value) {
            other.type = inner_datatypes::null;
            other.value.boolean_value = false;
        }

        json& operator=(json&& other) noexcept {
            if (this != &other) {
                std::swap(type, other.type);
                std::swap(value, other.value);
            }
            return *this;
        }

        friend std::string json_encode(const json& data, std::size_t indent, std::size_t depth, bool escape_unicode);
        friend json json_parse(std::string_view string);

        bool is(datatypes datatype) const noexcept {
            switch (datatype) {
                case datatypes::null: return type == inner_datatypes::null;
                case datatypes::boolean: return type == inner_datatypes::boolean;
                case datatypes::number: return type == inner_datatypes::natural || type == inner_datatypes::integer || type == inner_datatypes::decimal;
                case datatypes::string: return type == inner_datatypes::string;
                case datatypes::array: return type == inner_datatypes::array;
                case datatypes::object: return type == inner_datatypes::object;
            }
            return false; // Should never reach here
        }

        template<typename T>
        T as() const {
            if constexpr (is_null<T>) {
                if (type != inner_datatypes::null) throw std::runtime_error("JSON value is not null.");
                return nullptr;
            } else if constexpr (is_boolean<T>) {
                if (type != inner_datatypes::boolean) throw std::runtime_error("JSON value is not a boolean.");
                return static_cast<T>(value.boolean_value);
            } else if constexpr (is_natural<T>) {
                if (type == inner_datatypes::natural) {
                    return static_cast<T>(value.natural_value);
                }
                if (type == inner_datatypes::integer && value.integer_value >= 0) {
                    return static_cast<T>(value.integer_value);
                }
                throw std::runtime_error("JSON value is not a natural number.");
            } else if constexpr (is_integer<T>) {
                if (type == inner_datatypes::integer) return static_cast<T>(value.integer_value);
                if (type == inner_datatypes::natural && value.natural_value <= static_cast<unsigned long long>(LLONG_MAX)) {
                    return static_cast<T>(value.natural_value);
                }
                throw std::runtime_error("JSON value is not a compatible signed integer.");
            } else if constexpr (is_decimal<T>) {
                if (type == inner_datatypes::decimal) return static_cast<T>(value.decimal_value);
                if (type == inner_datatypes::integer) return static_cast<T>(value.integer_value);
                if (type == inner_datatypes::natural) return static_cast<T>(value.natural_value);
                throw std::runtime_error("JSON value is not a decimal number.");
            } else if constexpr (is_string<T>) {
                if (type != inner_datatypes::string) throw std::runtime_error("JSON value is not a string.");
                return static_cast<T>(*value.string_value);
            } else if constexpr (is_array<T>) {
                if (type != inner_datatypes::array) throw std::runtime_error("JSON value is not an array.");
                return static_cast<T>(*value.array_value);
            } else if constexpr (is_object<T>) {
                if (type != inner_datatypes::object) throw std::runtime_error("JSON value is not an object.");
                return static_cast<T>(*value.object_value);
            } else {
                throw std::runtime_error("Unsupported type for JSON conversion.");
            }
        }

        json& operator[](std::string_view key) {
            if (type == inner_datatypes::null) {
                type = inner_datatypes::object;
                value.object_value = new obj();
            }
            if (type != inner_datatypes::object) {
                throw std::runtime_error("Attempted to access a key on a non-object JSON value.");
            }
            return (*value.object_value)[key];
        }

        json& operator[](long long index) {
            if (type != inner_datatypes::array) {
                throw std::runtime_error("Attempted to access an index on a non-array JSON value.");
            }
            return (*value.array_value)[index];
        }

        const json& operator[](std::string_view key) const {
            if (type != inner_datatypes::object) {
                throw std::runtime_error("Attempted to access a key on a non-object JSON value.");
            }
            return std::as_const((*value.object_value))[key];
        }

        const json& operator[](long long index) const {
            if (type != inner_datatypes::array) {
                throw std::runtime_error("Attempted to access an index on a non-array JSON value.");
            }
            return std::as_const((*value.array_value))[index];
        }
    };
    template<typename Iter>
    arr::arr(Iter first, Iter last) : values(first, last) {}

    inline void arr::append(json value) {
        values.push_back(std::move(value));
    }

    inline json& arr::operator[](long long index) {
        if (index < 0) index += static_cast<long long>(values.size());
        if (index < 0 || static_cast<std::size_t>(index) >= values.size()) {
            throw std::out_of_range("Index out of range in JSON array.");
        }
        return values[static_cast<std::size_t>(index)];
    }

    inline const json& arr::operator[](long long index) const {
        if (index < 0) index += static_cast<long long>(values.size());
        if (index < 0 || static_cast<std::size_t>(index) >= values.size()) {
            throw std::out_of_range("Index out of range in JSON array.");
        }
        return values[static_cast<std::size_t>(index)];
    }

    inline obj::obj(const obj& other) : values(other.values) {
        rebuild_indices();
    }

    inline obj& obj::operator=(const obj& other) {
        if (this != &other) {
            values = other.values;
            rebuild_indices();
        }
        return *this;
    }

    inline void obj::rebuild_indices() {
        indices.clear();
        indices.reserve(values.size());
        for (std::size_t i = 0; i < values.size(); ++i) {
            indices.emplace(values[i].first, i);
        }
    }

    inline json& obj::operator[](std::string_view key) {
        if (auto it = indices.find(key); it != indices.end()) {
            return values[it->second].second;
        }
        bool will_reallocate = (values.size() == values.capacity());
        values.emplace_back(std::string(key), json());
        if (will_reallocate) {
            rebuild_indices();
        } else {
            indices.emplace(values.back().first, values.size() - 1);
        }
        return values.back().second;
    }

    inline const json& obj::operator[](std::string_view key) const {
        auto it = indices.find(key);
        if (it == indices.end()) {
            throw std::out_of_range("Key not found in JSON object.");
        }
        return values[it->second].second;
    }

    std::string json_encode(const json& data, std::size_t indent, std::size_t depth, bool escape_unicode) {
        auto escape_string = [escape_unicode](const std::string& str) {
            std::string result = "\"";
            for (std::size_t i = 0; i < str.size(); ++i) {
                switch (str[i]) {
                    case '\"': result += "\\\""; break;
                    case '\\': result += "\\\\"; break;
                    case '\b': result += "\\b"; break;
                    case '\f': result += "\\f"; break;
                    case '\n': result += "\\n"; break;
                    case '\r': result += "\\r"; break;
                    case '\t': result += "\\t"; break;
                    default: {
                        unsigned char uc = static_cast<unsigned char>(str[i]);
                        if (uc < 0x20) {
                            char buf[7];
                            std::snprintf(buf, sizeof(buf), "\\u%04X", uc);
                            result += buf;
                        } else if (escape_unicode && uc >= 0x80) {
                            // Decode 2-byte or 3-byte UTF-8 sequence back to a BMP code point
                            unsigned int cp = 0;
                            if ((uc & 0xE0) == 0xC0 && i + 1 < str.size()) {
                                cp = ((uc & 0x1F) << 6) | (static_cast<unsigned char>(str[i + 1]) & 0x3F);
                                i += 1;
                            } else if ((uc & 0xF0) == 0xE0 && i + 2 < str.size()) {
                                cp = ((uc & 0x0F) << 12) |
                                    ((static_cast<unsigned char>(str[i + 1]) & 0x3F) << 6) |
                                    (static_cast<unsigned char>(str[i + 2]) & 0x3F);
                                i += 2;
                            }
                            char buf[7];
                            std::snprintf(buf, sizeof(buf), "\\u%04X", cp);
                            result += buf;
                        } else {
                            result += str[i];
                        }
                        break;
                    }
                }
            }
            result += "\"";
            return result;
        };
        switch (data.type) {
            case json::inner_datatypes::boolean: return data.value.boolean_value ? "true" : "false";
            case json::inner_datatypes::natural: return std::to_string(data.value.natural_value);
            case json::inner_datatypes::integer: return std::to_string(data.value.integer_value);
            case json::inner_datatypes::decimal: return std::to_string(data.value.decimal_value);
            case json::inner_datatypes::string: return escape_string(*data.value.string_value);
            case json::inner_datatypes::array: {
                std::string result = "[";
                depth++;
                for (long long i = 0; i < static_cast<long long>(data.value.array_value->values.size()); ++i) {
                    if (i > 0) result += ",";
                    if (indent > 0) result += "\n" + std::string(indent * depth, ' ');
                    result += json_encode((*data.value.array_value)[i], indent, depth, escape_unicode);
                }
                depth--;
                if (indent > 0 && !data.value.array_value->values.empty()) result += "\n" + std::string(indent * depth, ' ');
                result += "]";
                return result;
            }
            case json::inner_datatypes::object: {
                std::string result = "{";
                depth++;
                bool first = true;
                for (const auto& [key, val] : data.value.object_value->values) {
                    if (!first) result += ",";
                    first = false;
                    if (indent > 0) result += "\n" + std::string(indent * depth, ' ');
                    result += escape_string(key) + (indent > 0 ? ": " : ":") + json_encode(val, indent, depth, escape_unicode);
                }
                depth--;
                if (indent > 0 && !data.value.object_value->values.empty()) result += "\n" + std::string(indent * depth, ' ');
                result += "}"; 
                return result;
            }
            default: return "null";
        }
    }

    json json_parse(std::string_view string) {
        // Implement JSON parsing logic.
        struct json_parser {
            std::string_view str;
            std::size_t pos = 0;

            void skip_whitespace() {
                while (pos < str.size() && (str[pos] == ' ' || str[pos] == '\t' || str[pos] == '\n' || str[pos] == '\r')) {
                    pos++;
                }
            }

            char peek() {
                skip_whitespace();
                if (pos >= str.size()) throw std::runtime_error("Unexpected end of input.");
                return str[pos];
            }

            json parse_value() {
                char current = peek();
                if (current == 'n') {
                    if (str.substr(pos, 4) == "null") {
                        pos += 4;
                        return json();
                    } else {
                        throw std::runtime_error("Invalid token in JSON string.");
                    }
                } else if (current == 't') {
                    if (str.substr(pos, 4) == "true") {
                        pos += 4;
                        return json(true);
                    } else {
                        throw std::runtime_error("Invalid token in JSON string.");
                    }
                } else if (current == 'f') {
                    if (str.substr(pos, 5) == "false") {
                        pos += 5;
                        return json(false);
                    } else {
                        throw std::runtime_error("Invalid token in JSON string.");
                    }
                } else if (current == '"') {
                    return parse_string();
                } else if (current == '[') {
                    return parse_array();
                } else if (current == '{') {
                    return parse_object();
                } else if ((current >= '0' && current <= '9') || current == '-') {
                    return parse_number();
                } else {
                    throw std::runtime_error("Invalid token in JSON string.");
                }
            }
            
            json parse_string() {
                pos++; // Skip the opening quote
                std::string result;
                while (pos < str.size()) {
                    char c = str[pos++];
                    if (c == '"') {
                        return json(result);
                    } else if (c == '\\') {
                        if (pos >= str.size()) throw std::runtime_error("Invalid escape sequence in string.");
                        char next = str[pos++];
                        switch (next) {
                            case '"': result += '"'; break;
                            case '\\': result += '\\'; break;
                            case '/': result += '/'; break;
                            case 'b': result += '\b'; break;
                            case 'f': result += '\f'; break;
                            case 'n': result += '\n'; break;
                            case 'r': result += '\r'; break;
                            case 't': result += '\t'; break;
                            case 'u': {
                                if (pos + 4 > str.size()) throw std::runtime_error("Invalid Unicode escape sequence in string.");
                                unsigned int cp = 0;
                                auto [ptr, ec] = std::from_chars(str.data() + pos, str.data() + pos + 4, cp, 16);
                                if (ec != std::errc{} || ptr != str.data() + pos + 4) {
                                    throw std::runtime_error("Invalid Unicode escape sequence in string.");
                                }
                                pos += 4;
                                if (cp <= 0x7F) {
                                    result += static_cast<char>(cp);
                                } else if (cp <= 0x7FF) {
                                    result += static_cast<char>(0xC0 | (cp >> 6));
                                    result += static_cast<char>(0x80 | (cp & 0x3F));
                                } else {
                                    result += static_cast<char>(0xE0 | (cp >> 12));
                                    result += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                                    result += static_cast<char>(0x80 | (cp & 0x3F));
                                }
                                break;
                            }
                            default: throw std::runtime_error("Invalid escape sequence in string.");
                        }
                    } else {
                        result += c;
                    }
                }
                throw std::runtime_error("Unterminated string in JSON.");
            }

            json parse_array() {
                pos++; // Skip the opening bracket
                arr result;
                skip_whitespace();
                if (peek() == ']') {
                    pos++; // Empty array
                    return json(result);
                }
                while (true) {
                    result.append(parse_value());
                    skip_whitespace();
                    if (peek() == ']') {
                        pos++;
                        return json(result);
                    } else if (peek() == ',') {
                        pos++;
                    } else {
                        throw std::runtime_error("Expected ',' or ']' in array.");
                    }
                }
            }
            json parse_object() {
                pos++; // Skip the opening brace
                obj result;
                skip_whitespace();
                if (peek() == '}') {
                    pos++; // Empty object
                    return json(result);
                }
                while (true) {
                    if (peek() != '"') throw std::runtime_error("Expected string key in object.");
                    json key_json = parse_string();
                    std::string key = key_json.value.string_value ? *key_json.value.string_value : "";
                    skip_whitespace();
                    if (peek() != ':') throw std::runtime_error("Expected ':' after key in object.");
                    pos++; // Skip the colon
                    result[key] = parse_value();
                    skip_whitespace();
                    if (peek() == '}') {
                        pos++;
                        return json(result);
                    } else if (peek() == ',') {
                        pos++;
                    } else {
                        throw std::runtime_error("Expected ',' or '}' in object.");
                    }
                }
            }
            json parse_number() {
                std::size_t start = pos;
                if (str[pos] == '-') pos++;
                while (pos < str.size() && std::isdigit(static_cast<unsigned char>(str[pos]))) pos++;
                if (pos < str.size() && str[pos] == '.') {
                    pos++;
                    while (pos < str.size() && std::isdigit(static_cast<unsigned char>(str[pos]))) pos++;
                }
                if (pos < str.size() && (str[pos] == 'e' || str[pos] == 'E')) {
                    pos++;
                    if (pos < str.size() && (str[pos] == '+' || str[pos] == '-')) pos++;
                    while (pos < str.size() && std::isdigit(static_cast<unsigned char>(str[pos]))) pos++;
                }
                std::string number_str = std::string(str.substr(start, pos - start));
                try {
                    if (number_str.find('.') != std::string::npos || number_str.find('e') != std::string::npos || number_str.find('E') != std::string::npos) {
                        return json(std::stod(number_str));
                    } else if (number_str.front() == '-') {
                        return json(std::stoll(number_str));
                    } else {
                        return json(std::stoull(number_str));
                    }
                } catch (...) {
                    throw std::runtime_error("Invalid number format in JSON string.");
                }
            }
        };
        json_parser parser {string, 0};
        json result = parser.parse_value();
        parser.skip_whitespace();
        if (parser.pos != string.size()) {
            throw std::runtime_error("Unexpected characters after JSON value.");
        }
        return result;
    }
}