#include "unicode_bridge.hpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <iostream>
#include <string>

int
main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    using namespace unicode_bridge;
    using namespace std;
    // unicode_print examples
    {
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
    }
    // convert_unicode_to_ascii examples.
    // These examples show every form of convert_unicode_to_ascii. For other
    // functions, we do not provide examples of every function's form.

    // Examples of convert_unicode_to_ascii.
    {
        u8string                                 str_to_convert = u8"hello!";
        expected<string, unicode_to_ascii_error> result
            = convert_unicode_to_ascii(str_to_convert);
        std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
            << "\" was successfully converted to ASCII, producing \""
            << result.value() << "\"" << std::endl;
        // Fail
        str_to_convert = u8"hello! 😀";
        result = convert_unicode_to_ascii(str_to_convert);
        std::cout << "Unicode string u8\"" << unicode_print(str_to_convert)
            << "\" was not successfully converted to ASCII, "
            "producing the error \""
            << unicode_print(result.error().message(str_to_convert))
            << "\"" << std::endl;
    }
    // Examples of convert_ascii_to_unicode
    {
        string                                     str_to_convert = "hello!";
        expected<u8string, ascii_to_unicode_error> result
            = convert_ascii_to_unicode<char8_t>(str_to_convert);
        std::cout << "std::string \"" << str_to_convert
            << "\" was successfully converted to Unicode, producing \""
            << unicode_print(result.value()) << "\"" << std::endl;
        // Fail
        str_to_convert = "hello! ¬";
        result = convert_ascii_to_unicode<char8_t>(str_to_convert);
        std::cout << "std::string \"" << str_to_convert
            << "\" was not successfully converted to Unicode, "
            "producing the error \""
            << unicode_print(result.error().message(str_to_convert))
            << "\"" << std::endl;
    }
    // Examples of unicode_conversion
    {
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

        // Many functions in unicode_bridge have different forms.
        // This appends the result to an already existing string. The result
        // type is a std::optional<unicode_conversion_error>.
        u16string str_to_append_to = u"hello";
        str_to_convert = u8"😀";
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
        str_to_append_to = u"hello";
        str_to_convert = u8"😀";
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
        str_to_convert = u8"😀";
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
    }
    // Apart from the conversion functions, there are also functions that
    // check string validity.
    {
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
    }
    // This function counts the number of Unicode scalar values in a Unicode
    // string.
    {
        size_t n_chars = count_chars(u8"hello 😀");
        std::cout << "There are " << n_chars << " code points in u8\""
            << unicode_print(u8"hello 😀") << "\"" << std::endl;
    }
    // These functions allow you to extract the next/previous Unicode scalar
    // value from a Unicode string.
    {
        // For it to work without producing an error, it assumes the current
        // iterator is at a boundary between code points.
        u8string str = u8"😀😀hello world!";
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
    }
    // Some Unicode strings can be difficult to print, or even unprintable.
    // This function converts to a form viable for printing, showing escape
    // characters, spaces that may otherwise be almost identical to a space,
    // and invalid Unicode scalar values.
    {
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
    }
    // We can check for whitespace characters
    {
        // This is U+00A0, not a normal space.
        auto contains_whitespace = is_whitespace(U'\u00A0');
        std::cout << "U+00A0 is" << (contains_whitespace ? "" : " not")
            << " whitespace" << std::endl;
    }
    // Focused strings allow you to show a selection of a string, taking into
    // account Unicode characters.
    {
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
    }
    // Finally we have some appending ascii functions - for when you're sure the
    // input is ASCII.
    {
        // No checking is done; each character is simply static_cast.
        u8string ascii_str = cast_ascii<char8_t>("Total: ");
        append_ascii(ascii_str, "42");
        append_ascii(ascii_str, '!');
        std::cout << "Built the UTF-8 string u8\"" << unicode_print(ascii_str)
            << "\" from ASCII" << std::endl;
    }
    // Finally a function for casting char pointer and string_views.
    {
        // Views the UTF-8 string as chars, without copying, so it can be sent
        // to std::cout directly.
        u8string    utf8_str = u8"hello! 😀";
        string_view as_chars = cast_string_view<char>(utf8_str);
        std::cout << as_chars << std::endl;
        std::cout << cast_char_ptr<char>(utf8_str.c_str()) << std::endl;
    }
}