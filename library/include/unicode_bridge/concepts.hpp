#pragma once
/**
 * @file
 * @brief Character types, string-like concepts, and related traits.
 */
#include <concepts>
#include <cstddef>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

/**
 * @namespace unicode_bridge
 * @brief The public API of unicode_bridge.
 */

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

// ---- Internal Concepts ----

// Ideally these should be in the internal namespace much further down, however
// as you cannot forward declare concepts, and they are required for core,
// exposed concepts, they are defined here.
/*!
 * @brief A type trait to obtain the character type of some string-like type.
 *
 * Specializations provided for:
 * -  character pointers (`const CharT*`, `CharT*`, giving `CharT`).
 * -  types with a `value_type` type member (`std::basic_string`,
 *    `std::basic_string_view`), giving that `value_type`.
 *
 * The primary template is empty (it has no `type` member), so
 * char_type_of is ill-formed for unsupported types, and the concepts
 * below are not satisfied. Use the alias char_type_of_t for
 * convenience.
 *
 * Character arrays (`CharT[N]`) are supported through char_type_of_t, which
 * decays its argument - so arrays become pointers.
 *
 * @tparam StringLike The string-like type to inspect.
 */
template <typename StringLike>
struct char_type_of;

/*!
 * @brief Partial specialization of the type trait char_type_of for a
 * character pointer.
 *
 * @tparam CharT The character type of the pointer.
 */
template <typename CharT>
struct char_type_of<CharT*>
{
    using type = CharT;
};

/*!
 * @brief Partial specialization of the type trait char_type_of for a
 * const character pointer.
 *
 * @tparam CharT The character type of the pointer.
 */
template <typename CharT>
struct char_type_of<const CharT*>
{
    using type = CharT;
};

/*!
 * @brief Partial specialization of the type trait char_type_of for an object
 * with a `value_type` type member.
 *
 * @tparam StringLike The string-like type to inspect.
 */
template <typename StringLike>
requires requires { typename StringLike::value_type; }
struct char_type_of<StringLike>
{
    using type = typename StringLike::value_type;
};

UNICODE_BRIDGE_INTERNAL_NS_END

/*!
 * @brief Alias for representing the character type of some
 * string-like type.
 *
 * Decays its argument first, so references, top-level `const` and arrays are
 * all handled correctly.
 *
 * @tparam StringLike The string-like type to inspect.
 */
template <typename StringLike>
using char_type_of_t =
    typename UB_NS_INTERNAL::char_type_of<std::decay_t<StringLike>>::type;

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

/*!
 * @brief How an error message describes the position of an error.
 */
enum class position_style
{
    //! The input is a whole string, so positions are given as code unit
    //! indexes (e.g. "the 3rd code unit").
    string,
    //! The input is a forward iterator, so the message describes the code
    //! units at the current iterator position.
    forward_iterator,
    //! The input is a backward iterator, so the message describes the code
    //! units immediately preceding the current iterator position.
    backward_iterator
};

UNICODE_BRIDGE_INTERNAL_NS_END

// ---- Concepts ----

/*!
 * @brief Concept that recognises the CharT argument as one of the four Unicode
 * character types in C++ - char8_t, char16_t, char32_t or wchar_t.
 *
 * The standard does not require wchar_t to be a Unicode type, but this library
 * assumes it is either UTF-16 or UTF-32.
 *
 * @tparam CharT The type parameter to check.
 */
template <typename CharT>
concept char_type_is_unicode_c
    = std::same_as<CharT, char8_t> || std::same_as<CharT, char16_t>
      || std::same_as<CharT, char32_t> || std::same_as<CharT, wchar_t>;
/*!
 * @brief Concept that recognises the CharT argument as one of the four Unicode
 * character types in C++ - char8_t, char16_t, char32_t or wchar_t - or as the
 * basic char type.
 *
 * @tparam CharT The type parameter to check.
 */
template <typename CharT>
concept is_char_type_c
    = char_type_is_unicode_c<CharT> || std::same_as<CharT, char>;

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

// ---- Internal concepts ----
/*!
 * @brief A type trait to potentially obtain the character type of some type
 * that represents a string.
 *
 * Specializations provided for:
 * -  std::monostate. This represents the absence of a valid type.
 * -  A type that has a valid alias of char_type_of_t.
 *
 * The primary template is empty (it has no `type` member), so
 * string_arg_char_type_t is ill-formed for unsupported types, and the concepts
 * below are not satisfied. Use the alias string_arg_char_type_t for
 * convenience.
 *
 * @tparam T The type to inspect.
 */
template <typename T>
struct string_arg_char_type
{};

/*!
 * @brief Explicit specialization of the type trait string_arg_char_type for a
 * std::monostate.
 *
 * Represents the absence of a valid character type.
 */
template <>
struct string_arg_char_type<std::monostate>
{
    using type = void;
};

/*!
 * @brief Partial specialization of the type trait string_arg_char_type for a
 * type that satisfies char_type_of_t.
 *
 * Uses char_type_of_t to obtain the underlying character type.
 *
 * @tparam T The string-like type.
 */
template <typename T>
requires requires { typename char_type_of_t<T>; }
struct string_arg_char_type<T>
{
    using type = char_type_of_t<T>;
};

/*!
 * @brief Alias for representing the optional character type of some type that
 * represents a string.
 *
 * @tparam T The type to inspect.
 */
template <typename T>
using string_arg_char_type_t = typename string_arg_char_type<T>::type;

/*!
 * @brief Concept that recognises the T argument as representing some string,
 * whose internal character type is Unicode (see char_type_is_unicode_c).
 *
 * Also satisfied by std::monostate, which means no string is available (its
 * character type is void).
 *
 * @tparam T The type parameter to check.
 */
template <typename T>
concept is_complete_unicode_string_arg_type_c
    = requires { typename string_arg_char_type_t<T>; }
      && (std::same_as<string_arg_char_type_t<T>, void>
          || char_type_is_unicode_c<string_arg_char_type_t<T>>);
/*!
 * @brief Concept that recognises the T argument as representing some string,
 * whose internal character type is char.
 *
 * Also satisfied by std::monostate, which means no string is available (its
 * character type is void).
 *
 * @tparam T The type parameter to check.
 */
template <typename T>
concept is_complete_ascii_string_arg_type_c
    = requires { typename string_arg_char_type_t<T>; }
      && (std::same_as<string_arg_char_type_t<T>, void>
          || std::same_as<string_arg_char_type_t<T>, char>);
/*!
 * @brief Constant that is true when wchar_t is 16 bits.
 */
inline constexpr bool wchar_is_16_bit = (sizeof(wchar_t) == 2);
/*!
 * @brief Constant that is true when wchar_t is 32 bits.
 */
inline constexpr bool wchar_is_32_bit = (sizeof(wchar_t) == 4);

/*!
 * @brief Concept that recognises the CharT argument as a wchar_t that is
 * exactly 16 bits long.
 *
 * @tparam CharT The type parameter to check.
 */
template <typename CharT>
concept is_wchar_and_16_bit_c = std::same_as<CharT, wchar_t> && wchar_is_16_bit;
/*!
 * @brief Concept that recognises the CharT argument as a wchar_t that is
 * exactly 32 bits long.
 *
 * @tparam CharT The type parameter to check.
 */
template <typename CharT>
concept is_wchar_and_32_bit_c = std::same_as<CharT, wchar_t> && wchar_is_32_bit;
/*!
 * @brief Concept that recognises the CharT argument as a UTF-16 code unit type:
 * char16_t, or wchar_t where it is 16 bits.
 *
 * @tparam CharT The type parameter to check.
 */
template <typename CharT>
concept utf16_char_c
    = std::same_as<CharT, char16_t> || is_wchar_and_16_bit_c<CharT>;
/*!
 * @brief Concept that recognises the CharT argument as a UTF-32 code unit type:
 * char32_t, or wchar_t where it is 32 bits.
 *
 * @tparam CharT The type parameter to check.
 */
template <typename CharT>
concept utf32_char_c
    = std::same_as<CharT, char32_t> || is_wchar_and_32_bit_c<CharT>;
/*!
 * @brief Alias for an unsigned integer type the same size as some character
 * type.
 *
 * For example, `std::uint8_t` for char and char8_t, `std::uint16_t` for
 * char16_t, and `std::uint32_t` for char32_t. For wchar_t it is
 * `std::uint16_t` or `std::uint32_t`, depending on the platform.
 *
 * Static casting a character to this type before widening it or operating on
 * it avoids sign extension when the character type is signed.
 *
 * @tparam CharT The character type to inspect.
 */
template <typename CharT>
using char_underlying_type_t = std::make_unsigned_t<std::remove_cvref_t<CharT>>;

UNICODE_BRIDGE_INTERNAL_NS_END

/*!
 * @brief Satisfied by a string-like type: one convertible to a
 * `std::basic_string_view` of its own character type.
 *
 * @tparam ArgType The type to check.
 */
template <typename ArgType>
concept string_like_c = is_char_type_c<char_type_of_t<ArgType>>
                        && std::convertible_to<
                            ArgType,
                            std::basic_string_view<char_type_of_t<ArgType>>>;

/*!
 * @brief Satisfied by a string-like type whose character type is a Unicode
 * character type.
 *
 * @tparam ArgType The type to check.
 */
template <typename ArgType>
concept unicode_string_like_c
    = string_like_c<ArgType> && char_type_is_unicode_c<char_type_of_t<ArgType>>;
/*!
 * @brief Satisfied by a single Unicode character, or by a string-like type
 * whose character type is a Unicode character type.
 *
 * @tparam ArgType The type to check.
 */
template <typename ArgType>
concept unicode_string_or_char_c
    = char_type_is_unicode_c<ArgType> || unicode_string_like_c<ArgType>;

/*!
 * @brief Satisfied by a single `char`, or by any type convertible to
 * `std::string_view`.
 *
 * @tparam ArgType The type to check.
 */
template <typename ArgType>
concept ascii_string_or_char_c
    = std::same_as<ArgType, char>
      || std::convertible_to<ArgType, std::string_view>;

/*!
 * @brief Satisfied by a single character of any character type, or by a
 * string-like type of any character type.
 *
 * @tparam ArgType The type to check.
 */
template <typename ArgType>
concept string_or_char_c = is_char_type_c<ArgType> || string_like_c<ArgType>;

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

/*!
 * @brief Views a string-like argument, or a single character, as a
 * `std::basic_string_view`.
 *
 * A single character is viewed as a one-character string. The view refers to
 * arg_arg itself, so arg_arg must outlive it.
 *
 * @tparam ArgType The argument type.
 * @param arg_arg The string-like argument or character.
 * @return A view of arg_arg.
 */
template <typename ArgType>
constexpr auto
    as_string_view(
        const ArgType& arg_arg
    ) noexcept
{
    if constexpr (is_char_type_c<ArgType>)
    {
        return std::basic_string_view<ArgType>(&arg_arg, 1);
    }
    else if constexpr (requires { typename char_type_of_t<ArgType>; })
    {
        return std::basic_string_view<char_type_of_t<ArgType>>(arg_arg);
    }
    else
    {
        return std::string_view(arg_arg);
    }
}

UNICODE_BRIDGE_INTERNAL_NS_END

/*!
 * @brief Enum representing the character type of a string.
 */
enum class character_type_enum
{
    //! char, treated as ASCII text.
    ascii,
    //! char8_t, treated as UTF-8 text.
    utf8,
    //! char16_t, treated as UTF-16 text.
    utf16,
    //! wchar_t on platforms where it is 16 bits, treated as UTF-16 text.
    utf16_wchar,
    //! char32_t, treated as UTF-32 text.
    utf32,
    //! wchar_t on platforms where it is 32 bits, treated as UTF-32 text.
    utf32_wchar
};

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

/*!
 * constexpr expression used for a false parameter; used for static asserts.
 */
template <typename>
constexpr bool dependent_false = false; // workaround before CWG2518/P2593R1

UNICODE_BRIDGE_INTERNAL_NS_END

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
