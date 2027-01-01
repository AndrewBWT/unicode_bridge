#pragma once
/**
 * @file
 * @brief Internal: helpers used to build the error messages.
 */
#include <array>
#include <charconv>
#include <limits>
#include "unicode_bridge/detail/formatted_unicode.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

template <typename T>
requires std::unsigned_integral<T>
constexpr std::u8string
    positive_integer_to_placement(const T number_arg) noexcept;
constexpr std::u8string_view
    utf_standard(
        const character_type_enum character_type_arg
    )
{
    using enum character_type_enum;
    switch (character_type_arg)
    {
    case utf8:
        return u8"8";
    case utf16:
    case utf16_wchar:
        return u8"16";
    case utf32:
    case utf32_wchar:
        return u8"32";
    default:
        return u8"";
    }
}

template <UB_NS_INTERNAL::position_style Position, typename String_Type>
requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
constexpr std::u8string
    generic_begin_str(
        const std::size_t         character_index_arg,
        const std::u8string&      chars_as_hex_arg,
        const size_t              n_code_units_arg,
        const character_type_enum character_type_arg,
        const String_Type&        string_type_arg
    ) noexcept;

constexpr std::u8string_view
    small_ordinal_as_string(
        std::size_t number_arg
    ) noexcept
{
    constexpr std::array<std::u8string_view, 5> ordinals{
        u8"zeroth", u8"first", u8"second", u8"third", u8"fourth"
    };
    return number_arg < ordinals.size() ? ordinals[number_arg] : ordinals[0];
}

constexpr std::u8string_view
    small_number_as_string(std::size_t number_arg) noexcept;
constexpr std::u8string
    integer_list(std::size_t begin_int_arg, std::size_t n_ints_arg) noexcept;
template <typename T>
constexpr std::u8string
    chars_to_hex(const T& char_array_arg, std::size_t chars_size_arg) noexcept;
constexpr std::u8string_view
    ending_msg() noexcept;
constexpr std::u8string_view
    leading_byte_ranges_msg() noexcept;
constexpr std::u8string_view
    end_iterator_msg() noexcept;
constexpr void
    append_quoted_char(std::u8string& msg_arg, const char32_t char_arg)
        noexcept;
/*!
 * @brief Gets the separator to put before item idx_arg of a list of
 * n_items_arg items, written as "a", "a and b", or "a, b and c".
 *
 * @param idx_arg The index of the item about to be appended.
 * @param n_items_arg The number of items in the list.
 * @return "" before the first item, " and " before the last, otherwise ", ".
 */
constexpr std::u8string_view
    list_separator(
        const std::size_t idx_arg,
        const std::size_t n_items_arg
    ) noexcept
{
    if (idx_arg == 0)
    {
        return u8"";
    }
    return idx_arg + 1 == n_items_arg ? u8" and " : u8", ";
}

constexpr std::u8string
    escape_sequence_list(
        bool ascii_output_arg
    ) noexcept
{
    using namespace std;
    const auto hex_escape_sequences
        = get_hex_escape_sequences(ascii_output_arg);
    const size_t n_hex_escape_sequences{hex_escape_sequences.size()};
    const size_t total_escape_sequences{
        escape_sequences.size() + n_hex_escape_sequences
    };
    u8string msg;
    size_t   idx{0};
    auto     append_escape_sequence = [&](const char8_t escape_char_arg)
    {
        msg.append(list_separator(idx++, total_escape_sequences));
        msg.append(u8"'\\");
        msg.push_back(escape_char_arg);
        msg.append(u8"'");
    };
    for (const auto& escape_sequence : escape_sequences)
    {
        append_escape_sequence(get<0>(escape_sequence));
    }
    u8string second_msg;
    for (size_t jdx{0}; jdx < n_hex_escape_sequences; ++jdx)
    {
        append_escape_sequence(get<0>(hex_escape_sequences[jdx]));
        second_msg.append(list_separator(jdx, n_hex_escape_sequences));
        second_msg.append(
            small_number_as_string(get<1>(hex_escape_sequences[jdx]))
        );
    }
    const bool several{n_hex_escape_sequences > 1};
    msg.append(u8" (the last");
    if (several)
    {
        msg.append(u8" ");
        msg.append(small_number_as_string(n_hex_escape_sequences));
    }
    msg.append(u8" of which must be followed by exactly ");
    msg.append(second_msg);
    msg.append(
        several ? u8" hexadecimal digits, respectively)"
                : u8" hexadecimal digits)"
    );
    return msg;
}

/*!
 * @brief Given a UTF-32 string str_arg, and an encoding type
 * character_type_arg, creates a string that represents str_arg as code points
 * in character_type_arg.
 * @param str_arg The UTF-32 input string.
 * @param character_type_arg The character type enum.
 * @return The created string.
 */
constexpr std::pair<std::u8string, std::size_t>
    u32string_as_code_units_hex(
        const std::u32string_view str_arg,
        const character_type_enum character_type_arg
    ) noexcept
{
    using namespace std;
    auto encode = [&]<typename CharT>()
    {
        basic_string<CharT> units;
        for (const char32_t char_var : str_arg)
        {
            add_char_to_unicode_string(char_var, units);
        }
        return make_pair(chars_to_hex(units, units.size()), units.size());
    };
    using enum character_type_enum;
    switch (character_type_arg)
    {
    case utf8:
        return encode.template operator()<char8_t>();
    case utf16:
    case utf16_wchar:
        return encode.template operator()<char16_t>();
    case utf32:
    case utf32_wchar:
        return encode.template operator()<char32_t>();
    case ascii:
        break;
    }
    std::unreachable();
}

template <typename T>
requires std::unsigned_integral<T>
constexpr std::u8string
    positive_integer_to_placement(
        const T number_arg
    ) noexcept
{
    using namespace std;
    auto suffix_function = [&]() -> u8string_view
    {
        const T normalised_str{static_cast<T>(number_arg % T(100))};
        if (normalised_str > 10 && normalised_str < 14)
        {
            return u8"th";
        }
        else
        {
            switch (static_cast<T>(number_arg % T(10)))
            {
            case 1:
                return u8"st";
            case 2:
                return u8"nd";
            case 3:
                return u8"rd";
            default:
                return u8"th";
            }
        }
    };
    u8string                                     msg;
    array<char, numeric_limits<T>::digits10 + 1> digits{};
    unchecked_ascii_append(
        msg,
        string_view(
            digits.data(),
            to_chars(digits.data(), digits.data() + digits.size(), number_arg)
                .ptr
        )
    );
    msg.append(suffix_function());
    return msg;
}
template <UB_NS_INTERNAL::position_style Position, typename String_Type>
requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
constexpr std::u8string
    generic_begin_str(
        const std::size_t         character_index_arg,
        const std::u8string&      chars_as_hex_arg,
        const size_t              n_code_units_arg,
        const character_type_enum character_type_arg,
        const String_Type&        string_type_arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    u8string msg;
    msg.append(u8"The ");
    if constexpr (Position == position_style::string)
    {
        msg.append(integer_list(character_index_arg + 1, n_code_units_arg));
        msg.append(u8"(");
        msg.append(chars_as_hex_arg);
        msg.append(u8") in ");
    }
    else
    {
        if (n_code_units_arg == 1)
        {
            msg.append(u8"code unit ");
        }
        else
        {
            msg.append(small_number_as_string(n_code_units_arg));
            msg.append(u8" code units ");
        }
    }
    if constexpr (Position == position_style::forward_iterator)
    {
        msg.append(u8"at the current iterator position (");
        msg.append(chars_as_hex_arg);
        msg.append(u8") of ");
    }
    else if constexpr (Position == position_style::backward_iterator)
    {
        msg.append(u8"immediately preceding the current "
                   u8"iterator position (");
        msg.append(chars_as_hex_arg);
        if (n_code_units_arg > 1)
        {
            msg.append(u8", shown in their original left-to-right order");
        }
        msg.append(u8") of ");
    }
    msg.append(u8"the UTF-");
    msg.append(utf_standard(character_type_arg));
    msg.append(u8" input ");
    bool brackets_open = false;
    if constexpr (not same_as<String_Type, monostate>)
    {
        using CharT = string_arg_char_type_t<String_Type>;
        const basic_string_view<CharT> sv{string_type_arg};
        // Scanning backwards, the code units of interest are at the end.
        const size_t start_idx = Position == position_style::backward_iterator
                                     ? sv.size() - n_code_units_arg
                                     : character_index_arg;
        brackets_open          = true;
        msg.append(u8"(\"");
        make_focused_string_info(sv, start_idx, n_code_units_arg)
            .to_formatted_string_append(sv, msg);
        msg.append(u8"\"");
    }
    if (character_type_arg == character_type_enum::utf16_wchar
        || character_type_arg == character_type_enum::utf32_wchar)
    {
        msg.append(brackets_open ? u8", " : u8"(");
        brackets_open = true;
        msg.append(u8"encoded using wchar_t");
    }
    if (brackets_open)
    {
        msg.append(u8") ");
    }
    msg.append(u8"passed to the function");
    if constexpr (Position == position_style::backward_iterator)
    {
        msg.append(u8",");
    }
    return msg;
}

constexpr std::u8string_view
    small_number_as_string(
        std::size_t number_arg
    ) noexcept
{
    constexpr std::array<std::u8string_view, 9> numbers{
        u8"zero",
        u8"one",
        u8"two",
        u8"three",
        u8"four",
        u8"five",
        u8"six",
        u8"seven",
        u8"eight"
    };
    return number_arg < numbers.size() ? numbers[number_arg] : numbers[0];
}

constexpr std::u8string
    integer_list(
        std::size_t begin_int_arg,
        std::size_t n_ints_arg
    ) noexcept
{
    using namespace std;
    u8string str = positive_integer_to_placement(begin_int_arg);
    if (n_ints_arg > 1)
    {
        str.append(n_ints_arg == 2 ? u8" and " : u8" to ");
        str.append(positive_integer_to_placement(begin_int_arg + n_ints_arg - 1)
        );
    }
    str.append(n_ints_arg == 1 ? u8" code unit " : u8" code units ");
    return str;
}

template <typename T>
constexpr std::u8string
    chars_to_hex(
        const T&    char_array_arg,
        std::size_t chars_size_arg
    ) noexcept
{
    using namespace std;
    if (chars_size_arg == 1)
    {
        return make_hex_from_char<hex_padding::full_width, str_prefix::zero_x>(
            char_array_arg[0]
        );
    }
    else
    {
        u8string chars_as_hex = u8"[";
        for (size_t idx{0}; idx < chars_size_arg; ++idx)
        {
            chars_as_hex.append(idx == 0 ? u8"" : u8", ");
            chars_as_hex.append(
                make_hex_from_char<hex_padding::full_width, str_prefix::zero_x>(
                    char_array_arg[idx]
                )
            );
        }
        chars_as_hex.append(u8"]");
        return chars_as_hex;
    }
}

constexpr std::u8string_view
    ending_msg() noexcept
{
    return u8"cannot represent a valid Unicode scalar "
           u8"value, and the function was terminated.";
}

constexpr std::u8string_view
    leading_byte_ranges_msg() noexcept
{
    return u8"0x00 to 0x7F (single-byte sequence), 0xC2 to 0xDF (two-byte "
           u8"sequence), 0xE0 to 0xEF (three-byte sequence), or 0xF0 to "
           u8"0xF4 "
           u8"(four-byte sequence)";
}

constexpr std::u8string_view
    end_iterator_msg() noexcept
{
    return u8"The current iterator passed to the function was equal to the "
           u8"end iterator — signifying that there were no more code units "
           u8"to read, and the function was terminated.";
}

constexpr void
    append_quoted_char(
        std::u8string& msg_arg,
        const char32_t char_arg
    ) noexcept
{
    const auto special = special_char_as_string<char32_t>(char_arg);
    if (not special.has_value() || special->size() <= 2)
    {
        msg_arg.append(u8" ('");
        msg_arg.append(to_formatted_unicode_string<char8_t>(char_arg));
        msg_arg.append(u8"')");
    }
}

UNICODE_BRIDGE_INTERNAL_NS_END

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
