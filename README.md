# unicode_bridge

[![tests](https://github.com/AndrewBWT/unicode_bridge/actions/workflows/ci.yml/badge.svg)](https://github.com/AndrewBWT/unicode_bridge/actions/workflows/ci.yml)

A C++ library for Unicode conversion and validation.

- Primarily `constexpr`, C++23
- Contains detailed error messages.

**Status:** pre-1.0. The API is still changing, and the next release (0.2) will make breaking changes. Use a release tag with FetchContent (current stable version is 0.1.0), rather than tracking `main`, which is the development branch.

## Requirements

- C++23
- Tested with MSVC 19.52 (Visual Studio 2026) and GCC 14.2 (Linux)

## Usage

Add it to a CMake project with `FetchContent`:

```cmake
include(FetchContent)
FetchContent_Declare(unicode_bridge
  GIT_REPOSITORY https://github.com/AndrewBWT/unicode_bridge.git
  GIT_TAG        v0.1.0)
FetchContent_MakeAvailable(unicode_bridge)
target_link_libraries(your_target PRIVATE unicode_bridge::unicode_bridge)
```

Single header include:

```cpp
#include "unicode_bridge.hpp"
```

And use the following namespace to access the functionality.

```cpp
using namespace unicode_bridge;
```

## Overview of Library

`unicode_bridge` is a small library consisting of a set of objects and functions, that can be broadly separated into the following categories:

- **Conversion functions.** Convert strings or single characters between encodings.
  - `convert_unicode_to_ascii` converts Unicode to a `std::string`.
  - `convert_ascii_to_unicode` converts a `std::string` (or anything convertible to `std::string_view`) to Unicode.
  - `unicode_conversion` converts between UTF-8, UTF-16 and UTF-32.
- **Validation functions.** Check whether strings or characters are valid.
  - `is_valid_unicode` and `is_valid_ascii` return a `bool`.
  - `validate_unicode` returns the length of the longest valid prefix of a string, in code units.
- **Code point iteration.** Given a current position and a bound in a Unicode string, decode the next or previous code point.
  - `next_char32` and `prev_char32` return the code point and the number of code units it took, without moving the iterator.
  - `next_char32_and_increment_iterator` and `prev_char32_and_decrement_iterator` return the code point and move the iterator past it, for walking through a string.
- **Formatting functions.** Convert strings to and from a printable form, with escape sequences (`\n`, `\x1B`, `\u200B` and so on) for control characters and characters that are invisible or hard to tell apart.
  - `to_formatted_unicode_string` escapes a string. It never fails.
  - `from_formatted_unicode_string` parses an escaped string back into the characters it describes.
  - `next_formatted_unicode_char` parses one character or escape sequence at a time.
- **Printing.** `unicode_print` lets you send a Unicode string of any type to `std::cout`, converting it to UTF-8 as it is printed.
- **Error types.** Functions that can fail return an error object describing what went wrong and where. Each family of functions has its own error type:
  - `unicode_to_ascii_error`, `ascii_to_unicode_error`, `unicode_conversion_error`, `next_char32_error`, `prev_char32_error` and `from_formatted_string_error`.
  - `basic_unicode_error` and `forward_scan_unicode_error` are building blocks that some of the error types above contain, describing the invalid Unicode itself.
- **Exception type.** `unicode_bridge_exception<Error>` is thrown by the `_with_exception` variants of the conversion and iteration functions, and holds the corresponding error object.
- **Utilities.** Smaller helpers:
  - `count_chars` counts the code points in a valid Unicode string.
  - `is_whitespace` checks whether a character is whitespace.
  - `focused_string_info` and `make_focused_string_info` describe a window into a string around a given position, such as the location of an error.
  - `cast_ascii` and `append_ascii` copy known-ASCII text between character types without checking it.
  - `cast_string_view` and `cast_char_ptr` view text as another character type with the same underlying type (for example `char8_t` as `char`) without copying it.
  
In `unicode_bridge`, we include several variants of each of the functions described above. Below we show a brief overview of all of these functions. Note the function signature does not contain the concepts that ensure the functions will only accept the correct types.

| Function | Return type | Throws |
|----------|-------------|--------|
| `convert_unicode_to_ascii(String str)` | `std::expected<std::string, unicode_to_ascii_error>` | - |
| `convert_unicode_to_ascii(Char ch)` | `std::expected<std::string, unicode_to_ascii_error>` | - |
| `convert_unicode_to_ascii_no_error(String str)` | `std::optional<std::string>` | - |
| `convert_unicode_to_ascii_no_error(Char ch)` | `std::optional<std::string>` | - |
| `convert_unicode_to_ascii_append(String str, std::string& out)` | `std::optional<unicode_to_ascii_error>` | - |
| `convert_unicode_to_ascii_append(Char ch, std::string& out)` | `std::optional<unicode_to_ascii_error>` | - |
| `convert_unicode_to_ascii_append_no_error(String str, std::string& out)` | `std::optional<std::size_t>` | - |
| `convert_unicode_to_ascii_append_no_error(Char ch, std::string& out)` | `std::optional<std::size_t>` | - |
| `convert_unicode_to_ascii_with_exception(String str)` | `std::string` | `unicode_bridge_exception<unicode_to_ascii_error>` |
| `convert_unicode_to_ascii_with_exception(Char ch)` | `std::string` | `unicode_bridge_exception<unicode_to_ascii_error>` |
| `convert_unicode_to_ascii_append_with_exception(String str, std::string& out)` | `void` | `unicode_bridge_exception<unicode_to_ascii_error>` |
| `convert_unicode_to_ascii_append_with_exception(Char ch, std::string& out)` | `void` | `unicode_bridge_exception<unicode_to_ascii_error>` |
| `convert_ascii_to_unicode<OutputChar>(String str)` | `std::expected<std::basic_string<OutputChar>, ascii_to_unicode_error>` | - |
| `convert_ascii_to_unicode<OutputChar>(char ch)` | `std::expected<std::basic_string<OutputChar>, ascii_to_unicode_error>` | - |
| `convert_ascii_to_unicode_no_error<OutputChar>(String str)` | `std::optional<std::basic_string<OutputChar>>` | - |
| `convert_ascii_to_unicode_no_error<OutputChar>(char ch)` | `std::optional<std::basic_string<OutputChar>>` | - |
| `convert_ascii_to_unicode_append(String str, std::basic_string<OutputChar>& out)` | `std::optional<ascii_to_unicode_error>` | - |
| `convert_ascii_to_unicode_append(char ch, std::basic_string<OutputChar>& out)` | `std::optional<ascii_to_unicode_error>` | - |
| `convert_ascii_to_unicode_append_no_error(String str, std::basic_string<OutputChar>& out)` | `std::optional<std::size_t>` | - |
| `convert_ascii_to_unicode_append_no_error(char ch, std::basic_string<OutputChar>& out)` | `std::optional<std::size_t>` | - |
| `convert_ascii_to_unicode_with_exception<OutputChar>(String str)` | `std::basic_string<OutputChar>` | `unicode_bridge_exception<ascii_to_unicode_error>` |
| `convert_ascii_to_unicode_with_exception<OutputChar>(char ch)` | `std::basic_string<OutputChar>` | `unicode_bridge_exception<ascii_to_unicode_error>` |
| `convert_ascii_to_unicode_append_with_exception(String str, std::basic_string<OutputChar>& out)` | `void` | `unicode_bridge_exception<ascii_to_unicode_error>` |
| `convert_ascii_to_unicode_append_with_exception(char ch, std::basic_string<OutputChar>& out)` | `void` | `unicode_bridge_exception<ascii_to_unicode_error>` |
| `unicode_conversion<OutputChar>(String str)` | `std::expected<std::basic_string<OutputChar>, unicode_conversion_error>` | - |
| `unicode_conversion<OutputChar>(Char ch)` | `std::expected<std::basic_string<OutputChar>, unicode_conversion_error>` | - |
| `unicode_conversion_no_error<OutputChar>(String str)` | `std::optional<std::basic_string<OutputChar>>` | - |
| `unicode_conversion_no_error<OutputChar>(Char ch)` | `std::optional<std::basic_string<OutputChar>>` | - |
| `unicode_conversion_append(String str, std::basic_string<OutputChar>& out)` | `std::optional<unicode_conversion_error>` | - |
| `unicode_conversion_append(Char ch, std::basic_string<OutputChar>& out)` | `std::optional<unicode_conversion_error>` | - |
| `unicode_conversion_append_no_error(String str, std::basic_string<OutputChar>& out)` | `std::optional<std::size_t>` | - |
| `unicode_conversion_append_no_error(Char ch, std::basic_string<OutputChar>& out)` | `std::optional<std::size_t>` | - |
| `unicode_conversion_with_exception<OutputChar>(String str)` | `std::basic_string<OutputChar>` | `unicode_bridge_exception<unicode_conversion_error>` |
| `unicode_conversion_with_exception<OutputChar>(Char ch)` | `std::basic_string<OutputChar>` | `unicode_bridge_exception<unicode_conversion_error>` |
| `unicode_conversion_append_with_exception(String str, std::basic_string<OutputChar>& out)` | `void` | `unicode_bridge_exception<unicode_conversion_error>` |
| `unicode_conversion_append_with_exception(Char ch, std::basic_string<OutputChar>& out)` | `void` | `unicode_bridge_exception<unicode_conversion_error>` |
| `is_valid_unicode(String str)` | `bool` | - |
| `is_valid_ascii(String str)` | `bool` | - |
| `is_valid_unicode(Char ch)` | `bool` | - |
| `is_valid_ascii(Char ch)` | `bool` | - |
| `validate_unicode(String str)` | `std::size_t` | - |
| `count_chars(String str)` | `std::size_t` | - |
| `next_char32(Iterator it, Iterator end)` | `std::expected<std::pair<char32_t, std::size_t>, next_char32_error>` | - |
| `next_char32_and_increment_iterator(Iterator& it, Iterator end)` | `std::expected<char32_t, next_char32_error>` | - |
| `next_char32_no_error(Iterator it, Iterator end)` | `std::optional<std::pair<char32_t, std::size_t>>` | - |
| `next_char32_and_increment_iterator_no_error(Iterator& it, Iterator end)` | `std::optional<char32_t>` | - |
| `next_char32_with_exception(Iterator it, Iterator end)` | `std::pair<char32_t, std::size_t>` | `unicode_bridge_exception<next_char32_error>` |
| `next_char32_and_increment_iterator_with_exception(Iterator& it, Iterator end)` | `char32_t` | `unicode_bridge_exception<next_char32_error>` |
| `prev_char32(Iterator it, Iterator begin)` | `std::expected<std::pair<char32_t, std::size_t>, prev_char32_error>` | - |
| `prev_char32_and_decrement_iterator(Iterator& it, Iterator begin)` | `std::expected<char32_t, prev_char32_error>` | - |
| `prev_char32_no_error(Iterator it, Iterator begin)` | `std::optional<std::pair<char32_t, std::size_t>>` | - |
| `prev_char32_and_decrement_iterator_no_error(Iterator& it, Iterator begin)` | `std::optional<char32_t>` | - |
| `prev_char32_with_exception(Iterator it, Iterator begin)` | `std::pair<char32_t, std::size_t>` | `unicode_bridge_exception<prev_char32_error>` |
| `prev_char32_and_decrement_iterator_with_exception(Iterator& it, Iterator begin)` | `char32_t` | `unicode_bridge_exception<prev_char32_error>` |
| `to_formatted_unicode_string<OutputChar>(String str)` | `std::basic_string<OutputChar>` | - |
| `to_formatted_unicode_string<OutputChar>(Char ch)` | `std::basic_string<OutputChar>` | - |
| `from_formatted_unicode_string<OutputChar>(String str)` | `std::expected<std::basic_string<OutputChar>, from_formatted_string_error>` | - |
| `from_formatted_unicode_string<OutputChar>(Char ch)` | `std::expected<std::basic_string<OutputChar>, from_formatted_string_error>` | - |
| `from_formatted_unicode_string_no_error<OutputChar>(String str)` | `std::optional<std::basic_string<OutputChar>>` | - |
| `from_formatted_unicode_string_no_error<OutputChar>(Char ch)` | `std::optional<std::basic_string<OutputChar>>` | - |
| `next_formatted_unicode_char<OutputChar>(Iterator it, Iterator end)` | `std::expected<std::pair<std::basic_string<OutputChar>, Iterator>, from_formatted_string_error>` | - |
| `next_formatted_unicode_char_no_error<OutputChar>(Iterator it, Iterator end)` | `std::optional<std::pair<std::basic_string<OutputChar>, Iterator>>` | - |
| `is_whitespace(Char ch)` | `bool` | - |
| `make_focused_string_info(std::basic_string_view<T> sv, size_t index, size_t focus_size, size_t max_left = 8, size_t max_right = 8)` | `focused_string_info` | - |
| `cast_ascii<OutputChar>(String str)` | `std::basic_string<OutputChar>` | - |
| `cast_ascii<OutputChar>(Char ch)` | `OutputChar` | - |
| `append_ascii(std::basic_string<OutputChar>& out, String str)` | `void` | - |
| `append_ascii(std::basic_string<OutputChar>& out, Char ch)` | `void` | - |
| `cast_string_view<To>(String str)` | `std::basic_string_view<To>` | - |
| `cast_char_ptr<To>(Char* ptr)` | `const To*` | - |


## Examples

The examples below are taken from `examples/src/main.cpp`, which is built when the `UNICODE_BRIDGE_ENABLE_EXAMPLES` CMake option is on. They assume:

```cpp
using namespace unicode_bridge;
using namespace std;
```

On Windows, the example program calls `SetConsoleOutputCP(CP_UTF8)` so that the console displays UTF-8 output correctly.

### Printing Unicode strings

`unicode_print` lets you send a Unicode string of any type to `std::cout`. If the string is not UTF-8 it is converted to UTF-8, and the UTF-8 bytes are then written as `char`s. If the console is set up for UTF-8, the characters display correctly. Its `str()` function returns those bytes as a `std::string`, instead of printing them.

```cpp
// Each encodes their Unicode string into UTF-8, then interprets the
// char8_t's as chars, and sends them to std::cout.
cout << unicode_print(u8"Hello World! 😀") << endl;
cout << unicode_print(u"hello world! 😀") << endl;
cout << unicode_print(L"hello world! 😀") << endl;
cout << unicode_print(U"hello world! 😀") << endl;
// Same as above, except the resulting string is stored in str.
string str
    = unicode_print(u8"unicode_print doesn't own the strings").str();
cout << str << endl;
```

Output:

```text
Hello World! 😀
hello world! 😀
hello world! 😀
hello world! 😀
unicode_print doesn't own the strings
```

`unicode_print` does not own the string it is given; internally it holds a `std::basic_string_view`. The string must outlive the `unicode_print` object, so it is best used directly in an output expression, as above.

`unicode_print` does not validate its input. UTF-8 is written as-is. When converting UTF-16 or UTF-32, invalid UTF-16 and surrogate values are still encoded (producing invalid UTF-8), and values above U+10FFFF become U+FFFD.

### Errors

Functions that can fail return an error object describing what went wrong. Every error type has a `message()` function that returns a description in UTF-8, as a `std::u8string`. Most also have an overload taking the original input, which includes that input in the message. The `_with_exception` variants throw `unicode_bridge_exception<Error>`, whose `what()` returns the same message as UTF-8 bytes.

### Converting Unicode to ASCII

`convert_unicode_to_ascii` converts any Unicode string to a `std::string`. It fails if any character is outside the ASCII range.

```cpp
u8string                                 str_to_convert = u8"hello!";
expected<string, unicode_to_ascii_error> result
    = convert_unicode_to_ascii(str_to_convert);
std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
          << "\" was successfully converted to ASCII, producing \""
          << result.value() << "\"" << std::endl;
// Fail
str_to_convert = u8"hello! 😀";
result         = convert_unicode_to_ascii(str_to_convert);
std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
          << "\" was not successfully converted to ASCII, "
             "producing the error \""
          << unicode_print(result.error().message(str_to_convert))
          << "\"" << std::endl;
```

Output:

```text
Unicode string u8"hello!" was successfully converted to ASCII, producing "hello!"
Unicode string u8"hello! 😀" was not successfully converted to ASCII, producing the error "The 8th to 11th code units ([0xF0, 0x9F, 0x98, 0x80]) in the UTF-8 input ("hello! 😀") passed to the function encode the Unicode scalar value U+1F600 ('😀'). However, this function converts Unicode to ASCII — valid ASCII values are inclusively between U+0000 and U+007F. As U+1F600 falls outside this range, it cannot be represented as ASCII, and the function was terminated."
```

### Converting ASCII to Unicode

`convert_ascii_to_unicode` converts anything convertible to `std::string_view` to a Unicode string. The output character type is given as a template argument. It fails if any character is outside the ASCII range.

```cpp
string                                     str_to_convert = "hello!";
expected<u8string, ascii_to_unicode_error> result
    = convert_ascii_to_unicode<char8_t>(str_to_convert);
std::cout << "std::string \"" << str_to_convert
          << "\" was successfully converted to Unicode, producing \""
          << unicode_print(result.value()) << "\"" << std::endl;
// Fail
str_to_convert = "hello! ¬";
result         = convert_ascii_to_unicode<char8_t>(str_to_convert);
std::cout << "std::string \"" << str_to_convert
          << "\" was not successfully converted to Unicode, "
             "producing the error \""
          << unicode_print(result.error().message(str_to_convert))
          << "\"" << std::endl;
```

Output:

```text
std::string "hello!" was successfully converted to Unicode, producing "hello!"
std::string "hello! ¬" was not successfully converted to Unicode, producing the error "The 8th character (0xC2) in the ASCII input ("hello! \xC2\xAC") passed to the function was found to be invalid ASCII. This function can only convert ASCII to Unicode — that is, character values inclusively between 0x00 and 0x7F. As 0xC2 falls outside this range, it cannot be converted to Unicode, and the function was terminated."
```

### Converting between Unicode encodings

`unicode_conversion` converts between UTF-8, UTF-16 and UTF-32. The output character type is given as a template argument. It fails if the input is not valid Unicode.

```cpp
u8string str_to_convert = u8"hello! 😀";
expected<u16string, unicode_conversion_error> result
    = unicode_conversion<char16_t>(str_to_convert);
std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
          << "\" was successfully converted to UTF-16, producing \""
          << unicode_print(result.value()) << "\"" << std::endl;
// Fail
str_to_convert = u8"hello! 😀";
str_to_convert.push_back(static_cast<char8_t>(0xFF));
result = unicode_conversion<char16_t>(str_to_convert);
std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
          << "\" was not successfully converted to UTF-16, "
             "producing the error \""
          << unicode_print(result.error().message(str_to_convert))
          << "\"" << std::endl;
```

Output:

```text
Unicode string u8"hello! 😀" was successfully converted to UTF-16, producing "hello! 😀"
Unicode string u8"hello! 😀�" was not successfully converted to UTF-16, producing the error "The 12th code unit (0xFF) in the UTF-8 input ("hello! 😀\xFF") passed to the function was found to be an invalid leading byte. A valid leading byte must be inclusively within one of the following ranges: 0x00 to 0x7F (single-byte sequence), 0xC0 to 0xDF (two-byte sequence), 0xE0 to 0xEF (three-byte sequence), or 0xF0 to 0xF7 (four-byte sequence). As 0xFF falls outside all of these ranges, it cannot begin a sequence representing a valid Unicode scalar value, and the function was terminated."
```

### Function variants

Most functions that can fail come in several variants, which differ only in how they return their result and report failure. Below are all of the variants of `unicode_conversion`; every other family of functions follows the same pattern (the table above shows which variants each family has).

```cpp
// Many functions in unicode_bridge have different forms.
// This appends the result to an already existing string. The result
// type is a std::optional<unicode_conversion_error>.
u16string str_to_append_to = u"hello";
str_to_convert             = u8"😀";
optional<unicode_conversion_error> result_2
    = unicode_conversion_append(str_to_convert, str_to_append_to);
std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
          << "\" was successfully appended to a UTF-16 string, "
             "producing \""
          << unicode_print(str_to_append_to) << "\"" << std::endl;
// There is also a basic version that does not create an error
// message, only an std::optional string result.
str_to_convert = u8"hello! 😀";
std::optional<u16string> result_3
    = unicode_conversion_no_error<char16_t>(str_to_convert);
std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
          << "\" was successfully converted to UTF-16, producing \""
          << unicode_print(result_3.value()) << "\"" << std::endl;
// And one that doesn't produce an error, and appends. The result
// type is an optional size_t; on failure, it contains the number of
// code units appended to the output string.
str_to_append_to          = u"hello";
str_to_convert            = u8"😀";
optional<size_t> result_4 = unicode_conversion_append_no_error(
    str_to_convert, str_to_append_to
);
std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
          << "\" was successfully appended to a UTF-16 string, "
             "producing \""
          << unicode_print(str_to_append_to) << "\"" << std::endl;

// There are also versions which produce exceptions instead of
// errors.
str_to_convert = u8"hello! 😀";
u16string result_5
    = unicode_conversion_with_exception<char16_t>(str_to_convert);
std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
          << "\" was successfully converted to UTF-16, producing \""
          << unicode_print(result_5) << "\"" << std::endl;
// And an append version, which returns void. The number of code
// points written are contained in the exception thrown.
str_to_append_to = u"hello";
str_to_convert   = u8"😀";
unicode_conversion_append_with_exception(
    str_to_convert, str_to_append_to
);
std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
          << "\" was successfully appended to a UTF-16 string, "
             "producing \""
          << unicode_print(str_to_append_to) << "\"" << std::endl;
// Finally, there are single character overloads of all of these.
// Below we show the basic version.
char32_t                                      char_to_convert = U'😀';
expected<u16string, unicode_conversion_error> result_6
    = unicode_conversion<char16_t>(char_to_convert);
    std::cout << "Unicode string U\"" << unicode_print(u32string(1, char_to_convert))
        << "\" was successfully converted to UTF-16, producing \""
        << unicode_print(result_6.value()) << "\"" << std::endl;
```

Output:

```text
Unicode string u8"😀" was successfully appended to a UTF-16 string, producing "hello😀"
Unicode string u8"hello! 😀" was successfully converted to UTF-16, producing "hello! 😀"
Unicode string u8"😀" was successfully appended to a UTF-16 string, producing "hello😀"
Unicode string u8"hello! 😀" was successfully converted to UTF-16, producing "hello! 😀"
Unicode string u8"😀" was successfully appended to a UTF-16 string, producing "hello😀"
Unicode string U"😀" was successfully converted to UTF-16, producing "😀"
```

### Validation

`is_valid_ascii` and `is_valid_unicode` check a string or character, returning a `bool`. `validate_unicode` returns how much of a string is valid, in code units, and `count_chars` counts the code points in a valid Unicode string.

```cpp
// Checks that the string contains valid ASCII.
bool is_ascii = is_valid_ascii(u8"hello 😀");
std::cout << "u8\"" << unicode_print(u8"hello 😀") << "\" is"
          << (is_ascii ? "" : " not") << " valid ASCII" << std::endl;
// Checks that the string contains valid Unicode.
bool is_unicode = is_valid_unicode(u8"hello 😀");
std::cout << "u8\"" << unicode_print(u8"hello 😀") << "\" is"
          << (is_unicode ? "" : " not") << " valid Unicode" << std::endl;
// Returns the first index containing a code point that does not
// form valid Unicode - or the end of the string if all is valid.
size_t validated_unicode = validate_unicode(u8"hello 😀");
std::cout << "u8\"" << unicode_print(u8"hello 😀")
          << "\" is valid Unicode up to code unit " << validated_unicode
          << std::endl;
```

```cpp
size_t n_chars = count_chars(u8"hello 😀");
std::cout << "There are " << n_chars << " code points in u8\""
          << unicode_print(u8"hello 😀") << "\"" << std::endl;
```

Output:

```text
u8"hello 😀" is not valid ASCII
u8"hello 😀" is valid Unicode
u8"hello 😀" is valid Unicode up to code unit 10
There are 7 code points in u8"hello 😀"
```

### Reading code points

`next_char32` and `prev_char32` decode the code point after or before a position in a Unicode string. The position must be at a boundary between code points. `next_char32_and_increment_iterator` and `prev_char32_and_decrement_iterator` also move the iterator past the code point, for walking through a string.

```cpp
// For it to work without producing an error, it assumes the current
// iterator is at a boundary between code points.
u8string str      = u8"😀😀hello world!";
auto     position = std::begin(str) + 8;
expected<pair<char32_t, size_t>, next_char32_error> next_char
    = next_char32(position, std::end(str));
expected<pair<char32_t, size_t>, prev_char32_error> prev_char
    = prev_char32(position, std::begin(str));
std::cout << "When at position 8 in the Unicode string u8\""
          << unicode_print(str) << "\", the next character is "
          << unicode_print(u32string(1, next_char.value().first))
          << ", and the previous Unicode character is '"
          << unicode_print(u32string(1, prev_char.value().first)) << "'"
          << std::endl;
```

Output:

```text
When at position 8 in the Unicode string u8"😀😀hello world!", the next character is h, and the previous Unicode character is '😀'
```

### Formatting strings

`to_formatted_unicode_string` turns a string into a printable form. Control characters, invalid Unicode, and characters that are invisible or easily mistaken for others are replaced with escape sequences. `from_formatted_unicode_string` reverses this, and `next_formatted_unicode_char` does the same one character or escape sequence at a time.

```cpp
// These aren't spaces - its U+00A0 and U+2009.
u8string str_to_print = u8"Price:\u00A0£5\nTotal:\u2009£10";
str_to_print.push_back(static_cast<char8_t>(0xFF));
u16string pretty_str
    = to_formatted_unicode_string<char16_t>(str_to_print);
std::cout << "The Unicode string u8\"" << unicode_print(str_to_print)
          << "\", when ran through to_formatted_unicode_string, produces u\""
          << unicode_print(pretty_str) << "\"" << std::endl;
// We can also run it back to its original string.
expected<u8string, from_formatted_string_error> original_str
    = from_formatted_unicode_string<char8_t>(pretty_str);
std::cout
    << "The formatted Unicode string u\"" << unicode_print(pretty_str)
    << "\", after being run through from_formatted_unicode_string, produces u8\""
    << unicode_print(original_str.value()) << "\"" << std::endl;
// There is also a from_formatted version for iterators, which reads
// one character or escape sequence at a time. Here each one is printed
// in brackets.
auto current = std::begin(pretty_str);
while (current != std::end(pretty_str))
{
    expected<pair<u8string, u16string::iterator>, from_formatted_string_error>
        next = next_formatted_unicode_char<char8_t>(
            current, std::end(pretty_str)
        );
    std::cout << "[" << unicode_print(next.value().first) << "]";
    current = next.value().second;
}
std::cout << std::endl;
```

Output:

```text
The Unicode string u8"Price: £5
Total: £10�", when ran through to_formatted_unicode_string, produces u"Price:\u00A0£5\nTotal:\u2009£10\xFF"
The formatted Unicode string u"Price:\u00A0£5\nTotal:\u2009£10\xFF", after being run through from_formatted_unicode_string, produces u8"Price: £5
Total: £10�"
[P][r][i][c][e][:][ ][£][5][
][T][o][t][a][l][:][ ][£][1][0][�]
```

The original string looks like it contains ordinary spaces. The formatted version shows that they are a no-break space (U+00A0) and a thin space (U+2009).

### Utilities

`is_whitespace` checks whether a single character is whitespace, including the Unicode spaces.

```cpp
// This is U+00A0, not a normal space.
auto contains_whitespace = is_whitespace(U'\u00A0');
std::cout << "U+00A0 is" << (contains_whitespace ? "" : " not")
          << " whitespace" << std::endl;
```

Output:

```text
U+00A0 is whitespace
```

`make_focused_string_info` describes a window into a string around a position, such as the location of an error, measuring the context either side in code points.

```cpp
u8string str = u8"Price: £5\nTotal: £10";
// It has to use a string_view, as to actually print it requires that
// string (its not stored in the info return value).
focused_string_info fsi
    = make_focused_string_info(u8string_view(str), 10, 1, 3, 3);
// Then we get a tuple; is there more of the original string to the
// left, is there more of the original string to the right, and the
// substring created.
auto [more_on_left, more_on_right, str_view]
    = fsi.make_focused_string(u8string_view(str));

std::cout << "Focusing on the code unit at index 10 in the string u8\""
          << unicode_print(str)
          << "\", looking at 3 characters either side of the focus, "
             "produces the string \""
          << (more_on_left ? "..." : "") << unicode_print(str_view)
          << (more_on_right ? "..." : "") << "\"" << std::endl;
```

Output:

```text
Focusing on the code unit at index 10 in the string u8"Price: £5
Total: £10", looking at 3 characters either side of the focus, produces the string "... £5
Tot..."
```

`cast_ascii` and `append_ascii` copy text that you know is ASCII between character types, without checking it.

```cpp
// No checking is done; each character is simply static_cast.
u8string ascii_str = cast_ascii<char8_t>("Total: ");
append_ascii(ascii_str, "42");
append_ascii(ascii_str, '!');
std::cout << "Built the UTF-8 string u8\"" << unicode_print(ascii_str)
          << "\" from ASCII" << std::endl;
```

Output:

```text
Built the UTF-8 string u8"Total: 42!" from ASCII
```

`cast_string_view` and `cast_char_ptr` view text as another character type with the same underlying type, without copying it.

```cpp
// Views the UTF-8 string as chars, without copying, so it can be sent
// to std::cout directly.
u8string    utf8_str = u8"hello! 😀";
string_view as_chars = cast_string_view<char>(utf8_str);
std::cout << as_chars << std::endl;
std::cout << cast_char_ptr<char>(utf8_str.c_str()) << std::endl;
```

Output:

```text
hello! 😀
hello! 😀
```

## License

Boost Software License 1.0 - see [LICENSE](LICENSE).