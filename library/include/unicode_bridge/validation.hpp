#pragma once
/**
 * @file
 * @brief Checking whether strings are valid Unicode or ASCII.
 */
#include <algorithm>
#include <cstdint>
#include <cstring>
#include "unicode_bridge/detail/codec.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

/** @addtogroup validation
 *  @{
 */
/*!
 * @brief Checks whether a string or a single character is valid Unicode.
 *
 * See @ref validation for what counts as valid. A single character is checked
 * as a one-character string, so it is valid only if it is a complete code
 * point on its own.
 *
 * @tparam ArgType The type of the argument: a Unicode string-like type, or a
 * single Unicode character.
 * @param arg The string or character to check.
 * @return `true` if arg is valid Unicode, `false` otherwise.
 */
template <typename ArgType>
requires unicode_string_or_char_c<ArgType>
[[nodiscard]]
constexpr bool
    is_valid_unicode(ArgType arg) noexcept;
/*!
 * @brief Finds how much of a string is valid Unicode.
 *
 * See @ref validation for what counts as valid.
 *
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The string to check.
 * @return The length, in code units, of the longest valid prefix of str_arg.
 * This is the index of the first code unit of the first invalid code point, or
 * the size of str_arg if the whole string is valid.
 */
template <typename ArgType>
requires unicode_string_like_c<ArgType>
[[nodiscard]]
constexpr std::size_t
    valid_unicode_prefix_length(ArgType str_arg) noexcept;
/*!
 * @brief Checks whether every character in a string, or a single character, is
 * ASCII.
 *
 * See @ref validation for what counts as valid.
 *
 * @tparam ArgType The type of the argument: a string-like type, or a single
 * character. Its character type can be any character type, including `char`
 * and `wchar_t`.
 * @param arg The string or character to check.
 * @return `true` if every character in arg is ASCII, `false` otherwise.
 */
template <typename ArgType>
requires string_or_char_c<ArgType>
[[nodiscard]]
constexpr bool
    is_valid_ascii(ArgType arg) noexcept;

/** @} */ // end of group validation

/** @addtogroup utilities
 *  @{
 */

/*!
 * @brief Counts the code points in a Unicode string.
 *
 * This counts code points, not user-perceived characters: for example, "é"
 * written as "e" followed by a combining accent counts as 2.
 *
 * @pre str_arg is valid Unicode (see is_valid_unicode()). If it is not, the
 * result is meaningless.
 *
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The string to count.
 * @return The number of code points in str_arg.
 */
template <typename ArgType>
requires unicode_string_like_c<ArgType>
[[nodiscard]]
constexpr std::size_t
    count_chars(ArgType str_arg) noexcept;

/** @} */ // end of group utilities
template <typename ArgType>
requires unicode_string_or_char_c<ArgType>
constexpr bool
    is_valid_unicode(
        ArgType arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    const auto sv = as_string_view(arg);
    return valid_unicode_prefix_length(sv) == sv.size();
}

template <typename ArgType>
requires unicode_string_like_c<ArgType>
constexpr std::size_t
    valid_unicode_prefix_length(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    using namespace UB_NS_CONST;
    using InputChar        = char_type_of_t<ArgType>;
    auto         str_as_sv = basic_string_view<InputChar>(str_arg);
    const size_t size      = str_as_sv.size();
    size_t       idx       = 0;
    if constexpr (same_as<InputChar, char8_t>)
    {
        while (idx < size)
        {
            if ! consteval
            {
                // If there are atleast 8 char8_ts.
                while (idx + 8 <= size)
                {
                    std::uint64_t uint64;
                    // Copy those 8 char8_t's into the uint64;
                    std::memcpy(&uint64, str_as_sv.data() + idx, 8);
                    // An element is NOT ascii if top bit is set to 1 (so
                    // 10000000, or 0x80 in hex. & 8 bytes with 8 0x80's. If
                    // result is not zero, there's some non-ASCII, and defer to
                    // the slower code.
                    if ((uint64 & 0x8080'8080'8080'8080ull) != 0)
                    {
                        break;
                    }
                    idx += 8;
                }
                if (idx >= size)
                {
                    // At the end of the string, better to just check with the
                    // normal function those last chars.
                    break;
                }
            }
            size_t        length       = 0;
            const char8_t leading_byte = str_as_sv[idx];
            if (leading_byte <= ascii_limit<InputChar>)
            {
                length = 1;
            }
            else
            {
                length = utf8_sequence_length(leading_byte);
                // A length of 0 means its unrecognised leading byte.
                // A lone continuation byte, C0 (1100'0000) or C1 (both only
                // ever overlong), or beyond F4 (1111'0100) (would create
                // something beyond U+10FFFF).
                if (leading_byte < 0xC2 || leading_byte > 0xF4)
                {
                    return idx;
                }
                // Apart from the above checks, the following rules dicate which
                // UTF8 sequences are invalid:
                // - Any invalid continuation byte in placements 3 or 4 (if
                // valid).
                // - For byte 2 (in 2/3/4 sized sequences), there are four
                // leading byte values which need to be considered carefully.
                // All other leading byte values just require checking for
                // continuation bytes in all parts of the UTF8 sequence.

                // Each of these values must be in a special range. We set these
                // at the continuation byte lower/upper values, so that for all
                // other values, these are checked correctly.

                // Continuation bytes in the form 10xxxxxx. These allow the user
                // to check against upper/lower values of them.
                char8_t low  = 0b1000'0000;
                char8_t high = 0b1011'1111;
                switch (leading_byte)
                {
                case 0b1110'0000:
                    // Sequence length 3 in a 16 bit number. Format
                    // 1110aaaa,10bbbbcc,10ccdddd. 3-byte sequences must encode
                    // atleast U+0800, or it will fit in 2 bytes (overlong
                    // encoding). U+0800 := a=0000, b= 1000, c=0000, d=0000. As
                    // leading byte already checked for a=0, we must check that
                    // second byte is in the form 101bbbcc. High already set to
                    // check for that, just got to change low to 0b10100000.
                    low = 0b1010'0000;
                    break;
                case 0b1110'1101:
                    // Surrogates encode D800 to DFFF, UTF8 cannot encode these
                    // values. We can check for those by analysing the first 2
                    // bytes of the UTF8 sequence, Bytes for D800 are
                    // 11101101,10100000,10000000 and
                    // for DFFF they are 11101101,10111111,10111111 a
                    // generalised form for byte 2 is 101xxxxx. So to be valid,
                    // highest it can be is 1 below that value - 10011111.
                    high = 0b1001'1111;
                    break;
                case 0b1111'0000:
                    // Sequence length 4 in a 21 bit number. Format
                    // 11110abb,10bbcccc,10ddddee,10eeffff. 4-byte sequences
                    // must encode atleast U+010000, or it will fit in 3 bytes
                    // (overlong encoding). U+010000 := a=0, b=0100,
                    // c,d,e,f=0000. As leading byte already checked for a=0, we
                    // must check that second byte is in the form 10010000. High
                    // already set to check for that, just got to change low.
                    low = 0b1001'0000;
                    break;
                case 0b1111'0100:
                    // Sequence length 4 in a 21 bit number. Format
                    // 11110abb,10bbcccc,10ddddee,10eeffff. 4-byte sequences
                    // must encode at most U+10FFFF. U+10FFFF := a=1, b=0000,
                    // c,d,e,f=1111. As leading byte already checked for
                    // a=1 and first part of b=00, we must check that second
                    // byte is at most 10001111.
                    high = 0b1000'1111;
                    break;
                default:
                    break;
                }
                for (size_t byte_idx = 1; byte_idx < length; ++byte_idx)
                {
                    if (idx + byte_idx >= size)
                    {
                        // not long enough sequence.
                        return idx;
                    }
                    const char8_t byte_var = str_as_sv[idx + byte_idx];
                    const bool    byte_valid
                        = byte_idx == 1 ? (byte_var >= low && byte_var <= high)
                                        : is_utf8_continuation_byte(byte_var);
                    if (not byte_valid)
                    {
                        // Invalid byte.
                        return idx;
                    }
                }
            }
            idx += length;
        }
        return size;
    }
    else if constexpr (utf16_char_c<InputChar>)
    {
        while (idx < size)
        {
            // Convert wchar_t into char16_t.
            const char16_t unit   = static_cast<char16_t>(str_as_sv[idx]);
            size_t         length = 1;
            if (is_surrogate(unit))
            {
                // Must be a high surrogate, followed by a low surrogate.
                if (not is_high_surrogate(unit) || idx + 1 >= size
                    || not is_low_surrogate(
                        static_cast<char16_t>(str_as_sv[idx + 1])
                    ))
                {
                    return idx;
                }
                length = 2;
            }
            idx += length;
        }
        return size;
    }
    else if constexpr (utf32_char_c<InputChar>)
    {
        while (idx < size)
        {
            const char32_t char_var = static_cast<char32_t>(str_as_sv[idx]);
            if (is_invalid_char32(char_var))
            {
                return idx;
            }
            ++idx;
        }
        return size;
    }
    else
    {
        UNICODE_BRIDGE_STATIC_ASSERT(
            InputChar,
            "valid_unicode_prefix_length invalid for this character type"
        );
    }
}

template <typename ArgType>
requires unicode_string_like_c<ArgType>
constexpr std::size_t
    count_chars(
        ArgType str_arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    using namespace std;
    using InputChar = char_type_of_t<ArgType>;
    auto str_as_sv  = basic_string_view<InputChar>(str_arg);
    if constexpr (same_as<InputChar, char8_t>)
    {
        return str_as_sv.size()
               - static_cast<size_t>(
                   ranges::count_if(str_as_sv, is_utf8_continuation_byte)
               );
    }
    else if constexpr (utf16_char_c<InputChar>)
    {
        return str_as_sv.size()
               - static_cast<size_t>(ranges::count_if(
                   str_as_sv,
                   [](const InputChar char_arg)
                   {
                       return is_low_surrogate(static_cast<char16_t>(char_arg));
                   }
               ));
    }
    else if constexpr (utf32_char_c<InputChar>)
    {
        return str_as_sv.size();
    }
    else
    {
        UNICODE_BRIDGE_STATIC_ASSERT(
            InputChar, "count_chars invalid for this character type"
        );
    }
}

template <typename ArgType>
requires string_or_char_c<ArgType>
constexpr bool
    is_valid_ascii(
        ArgType arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    return std::ranges::all_of(
        as_string_view(arg),
        [](const auto char_arg)
        {
            return is_ascii_char(char_arg);
        }
    );
}

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
