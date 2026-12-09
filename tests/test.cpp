#include <array>
#include <cassert>
#include <cstdlib>
#include <deque>
#include <exception>
#include <forward_list>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <list>
#include <map>
#include <set>
#include <source_location>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../JSON.hpp"

using namespace JSON;
using namespace std::string_literals;

template<typename Exception, typename Function>
void expect_exception(
    Function&& function,
    std::string_view context = "",
    const std::source_location location = std::source_location::current()
) {
    try {
        function();
    } catch (const Exception&) {
        return; // Expected exception was thrown
    } catch (const std::exception& e) {
        std::cerr << "Assertion failed at " << location.file_name() << ":" << location.line()
                  << " (" << location.function_name() << ")\n"
                  << "  Expected different exception type, but caught: " << e.what() << "\n";
        if (!context.empty()) {
            std::cerr << "  Context: " << context << "\n";
        }
        std::abort();
    } catch (...) {
        std::cerr << "Assertion failed at " << location.file_name() << ":" << location.line()
                  << " (" << location.function_name() << ")\n"
                  << "  Caught unknown non-std::exception type.\n";
        if (!context.empty()) {
            std::cerr << "  Context: " << context << "\n";
        }
        std::abort();
    }

    std::cerr << "Assertion failed at " << location.file_name() << ":" << location.line()
              << " (" << location.function_name() << ")\n"
              << "  Expected exception was NOT thrown.\n";
    if (!context.empty()) {
        std::cerr << "  Context: " << context << "\n";
    }
    std::abort();
}

void test_concepts() {
    static_assert(is_compatible<std::nullptr_t>);
    static_assert(is_compatible<bool>);
    static_assert(is_compatible<int>);
    static_assert(is_compatible<unsigned long long>);
    static_assert(is_compatible<double>);
    static_assert(is_compatible<long double>);
    static_assert(is_compatible<const char*>);
    static_assert(is_compatible<std::string>);
    static_assert(is_compatible<std::string_view>);
    static_assert(is_compatible<std::vector<int>>);
    static_assert(is_compatible<std::map<std::string, int>>);
    static_assert(is_compatible<arr>);
    static_assert(is_compatible<obj>);

    static_assert(!is_compatible<int*>);
    static_assert(!is_compatible<std::string*>);
    static_assert(!is_compatible<std::vector<int>*>);

    static_assert(is_array<std::vector<int>>);
    static_assert(is_array<std::deque<int>>);
    static_assert(is_array<std::list<int>>);
    static_assert(is_array<std::forward_list<int>>);
    static_assert(is_array<std::set<int>>);
    static_assert(is_array<std::unordered_set<int>>);
    static_assert(is_array<std::unordered_multiset<int>>);
    static_assert(is_array<std::array<int, 3>>);
    static_assert(!is_array<std::string>);
    static_assert(!is_array<std::map<std::string, int>>);

    static_assert(is_object<std::map<std::string, int>>);
    static_assert(is_object<std::unordered_map<std::string, int>>);
    static_assert(is_object<obj>);
    static_assert(!is_object<std::vector<int>>);
    static_assert(!is_object<std::string>);
}

void test_primitives_and_types() {
    json j_null = nullptr;
    json j_bool = true;
    json j_nat = 4032;
    json j_int = -4032;
    json j_dec = 3.14159;
    json j_str = "Hello World";

    assert(j_null.is(datatypes::null));
    assert(j_bool.is(datatypes::boolean));
    assert(j_nat.is(datatypes::number));
    assert(j_int.is(datatypes::number));
    assert(j_dec.is(datatypes::number));
    assert(j_str.is(datatypes::string));

    assert(j_null.as<std::nullptr_t>() == nullptr);
    assert(j_bool.as<bool>() == true);
    assert(j_nat.as<unsigned int>() == 4032u);
    assert(j_nat.as<int>() == 4032);
    assert(j_nat.as<double>() == 4032.0);
    assert(j_int.as<int>() == -4032);
    assert(j_int.as<long long>() == -4032LL);
    assert(j_int.as<double>() == -4032.0);
    assert(j_dec.as<double>() == 3.14159);
    assert(j_str.as<std::string>() == "Hello World");

    // Type mismatch exceptions
    expect_exception<std::runtime_error>([&] { (void)j_bool.as<int>(); }, "j_bool.as<int>()");
    expect_exception<std::runtime_error>([&] { (void)j_nat.as<bool>(); }, "j_nat.as<bool>()");
    expect_exception<std::runtime_error>([&] { (void)j_int.as<unsigned int>(); }, "j_int.as<unsigned int>()");
    expect_exception<std::runtime_error>([&] { (void)j_dec.as<int>(); }, "j_dec.as<int>()");
    expect_exception<std::runtime_error>([&] { (void)j_str.as<int>(); }, "j_str.as<int>()");
}

void test_containers_and_nesting() {
    // Standard sequence containers -> json array
    const std::vector<int> vec_val{1, 2, 3};
    json j_vec = vec_val;
    assert(j_vec.is(datatypes::array));
    assert(j_vec[0].as<int>() == 1);
    assert(j_vec[2].as<int>() == 3);
    assert(j_vec[-1].as<int>() == 3); // Negative indexing
    assert(j_vec[-3].as<int>() == 1);

    const std::list<std::string> list_val{"one", "two"};
    json j_list = list_val;
    assert(j_list[0].as<std::string>() == "one");
    assert(j_list[1].as<std::string>() == "two");

    const std::set<int> set_val{3, 1, 2};
    json j_set = set_val;
    assert(j_set[0].as<int>() == 1);
    assert(j_set[2].as<int>() == 3);

    const std::forward_list<int> flist_val{2, 4, 6};
    json j_flist = flist_val;
    assert(j_flist[1].as<int>() == 4);

    // Standard maps -> json object
    const std::map<std::string, int> map_val{{"one", 1}, {"two", 2}};
    json j_map = map_val;
    assert(j_map.is(datatypes::object));
    assert(j_map["one"].as<int>() == 1);
    assert(j_map["two"].as<int>() == 2);

    const std::unordered_map<std::string, int> umap_val{{"three", 3}, {"four", 4}};
    json j_umap = umap_val;
    assert(j_umap["three"].as<int>() == 3);

    // Chained auto-promotion nesting on null json and obj
    json nested;
    nested["level1"]["level2"]["level3"] = "deep";
    assert(nested["level1"]["level2"]["level3"].as<std::string>() == "deep");

    obj o;
    o["a"]["b"]["c"] = 99;
    json j_from_obj = o;
    assert(j_from_obj["a"]["b"]["c"].as<int>() == 99);

    // Out-of-bounds indexing
    expect_exception<std::out_of_range>([&] { (void)j_vec[10]; }, "j_vec[10]");
    expect_exception<std::out_of_range>([&] { (void)j_vec[-10]; }, "j_vec[-10]");
    const json& const_map = j_map;
    expect_exception<std::out_of_range>([&] { (void)const_map["missing"]; }, "const_map[\"missing\"]");
}

void test_copy_and_move_semantics() {
    auto original = json_parse(R"({"x": 1, "nested": [true, "text", {"k": 42}]})");

    // Copy constructor & copy assignment (verifies string_view re-indexing in obj)
    json copied_ctor(original);
    json copied_assign;
    copied_assign = original;

    assert(json_encode(copied_ctor) == json_encode(original));
    assert(json_encode(copied_assign) == json_encode(original));
    assert(copied_assign["nested"][2]["k"].as<int>() == 42);

    // Self-nested assignment safety (e.g., d = d["nested"])
    copied_assign = copied_assign["nested"];
    assert(copied_assign.is(datatypes::array));
    assert(copied_assign[1].as<std::string>() == "text");

    // Move constructor & move assignment
    json moved_ctor(std::move(copied_ctor));
    assert(moved_ctor["x"].as<int>() == 1);

    json moved_assign;
    moved_assign = std::move(moved_ctor);
    assert(moved_assign["nested"][0].as<bool>() == true);
}

void test_parsing_and_encoding() {
    // Basic literals & arrays
    const auto parsed_literal = json_parse(R"({"items":[true,null,3]})");
    assert(parsed_literal["items"][0].as<bool>() == true);
    assert(parsed_literal["items"][1].as<std::nullptr_t>() == nullptr);
    assert(parsed_literal["items"][2].as<int>() == 3);

    // Keys and values containing delimiters & quotes
    const std::string delimiters = R"({"key,with:delimiters":"comma, colon: and escaped \" quote","nested":[{"value":"x,y:z"}]})";
    const auto parsed_delimiters = json_parse(delimiters);
    assert(parsed_delimiters["key,with:delimiters"].as<std::string>() == "comma, colon: and escaped \" quote");
    assert(parsed_delimiters["nested"][0]["value"].as<std::string>() == "x,y:z");

    // Escape sequences & mixed-case \uXXXX hex escapes
    const auto escaped = json_parse(R"({"hex":"\u00aA","quotes":"\"\\\/\b\f\n\r\t"})");
    assert(escaped["hex"].as<std::string>() == "\xC2\xAA"); // UTF-8 encoding of U+00AA (ª)
    assert(escaped["quotes"].as<std::string>() == "\"\\/\b\f\n\r\t");

    // Control characters round-trip
    std::string controls;
    for (char c = 0; c < 0x20; ++c) {
        controls.push_back(c);
    }
    const json j_controls = controls;
    assert(json_parse(json_encode(j_controls)).as<std::string>() == controls);

    // Numbers (signed, max unsigned, scientific notation)
    assert(json_parse("-42").as<long long>() == -42);
    assert(json_parse("1.25e2").as<double>() == 125.0);
    const auto max_ull = std::numeric_limits<unsigned long long>::max();
    assert(json_parse(std::to_string(max_ull)).as<unsigned long long>() == max_ull);

    // Duplicate object keys overwrite cleanly while preserving key order
    const auto dup = json_parse(R"({"x":1,"y":2,"x":{"nested":[true]}})");
    assert(dup["x"]["nested"][0].as<bool>() == true);
    assert(dup["y"].as<int>() == 2);

    // Pretty-printing indentation check
    const std::string pretty = json_encode(parsed_literal, 4);
    assert(pretty.find('\n') != std::string::npos);
    assert(json_parse(pretty)["items"][2].as<int>() == 3);

    // Malformed JSON inputs must throw std::runtime_error
    for (const auto* invalid : {
        "",
        "   ",
        "{",
        "[1, 2",
        "[1,]",
        R"({"a": 1,})",
        R"({"a" 1})",
        R"({123: "bad key"})",
        R"("unterminated)",
        R"("\q")",
        R"("\u123")",
        R"("\u123G")",
        "tru",
        "fals",
        "nul",
        "true false",
        "NaN",
        "Infinity",
        "--1"
    }) {
        expect_exception<std::runtime_error>(
            [&] { (void)json_parse(invalid); },
            std::string("json_parse(\"") + invalid + "\")"
        );
    }
}

int main() {
    test_concepts();
    test_primitives_and_types();
    test_containers_and_nesting();
    test_copy_and_move_semantics();
    test_parsing_and_encoding();

    std::cout << "All unit tests passed!\n\n";

    // Sample encoding output
    json j1 = nullptr;
    json j2 = true;
    json j3 = 4032;
    json j4 = -4032;
    json j5 = 3.14159;
    json j6 = "Hello World";
    arr j7_arr;
    j7_arr.append(nullptr);
    j7_arr.append(false);
    j7_arr.append(-2.7183589);
    j7_arr.append("\n");
    json j7 = std::move(j7_arr);

    obj j8_obj;
    j8_obj["null"] = j1;
    j8_obj["boolean"] = j2;
    j8_obj["natural"] = j3;
    j8_obj["integer"] = j4;
    j8_obj["decimal"] = j5;
    j8_obj["string"] = j6;
    j8_obj["array"] = j7;
    json j8 = std::move(j8_obj);

    std::cout << "Compact:\n" << json_encode(j8) << "\n\n";
    std::cout << "Pretty:\n" << json_encode(j8, 4) << "\n\n";

    // Optional external file test if test.json exists
    if (std::ifstream file("test.json"); file.is_open()) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        const json j9 = json_parse(buffer.str());
        std::cout << "Loaded test.json:\n" << json_encode(j9, 4) << "\n";
    }

    return 0;
}
