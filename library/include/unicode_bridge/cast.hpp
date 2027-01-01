#pragma once
/**
 * @file
 * @brief Unchecked ASCII casts, and char8_t to char views.
 */
#include <string>
#include <string_view>
#include "unicode_bridge/concepts.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

/** @addtogroup utilities
 *  @{
 */

/*!
 * @brief Casts an ASCII character to another character type, without
 * checking it.
 *
 * See @ref utilities for when to use the unchecked casts.
 *
 * @pre char_arg is ASCII. If not, the result is just `static_cast` of its
 * value.
 *
 * @tparam OutputChar The character type to cast to.
 * @tparam InputChar The character type of the input.
 * @param char_arg The character to cast.
 * @return `static_cast<OutputChar>(char_arg)`.
 */
template <typename OutputChar, typename InputChar>
requires is_char_type_c<OutputChar> && is_char_type_c<InputChar>
[[nodiscard]]
constexpr OutputChar
    unchecked_ascii_cast(const InputChar char_arg) noexcept;
/*!
 * @brief Appends an ASCII string or character to a string of another character
 * type, without checking it.
 *
 * See @ref utilities for when to use the unchecked casts.
 *
 * @pre arg is ASCII. If not, each code unit is just `static_cast` to
 * OutputChar.
 *
 * @tparam OutputChar The character type of output_arg.
 * @tparam ArgType The type of the argument: a string-like type, or a single
 * character. Its character type can be any character type.
 * @param output_arg The string to append to.
 * @param arg The string or character to append.
 */
template <typename OutputChar, typename ArgType>
requires is_char_type_c<OutputChar> && string_or_char_c<ArgType>
constexpr void
    unchecked_ascii_append(
        std::basic_string<OutputChar>& output_arg,
        ArgType                        arg
    );
/*!
 * @brief Casts an ASCII string to a string of another character type, without
 * checking it.
 *
 * See @ref utilities for when to use the unchecked casts.
 *
 * @pre str_arg is ASCII. If not, each code unit is just `static_cast` to
 * OutputChar.
 *
 * @tparam OutputChar The character type of the returned string.
 * @tparam ArgType The type of the string-like argument. Its character type can
 * be any character type.
 * @param str_arg The string to cast.
 * @return A new string with each code unit of str_arg cast to OutputChar.
 */
template <typename OutputChar, typename ArgType>
requires is_char_type_c<OutputChar> && string_like_c<ArgType>
[[nodiscard]]
constexpr std::basic_string<OutputChar>
    unchecked_ascii_cast(ArgType str_arg);

/** @} */ // end of group utilities

/** @addtogroup utilities
 *  @{
 */

/*!
 * @brief Reinterprets a pointer to `char8_t` (or `char`) as a pointer to
 * `char`.
 *
 * For example, `const char8_t*` to `const char*`. This is a
 * `reinterpret_cast`: no characters are copied or converted.
 *
 * Only `char` is allowed as the target, because `char` may alias any type.
 * Viewing data as any other character type, for example a `const char*` as a
 * `const char8_t*`, would break the strict aliasing rule. To go the other way,
 * copy the characters instead, for example with unchecked_ascii_append() or
 * unicode_conversion().
 *
 * @warning Because it uses `reinterpret_cast`, it cannot be used in a constant
 * expression.
 *
 * @tparam FromChar The character type of the input. Must be `char` or
 * `char8_t`.
 * @param ptr_arg The pointer to cast.
 * @return ptr_arg, as a `const char*`.
 */
template <typename FromChar>
requires (std::same_as<FromChar, char> || std::same_as<FromChar, char8_t>)
[[nodiscard]]
const char*
    cast_char_ptr(const FromChar* ptr_arg) noexcept;
/*!
 * @brief Views a `char8_t` (or `char`) string as a `std::string_view`,
 * without copying it.
 *
 * For example, a `std::u8string` viewed as a `std::string_view`. The view
 * refers to the same characters as str_arg, using cast_char_ptr().
 *
 * @warning The same limits as cast_char_ptr() apply: it cannot be used in a
 * constant expression. The view does not own the characters, so str_arg must
 * outlive it.
 *
 * @tparam StringLike The type of the string-like argument.
 * @param str_arg The string to view.
 * @return A view of str_arg's characters as `char`.
 */
template <typename StringLike>
requires string_like_c<StringLike>
         && (std::same_as<char_type_of_t<StringLike>, char>
             || std::same_as<char_type_of_t<StringLike>, char8_t>)
[[nodiscard]]
std::string_view cast_string_view(const StringLike& str_arg) noexcept;

/** @} */ // end of group utilities
template <typename OutputChar, typename InputChar>
requires is_char_type_c<OutputChar> && is_char_type_c<InputChar>
constexpr OutputChar
    unchecked_ascii_cast(
        const InputChar char_arg
    ) noexcept
{
    return static_cast<OutputChar>(char_arg);
}

template <typename OutputChar, typename ArgType>
requires is_char_type_c<OutputChar> && string_or_char_c<ArgType>
constexpr void
    unchecked_ascii_append(
        std::basic_string<OutputChar>& output_arg,
        ArgType                        arg
    )
{
    using namespace UB_NS_INTERNAL;
    const auto view = as_string_view(arg);
    if constexpr (not is_char_type_c<ArgType>)
    {
        output_arg.reserve(output_arg.size() + view.size());
    }
    for (const auto char_var : view)
    {
        output_arg.push_back(unchecked_ascii_cast<OutputChar>(char_var));
    }
}

template <typename OutputChar, typename ArgType>
requires is_char_type_c<OutputChar> && string_like_c<ArgType>
constexpr std::basic_string<OutputChar>
    unchecked_ascii_cast(
        ArgType str_arg
    )
{
    std::basic_string<OutputChar> result;
    unchecked_ascii_append(result, str_arg);
    return result;
}
template <typename FromChar>
requires (std::same_as<FromChar, char> || std::same_as<FromChar, char8_t>)
inline const char*
    cast_char_ptr(
        const FromChar* ptr_arg
    ) noexcept
{
    return reinterpret_cast<const char*>(ptr_arg);
}

template <typename StringLike>
    requires string_like_c<StringLike> && (std::same_as<char_type_of_t<StringLike>, char> || std::same_as<char_type_of_t<StringLike>, char8_t>)
inline std::string_view
    cast_string_view(
        const StringLike& str_arg
    ) noexcept
{
    using namespace std;
    using From = char_type_of_t<StringLike>;
    auto sv    = basic_string_view<From>(str_arg);
    return string_view(cast_char_ptr(sv.data()), sv.size());
}

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
