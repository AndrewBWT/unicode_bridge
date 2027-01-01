#pragma once
/**
 * @file
 * @brief Character properties, such as whitespace.
 */
#include "unicode_bridge/detail/codec.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

/** @addtogroup utilities
 *  @{
 */

/*!
 * @brief Checks whether a single code unit is whitespace.
 *
 * Which characters count depends on the character type:
 * - `char` and `char8_t`: the six ASCII whitespace characters, space, `\t`,
 *   `\n`, `\v`, `\f` and `\r`. A `char8_t` above 0x7F is never whitespace,
 *   as it is only part of a code point.
 * - `char16_t`, `char32_t` and `wchar_t`: those six, plus U+00A0, U+1680,
 *   U+180E, U+2000–U+200B, U+2028, U+2029, U+202F, U+205F, U+3000 and U+FEFF.
 *   A UTF-16 surrogate is never whitespace.
 *
 * This is the set of characters the library treats as whitespace, not the
 * Unicode White_Space property: it includes some invisible characters such as
 * U+200B (zero width space) and U+FEFF (byte order mark), and leaves out
 * U+0085 (next line).
 *
 * @tparam CharT The character type.
 * @param char_arg The code unit to check.
 * @return `true` if char_arg is whitespace, `false` otherwise.
 */
template <typename CharT>
requires is_char_type_c<CharT>
[[nodiscard]]
constexpr bool
    is_whitespace(const CharT char_arg) noexcept;

/** @} */ // end of group utilities
template <typename CharT>
requires is_char_type_c<CharT>
constexpr bool
    is_whitespace(
        const CharT char_arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    if constexpr (sizeof(CharT) == 1)
    {
        // A char or char8_t above 0x7F is never whitespace on its own.
        if (not is_ascii_char(char_arg))
        {
            return false;
        }
    }
    switch (static_cast<char32_t>(char_arg))
    {
    case U' ':
    case U'\t':
    case U'\n':
    case U'\r':
    case U'\v':
    case U'\f':
    case U'\u00A0':
    case U'\u1680':
    case U'\u180E':
    case U'\u2000':
    case U'\u2001':
    case U'\u2002':
    case U'\u2003':
    case U'\u2004':
    case U'\u2005':
    case U'\u2006':
    case U'\u2007':
    case U'\u2008':
    case U'\u2009':
    case U'\u200A':
    case U'\u200B':
    case U'\u2028':
    case U'\u2029':
    case U'\u202F':
    case U'\u205F':
    case U'\u3000':
    case U'\uFEFF':
        return true;
    default:
        return false;
    }
}

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
