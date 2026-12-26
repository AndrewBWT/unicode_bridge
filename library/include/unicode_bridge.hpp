#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <expected>
#include <iterator>
#include <limits>
#include <optional>
#include <ostream>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
// For std::memcpy
#include <cstring>

/**
 * @file
 * @brief unicode_bridge: a header-only C++23 library for Unicode conversion and
 * validation.
 */

// ---- Macros ----

/*!
 * @brief Macro for name of unicode_bridge's main namespace.
 */
#define UNICODE_BRIDGE_NAMESPACE          unicode_bridge
/// @cond
/*!
 * @brief Macro identifying the name of unicode_bridge's internal namespace.
 */
#define UNICODE_BRIDGE_NAMESPACE_INTERNAL internal
/*!
 * @brief Macro that opens unicode_bridge's main namespace.
 */
#define UNICODE_BRIDGE_NS_BEGIN        \
    namespace UNICODE_BRIDGE_NAMESPACE \
    {
/*!
 * @brief Macro that closes unicode_bridge's main namespace.
 */
#define UNICODE_BRIDGE_NS_END }
/*!
 * @brief Macro that opens unicode_bridge's internal namespace.
 */
#define UNICODE_BRIDGE_INTERNAL_NS_BEGIN        \
    namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL \
    {
/*!
 * @brief Macro that closes unicode_bridge's internal namespace.
 */
#define UNICODE_BRIDGE_INTERNAL_NS_END }

/*!
 * @brief Macro used to call static_assert.
 *
 * Some compilers before C++23 would always compile a static_assert, even in if
 * constexpr code where it should not be compiled. This macro uses
 * dependent_false to ensure that its compilation is delayed.
 *
 * @param type_arg A template parameter used for dependent_false, to ensure
 * its compilation is delayed.
 * @param msg_arg The message the static_assert shows.
 */
#define UNICODE_BRIDGE_STATIC_ASSERT(type_arg, msg_arg)                 \
    static_assert(                                                      \
        ::UNICODE_BRIDGE_NAMESPACE::UNICODE_BRIDGE_NAMESPACE_INTERNAL:: \
            dependent_false<type_arg>,                                  \
        msg_arg                                                         \
    )
/// @endcond
/**
 * @namespace unicode_bridge
 * @brief The public API of unicode_bridge.
 *
 * REWRITE
 * CAN BE MOVED TO DOCS GROUP.DOX.
 */
UNICODE_BRIDGE_NS_BEGIN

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
using char_type_of_t = typename UNICODE_BRIDGE_NAMESPACE_INTERNAL::char_type_of<
    std::decay_t<StringLike>>::type;
UNICODE_BRIDGE_INTERNAL_NS_BEGIN

// ---- Empty structs used for concepts ----
/*!
 * @brief Tag type that identifies the input as a whole string, so that the
 * positions in error messages are given as code unit indexes (e.g. "the 3rd
 * code unit").
 */
struct string_arg
{};

/*!
 * @brief Tag type that identifies the input as a forward iterator, so that
 * error messages describe the error succeeding the current iterator position.
 */
struct forward_iterator_arg
{};

/*!
 * @brief Tag type that identifies the input as a backwards iterator, so that
 * error messages describe the error preceding the current iterator position.
 */
struct backward_iterator_arg
{};

/*!
 * @brief Concept to recognise one of the three tag types string_arg,
 * forward_iterator_arg or backward_iterator_arg.
 * @tparam Arg_Type The type to check.
 */
template <typename Arg_Type>
concept is_arg_type_c = std::same_as<Arg_Type, string_arg>
                        || std::same_as<Arg_Type, forward_iterator_arg>
                        || std::same_as<Arg_Type, backward_iterator_arg>;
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
 * -  A pair of input iterators, representing some substring.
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
 * @brief Partial specialization of the type trait string_arg_char_type for
 * std::pair of iterators.
 *
 * Uses std::iter_value_t to obtain the underlying character type.
 *
 * @tparam Itt The iterator type.
 */
template <typename Itt>
requires std::input_iterator<Itt>
struct string_arg_char_type<std::pair<Itt, Itt>>
{
    using type = std::iter_value_t<Itt>;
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

// TODO: All of these can be replaced with using char_underlying_type_t =
// std::make_unsigned_t<std::remove_cvref_t<CharT>>;
/*!
 * @brief A type trait to obtain, for a character type, an unsigned integer type
 * whose size is identical to it.
 *
 * Specializations provided for:
 * -  char and char8_t, providing uint8_t.
 * -  char16_t and wchar_t when 16 bits, providing uint16_t.
 * -  char32_t and wchar_t when 32 bits, providing uint32_t.
 *
 * Static casting a character to this type before widening it or operating on
 * it avoids sign extension when the character type is signed.
 *
 * The primary template is empty (it has no `type` member), so
 * char_underlying_type_t is ill-formed for unsupported types. Use the alias
 * char_underlying_type_t for convenience.
 *
 * @tparam CharT The character type to inspect.
 */
template <typename CharT>
struct char_underlying_type_object_t
{};

/*!
 * @brief Explicit specialization of the type trait
 * char_underlying_type_object_t for char.
 *
 * `type` yields `std::uint8_t`.
 */
template <>
struct char_underlying_type_object_t<char>
{
    using type = std::uint8_t;
};

/*!
 * @brief Explicit specialization of the type trait
 * char_underlying_type_object_t for char8_t.
 *
 * `type` yields `std::uint8_t`.
 */
template <>
struct char_underlying_type_object_t<char8_t>
{
    using type = std::uint8_t;
};

/*!
 * @brief Explicit specialization of the type trait
 * char_underlying_type_object_t for char16_t.
 *
 * `type` yields `std::uint16_t`.
 */
template <>
struct char_underlying_type_object_t<char16_t>
{
    using type = std::uint16_t;
};

/*!
 * @brief Explicit specialization of the type trait
 * char_underlying_type_object_t for char32_t.
 *
 * `type` yields `std::uint32_t`.
 */
template <>
struct char_underlying_type_object_t<char32_t>
{
    using type = std::uint32_t;
};

/*!
 * @brief Partial specialization of the type trait
 * char_underlying_type_object_t for wchar_t on systems where it's exactly 16
 * bits long.
 *
 * `type` yields `std::uint16_t`.
 *
 * @tparam CharT The type parameter to check.
 */
template <typename CharT>
requires is_wchar_and_16_bit_c<CharT>
struct char_underlying_type_object_t<CharT>
{
    using type = std::uint16_t;
};

/*!
 * @brief Partial specialization of the type trait
 * char_underlying_type_object_t for wchar_t on systems where it's exactly 32
 * bits long.
 *
 * `type` yields `std::uint32_t`.
 *
 * @tparam CharT The type parameter to check.
 */
template <typename T>
requires is_wchar_and_32_bit_c<T>
struct char_underlying_type_object_t<T>
{
    using type = std::uint32_t;
};

/*!
 * @brief Alias for representing an unsigned integer representation of some
 * character type.
 *
 * Using this, a static cast can be performed safely.
 *
 * @tparam CharT The character type to inspect.
 */
template <typename CharT>
using char_underlying_type_t =
    typename char_underlying_type_object_t<std::remove_cvref_t<CharT>>::type;
UNICODE_BRIDGE_INTERNAL_NS_END
// ---- Forward declarations ----
struct basic_unicode_error;
struct forward_scan_unicode_error;
struct unicode_conversion_error;
struct ascii_to_unicode_error;
struct prev_char32_error;
struct unicode_to_ascii_error;
struct next_char32_error;
UNICODE_BRIDGE_INTERNAL_NS_BEGIN
// ---- Internal namespace forward declarations ----
struct basic_unicode_error_factory;
struct forward_scan_unicode_error_factory;
struct unicode_to_ascii_error_factory;
struct prev_char32_error_factory;
struct next_char32_error_factory;
struct from_formatted_string_error_factory;
UNICODE_BRIDGE_INTERNAL_NS_END
// ---- Type Synonyms ----
// TODO: Remove these type synonyms.
/*!
 * @brief Alias for the result type of next_char32 and related
 * functions.
 * @tparam T The type of the value returned on success.
 */
template <typename T>
using next_char32_result = std::expected<T, next_char32_error>;
/*!
 * @brief Alias for the result type of convert_unicode_to_ascii and related
 * functions.
 * @tparam T The type of the value returned on success.
 */
template <typename T>
using unicode_to_ascii_result = std::expected<T, unicode_to_ascii_error>;
/*!
 * @brief Alias for the result type of convert_ascii_to_unicode and related
 * functions.
 * @tparam T The type of the value returned on success.
 */
template <typename T>
using ascii_to_unicode_result = std::expected<T, ascii_to_unicode_error>;
/*!
 * @brief Alias for the result type of unicode_conversion and related
 * functions.
 * @tparam T The type of the value returned on success.
 */
template <typename T>
using unicode_conversion_result = std::expected<T, unicode_conversion_error>;
/*!
 * @brief Alias for the result type of prev_char32 and related
 * functions.
 * @tparam T The type of the value returned on success.
 */
template <typename T>
using prev_char32_result = std::expected<T, prev_char32_error>;

// ---- Concepts ----
// Requires the above forward declarations.

/*!
 * @brief Concept that recognises the Error argument as one of the error types
 * exposed by unicode_bridge.
 *
 * These are unicode_conversion_error, ascii_to_unicode_error,
 * prev_char32_error, unicode_to_ascii_error and next_char32_error.
 *
 * It is used by unicode_bridge_exception to ensure that only these types
 * can be used as its template parameter.
 *
 * @tparam Error The type parameter to check.
 */
template <typename Error>
concept is_error_type_c = std::same_as<Error, unicode_conversion_error>
                          || std::same_as<Error, ascii_to_unicode_error>
                          || std::same_as<Error, prev_char32_error>
                          || std::same_as<Error, unicode_to_ascii_error>
                          || std::same_as<Error, next_char32_error>;
// TODO: My understanding of conversion between character types was incorrect.
// char to anything is fine. char16_t to wchar_t is not, a copy is required.
/*!
 * @brief Concept that checks whether two character types have the same
 * representation, so that a string of one can be viewed as a string of the
 * other.
 *
 * Both From and To must be character types (see is_char_type_c), and their
 * underlying unsigned integer types (see char_underlying_type_t) must be
 * identical, e.g. char and char8_t, or char16_t and a 16-bit wchar_t.
 *
 * @tparam From The first type parameter to check.
 * @tparam To The second type parameter to check.
 */
template <typename From, typename To>
concept char_convertible_to_c
    = is_char_type_c<From> && is_char_type_c<To>
      && std::same_as<
          UNICODE_BRIDGE_NAMESPACE_INTERNAL::char_underlying_type_t<From>,
          UNICODE_BRIDGE_NAMESPACE_INTERNAL::char_underlying_type_t<To>>;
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

// ---- Error Types ----

/*!
 * @brief The base error type in unicode_bridge.
 *
 * Contains all the data required to store errors found when processing
 * Unicode data, allowing the user to inspect the error, or use the in-built
 * error messages to decipher what went wrong.
 */
struct basic_unicode_error
{
public:
    // ---- Friend types ----
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        basic_unicode_error_factory;
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        unicode_to_ascii_error_factory;
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        forward_scan_unicode_error_factory;
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::next_char32_error_factory;
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::prev_char32_error_factory;
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        from_formatted_string_error_factory;
    friend struct prev_char32_error;
    friend struct unicode_conversion_error;
    friend struct unicode_to_ascii_error;
    friend struct forward_scan_unicode_error;
    /*!
     * @brief Error codes for Unicode errors that can be encountered when
     * moving forwards or backwards through a Unicode string.
     */
    enum class basic_unicode_error_code : uint8_t
    {
        // ---- UTF-8 Errors ----
        /*!
         * @brief The character is encoded using more bytes than necessary.
         *
         * In UTF-8 the same value can be written in several lengths. For
         * example, U+007F is `01111111` (0x7F) as one byte, but
         * `11000001 10111111` (0xC1 0xBF) also decodes to it. The Unicode
         * standard requires the shortest encoding, so the longer form is an
         * error.
         *
         * Uses:
         * - u8_code_points(). Contains the original bytes encountered.
         * - auxillery_data(). The number of u8_code_points() used.
         * - char32_character(). The value encoded by u8_code_points().
         */
        overlong_encoding,
        /*!
         * @brief The UTF-8 bytes decode to a value that is not a valid Unicode
         * scalar value.
         *
         * UTF-8's bit patterns can represent values that are not valid
         * Unicode: surrogates (U+D800 to U+DFFF, e.g. U+DFFF as 0xED 0xBF
         * 0xBF), and values above U+10FFFF.
         *
         * Uses:
         * - u8_code_points(). Contains the original bytes encountered.
         * - auxillery_data(). The number of u8_code_points() used.
         * - char32_character(). The invalid value encoded by
         * u8_code_points().
         */
        invalid_utf32_code_point_after_utf8_conversion,
        // ---- UTF-32 Errors ----
        /*!
         * @brief A UTF-32 code unit is not a valid Unicode scalar value.
         *
         * In UTF-32, each Unicode character is a single code unit, but not
         * every 32-bit value is a valid Unicode character: surrogates and
         * values above U+10FFFF are invalid.
         *
         * Uses:
         * - char32_character(). The invalid code unit.
         */
        invalid_utf32_code_point,
        /*!
         * @brief Used when the error is fully described by the error type
         * containing this basic_unicode_error, rather than by this code.
         */
        generic_error
    };
public:
    //! Enum error code.
    basic_unicode_error_code _code;
    //! Stores UTF-8 bytes.
    std::array<char8_t, 4> _u8_code_points;
    //! Stores a single UTF-32 character.
    char32_t _char32_character;
    //! Auxiliary data. Used for storing limits on arrays and enum values.
    std::uint8_t _auxillery_data;
    //! Stores two UTF-16 characters.
    std::array<char16_t, 2> _u16_code_points;
    //! The character type of the original input.
    character_type_enum _character_type;
    /*!
     * @brief Constructs basic_unicode_error object.
     * @param code_arg The enum value.
     * @param u8_code_points_arg The UTF-8 array value.
     * @param char32_character_arg The UTF-32 character value.
     * @param auxillery_data_arg The auxiliary data value.
     * @param u16_code_points_arg The UTF-16 array value.
     * @param character_type_arg The character type of the original input.
     */
    constexpr basic_unicode_error(
        const basic_unicode_error_code code_arg,
        const std::array<char8_t, 4>&  u8_code_points_arg,
        const char32_t                 char32_character_arg,
        const std::uint8_t             auxillery_data_arg,
        const std::array<char16_t, 2>& u16_code_points_arg,
        const character_type_enum      character_type_arg
    ) noexcept;
    /*!
     * @brief Given a character index and a string object, creates the error
     * message for the object.
     *
     * This function specifically creates the messages for the enums in
     * basic_unicode_error_code.
     *
     * The string object can either be a std::monostate (no string), a pair of
     * iterators, or a single string_view.
     *
     * Note that this will only work correctly on error enums explicitly defined
     * by the basic_unicode_error_code, except generic_error.
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @tparam Arg_Type The argument type. Tells the function what order the
     * iterator is in (if the string argument is an iterator).
     * @param character_index_arg The first index of the byte of interest.
     * @param string_arg The string of interest.
     * @return The error message representing the object.
     */
    template <typename Arg_Type, typename String_Type>
    requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
                 is_complete_unicode_string_arg_type_c<String_Type>
             && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<Arg_Type>
    constexpr std::u8string
        internal_message(
            const std::size_t  character_index_arg,
            const String_Type& string_arg
        ) const noexcept;
public:
    /*!
     * @brief Gets the object's code variable.
     * @return The object's code variable.
     */
    constexpr basic_unicode_error_code
        code() const noexcept;
    /*!
     * @brief Gets the object's u8_code_points variable.
     * @return The object's u8_code_points variable.
     */
    constexpr const std::array<char8_t, 4>&
        u8_code_points() const noexcept;
    /*!
     * @brief Gets the object's char32_character variable.
     * @return The object's char32_character variable.
     */
    constexpr char32_t
        char32_character() const noexcept;
    /*!
     * @brief Gets the object's auxiliary data variable.
     *
     * Note that, depending on what type of error this is, this data variable
     * may represent an enum. See truncated_sequence_sub_error and
     * invalid_continuation_byte_sub_error.
     *
     * @return The object's auxiliary data variable.
     */
    constexpr std::uint8_t
        auxillery_data() const noexcept;
    /*!
     * @brief Gets the object's u16_code_points variable.
     * @return The object's u16_code_points variable.
     */
    constexpr const std::array<char16_t, 2>&
        u16_code_points() const noexcept;
    /*!
     * @brief Gets the character type of the original input.
     * @return The character type of the original input.
     */
    constexpr character_type_enum
        character_type() const noexcept;
};

/*!
 * @brief The error type used for errors encountered when scanning a stream of
 * characters forwards (left to right).
 *
 * It builds on basic_unicode_error. The only public functions are
 * those which allow the user to extract its data.
 */
struct forward_scan_unicode_error
{
public:
    // ---- Friend types ----
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        unicode_to_ascii_error_factory;
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        forward_scan_unicode_error_factory;
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::next_char32_error_factory;
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        from_formatted_string_error_factory;
    friend struct unicode_to_ascii_error;
    friend struct next_char32_error;
    friend struct unicode_conversion_error;
    friend struct from_formatted_string_error;
    /*!
     * @brief Error codes for the encoding errors that can be found when
     * reading a Unicode string forwards (left to right).
     *
     * The comments show which parts of error() (the contained
     * basic_unicode_error) are meaningful for each error.
     */
    enum class forward_scan_unicode_error_code : uint8_t
    {
        /*!
         * @brief The error is described by the contained basic_unicode_error's
         * own code; see error().code().
         */
        basic_unicode_error,
        // ---- UTF-8 Errors ----
        /*!
         * @brief The first byte of a UTF-8 sequence is not a valid leading
         * byte.
         *
         * UTF-8 characters are sequences of 1-4 bytes. A 1-byte sequence is in
         * the form 0xxxxxxx; longer sequences start with a byte in the form
         * 110xxxxx, 1110xxxx or 11110xxx. A first byte in none of these forms
         * is an invalid leading byte.
         *
         * Uses:
         * - error().u8_code_points() (only index 0).
         */
        invalid_leading_byte,
        /*!
         * @brief The input ended before a multi-byte UTF-8 sequence was
         * complete.
         *
         * In a multi-byte sequence, the leading byte gives the sequence's
         * length:
         * - 110xxxxx: 2 bytes
         * - 1110xxxx: 3 bytes
         * - 11110xxx: 4 bytes
         *
         * If the input has fewer bytes remaining than that, the sequence is
         * truncated.
         *
         * Uses:
         * - error().u8_code_points() (index 0, indexes {0,1}, or indexes
         * {0,1,2}).
         * - error().auxillery_data(). A truncated_sequence_sub_error value,
         * cast to std::uint8_t.
         */
        truncated_sequence,
        /*!
         * @brief A byte after the leading byte of a multi-byte UTF-8 sequence
         * is not a continuation byte.
         *
         * In a multi-byte sequence, every byte after the leading byte (a
         * continuation byte) must be in the form 10xxxxxx. If any is not, this
         * error is used.
         *
         * Uses:
         * - error().u8_code_points() (from indexes {0,1} up to {0,1,2,3}).
         * - error().auxillery_data(). An invalid_continuation_byte_sub_error
         * value, cast to std::uint8_t.
         */
        invalid_continuation_byte,
        // ---- UTF-16 Errors ----
        /*!
         * @brief A high surrogate was followed by the end of the input.
         *
         * In UTF-16, a Unicode character is either a single code unit, or a
         * pair: a high surrogate followed by a low surrogate.
         *
         * Uses:
         * - error().u16_code_points() (only the first element).
         * - error().character_type(). Whether the input was char16_t or
         * wchar_t.
         */
        high_surrogate_then_end_of_stream,
        /*!
         * @brief A high surrogate was followed by something other than a low
         * surrogate.
         *
         * In UTF-16, a Unicode character is either a single code unit, or a
         * pair: a high surrogate followed by a low surrogate.
         *
         * Uses:
         * - error().u16_code_points() (both elements).
         * - error().character_type(). Whether the input was char16_t or
         * wchar_t.
         */
        high_surrogate_not_followed_by_low_surrogate,
        /*!
         * @brief A low surrogate was found without a high surrogate before it
         * (e.g. at the start of the input).
         *
         * In UTF-16, a Unicode character is either a single code unit, or a
         * pair: a high surrogate followed by a low surrogate.
         *
         * Uses:
         * - error().u16_code_points() (only the first element).
         * - error().character_type(). Whether the input was char16_t or
         * wchar_t.
         */
        unexpected_low_surrogate,
        /*!
         * @brief Used when the error is fully described by the error type
         * containing this forward_scan_unicode_error, rather than by this code.
         *
         * An example is unicode_to_ascii_error. Consider a UTF-8 string that is
         * valid Unicode, but contains characters outside ASCII. To avoid
         * duplicating fields, unicode_to_ascii_error stores that error's data
         * in a forward_scan_unicode_error, with this code signalling that its
         * own code describes the error.
         */
        generic_error,
    };
    /*!
     * @brief The details of a truncated_sequence error.
     *
     * The values are named expected_N_found_M, where N is the number of bytes
     * the leading byte requires, and M is the number of bytes found.
     */
    enum class truncated_sequence_sub_error : uint8_t
    {
        expected_2_found_1,
        expected_3_found_1,
        expected_3_found_2,
        expected_4_found_1,
        expected_4_found_2,
        expected_4_found_3
    };
    /*!
     * @brief The details of an invalid_continuation_byte error.
     *
     * The values are named size_X_invalid_indexes_Y, where X is the number of
     * bytes the leading byte requires, and Y lists the positions of the
     * invalid continuation bytes (the leading byte is index 0).
     */
    enum class invalid_continuation_byte_sub_error : uint8_t
    {
        size_2_invalid_indexes_1,
        size_3_invalid_indexes_1,
        size_3_invalid_indexes_2,
        size_3_invalid_indexes_1_2,
        size_4_invalid_indexes_1,
        size_4_invalid_indexes_2,
        size_4_invalid_indexes_3,
        size_4_invalid_indexes_1_2,
        size_4_invalid_indexes_1_3,
        size_4_invalid_indexes_2_3,
        size_4_invalid_indexes_1_2_3,
    };
private:
    //! Internal enum which represents the type of error.
    forward_scan_unicode_error_code _code;
    //! Internal basic_unicode_error, which holds all the data about the error.
    basic_unicode_error _basic_unicode_error;
    /*!
     * @brief Constructor.
     * @param code_arg Used to initialise _code.
     * @param basic_unicode_error_arg Used to initialise _basic_unicode_error
     */
    constexpr forward_scan_unicode_error(
        const forward_scan_unicode_error_code code_arg,
        const basic_unicode_error&            basic_unicode_error_arg
    ) noexcept;
    /*!
     * @brief Given a character index and a string object, creates the error
     * message for the object.
     *
     * This function specifically creates the messages for the enums in
     * forward_scan_unicode_error_code.
     *
     * The string object can either be a std::monostate (no string), a pair of
     * iterators, or a single string_view.
     *
     * Note that this produces no message for generic_error, which is described
     * by the containing error type.
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @tparam Arg_Type The argument type. Tells the function what order the
     * iterator is in (if the string argument is an iterator).
     * @param character_index_arg The first index of the byte of interest.
     * @param string_arg The string of interest.
     * @return The error message representing the object.
     */
    template <typename Arg_Type, typename String_Type>
    requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
                 is_complete_unicode_string_arg_type_c<String_Type>
             && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<Arg_Type>
    constexpr std::u8string
        message(
            const std::size_t  character_index_arg,
            const String_Type& string_arg
        ) const noexcept;
public:
    /*!
     * @brief Gets the object's forward_scan_unicode_error_code variable.
     * @return The object's forward_scan_unicode_error_code variable.
     */
    constexpr forward_scan_unicode_error_code
        code() const noexcept;
    /*!
     * @brief Gets a reference to the object's basic_unicode_error variable.
     * @return A reference to the object's basic_unicode_error variable.
     */
    constexpr const basic_unicode_error&
        error() const noexcept;
};

/*!
 * @brief Represents a Unicode error found when converting a complete string.
 *
 * The error is used when scanning a complete string forwards. It uses an
 * instance of forward_scan_unicode_error internally.
 */
struct unicode_conversion_error
{
public:
    // ---- Friend types ----
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        unicode_to_ascii_error_factory;
    friend struct unicode_to_ascii_error;
private:
    //! Internal forward_scan_unicode_error object containing error data.
    forward_scan_unicode_error _forward_scan_unicode_error;
    //! The position in the input where the error occurred.
    std::size_t _character_index;
    //! Number of characters written to the output string.
    std::size_t _partial_output_size;
    /*!
     * @brief Given a string object, creates the error
     * message for the object.
     *
     * The string object can either be a std::monostate (no string), a pair of
     * iterators, or a single string_view.
     *
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @tparam Arg_Type The argument type. Tells the function what order the
     * iterator is in (if the string argument is an iterator).
     * @param str_arg The string of interest.
     * @return The error message representing the object.
     */
    template <typename Arg_Type, typename String_Type>
    requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
                 is_complete_unicode_string_arg_type_c<String_Type>
             && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<Arg_Type>
    constexpr std::u8string
        message(const String_Type& str_arg) const noexcept;
public:
    /*!
     * @brief Constructor.
     * @param character_index_arg The position in the input where the error
     * occurred.
     * @param basic_unicode_error_arg The forward_scan_unicode_error describing
     * the error.
     * @param partial_output_size_arg The number of characters written to the
     * output before failure.
     */
    constexpr unicode_conversion_error(
        const std::size_t                 character_index_arg,
        const forward_scan_unicode_error& basic_unicode_error_arg,
        const std::size_t                 partial_output_size_arg
    ) noexcept;
    /*!
     * @brief Gets the object's forward_scan_unicode_error.
     * @return The object's forward_scan_unicode_error.
     */
    constexpr const forward_scan_unicode_error&
        error() const noexcept;
    /*!
     * @brief Gets the object's std::size_t representing where the error is.
     * @return Represents where the error is in the input string.
     */
    constexpr std::size_t
        character_index() const noexcept;
    /*!
     * @brief Gets the number of characters written to the output before
     * failure.
     * @return std::size_t representing the number of characters written to the
     * output.
     */
    constexpr std::size_t
        partial_output_size() const noexcept;
    /*!
     * @brief Creates error message.
     *
     * This variant is used when the original input string is not known.
     *
     * @return A std::u8string representing the error.
     */
    constexpr std::u8string
        message() const noexcept;
    /*!
     * @brief Creates error message.
     *
     * This variant is used when the original input string is known.
     *
     * @tparam ArgType The type of the input string.
     * @param str_arg The original input string.
     * @return A std::u8string representing the error.
     */
    template <typename ArgType>
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
             && std::convertible_to<
                 ArgType,
                 std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::u8string
        message(ArgType str_arg) const noexcept;
    /*!
     * @brief Builds and returns a string representing this error.
     *
     * It is assumed the argument represents the character originally used to
     * create the error.
     *
     * @tparam CharT The type of the input character.
     * @param char_arg The original input character used to create the error.
     * @return A string representing the error.
     */
    template <typename CharT>
    requires char_type_is_unicode_c<CharT>
    constexpr std::u8string
        message(const CharT char_arg) const noexcept;
};

/*!
 * @brief Error for when converting ASCII to Unicode fails (see
 * convert_ascii_to_unicode).
 */
struct ascii_to_unicode_error
{
private:
    //! Character found that is invalid.
    char _character;
    //! The index of the character where the error occurred.
    //! Note that this is the same as the number of characters written to the
    //! output string, as each ASCII character will only take up a single
    //! Unicode scalar value.
    std::size_t _index;
    /*!
     * @brief Given an ASCII string object, creates the error
     * message for the object.
     *
     * The string object can either be a std::monostate (no string), a pair of
     * iterators, or a single string_view.
     *
     * @tparam String_Type The string type. Must adhere to
     * is_complete_ascii_string_arg_type_c.
     * @tparam Arg_Type The argument type. Tells the function what order the
     * iterator is in (if the string argument is an iterator).
     * @param str_arg The string of interest.
     * @return The error message representing the object.
     */
    template <typename Arg_Type, typename String_Type>
    requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
                 is_complete_ascii_string_arg_type_c<String_Type>
             && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<Arg_Type>
    constexpr std::u8string
        message(const String_Type& str_arg) const;
public:
    /*!
     * @brief Constructor
     * @param index_arg Internal index of error.
     * @param character_arg Internal invalid character.
     */
    constexpr ascii_to_unicode_error(
        const std::size_t index_arg,
        const char        character_arg
    ) noexcept;
    /*!
     * @brief Returns the invalid character.
     * @return The invalid character.
     */
    constexpr char
        get_character() const noexcept;
    /*!
     * @brief Returns the index of the invalid character in the input.
     * @return The index of the invalid character.
     */
    constexpr std::size_t
        get_index() const noexcept;
    /*!
     * @brief Creates and returns the error message for this error.
     *
     * @param complete_string_arg The string that originally created the error.
     * Used to create the output message.
     * @return A string representing the error.
     */
    constexpr std::u8string
        message(const std::string_view complete_string_arg) const;
    /*!
     * @brief Creates and returns a message representing this error.
     * @param char_arg The character which created this error.
     * @return A string representing this error.
     */
    constexpr std::u8string
        message(const char char_arg) const;
    /*!
     * @brief Creates and returns the error message for this error.
     *
     * @return A string representing the error.
     */
    constexpr std::u8string
        message() const;
};

/*!
 * @brief Error type for when a conversion from Unicode to ASCII fails.
 *
 * Uses an instance of unicode_conversion_error internally.
 */
struct unicode_to_ascii_error
{
public:
    // ---- Friend types ----
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        unicode_to_ascii_error_factory;

    /*!
     * @brief Enum representing the different types of error this class can
     * represent.
     *
     * There is an enum for each error representative of a conversion from
     * UTF-8, 16 and 32.
     */
    enum unicode_to_ascii_error_code
    {
        /*!
         * @brief The UTF-8 input is valid, but contains a character outside
         * ASCII.
         */
        non_ascii_character_found_from_utf8,
        /*!
         * @brief The UTF-16 input is valid, but contains a character outside
         * ASCII.
         */
        non_ascii_character_found_from_utf16,
        /*!
         * @brief The UTF-32 input is valid, but contains a character outside
         * ASCII.
         */
        non_ascii_character_found_from_utf32,
        /*!
         * @brief The input is not valid Unicode; error() describes the
         * problem.
         */
        invalid_unicode_character
    };
private:
    //! Local enum representing the error.
    unicode_to_ascii_error_code _code;
    //! Local variable containing all the error data.
    unicode_conversion_error _error;
    /*!
     * @brief Constructor
     * @param code_arg Value to set _code to
     * @param error_arg Value to set _error to.
     */
    constexpr unicode_to_ascii_error(
        const unicode_to_ascii_error_code code_arg,
        const unicode_conversion_error&   error_arg
    ) noexcept;
    /*!
     * @brief Given a Unicode string object, creates the error
     * message for the object.
     *
     * The string object can either be a std::monostate (no string), a pair of
     * iterators, or a single string_view.
     *
     * Note, the name change compared to many other structs in this library is
     * due to there being a name conflict.
     *
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @param str_arg The string of interest.
     * @return The error message representing the object.
     */
    template <typename String_Type>
    requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        is_complete_unicode_string_arg_type_c<String_Type>
        constexpr std::u8string
        internal_message(String_Type str_arg) const;
public:
    /*!
     * @brief Gets the error code.
     * @return The error code.
     */
    constexpr unicode_to_ascii_error_code
        get_enum() const noexcept;
    /*!
     * @brief Gets the contained unicode_conversion_error.
     * @return A const reference to the contained unicode_conversion_error.
     */
    constexpr const unicode_conversion_error&
        error() const noexcept;
    /*!
     * @brief Creates error message for the object.
     *
     * This variant is used when the original input string is not known.
     *
     * @return A std::u8string representing the error.
     */
    constexpr std::u8string
        message() const;
    /*!
     * @brief Builds and returns a string representing this error.
     *
     * It takes a templated argument parameter, which it is assumed is the
     * original object which created the error message. It is used to build the
     * returned string.
     *
     * @tparam ArgType The type of the argument parameter. Convertible to a
     * string view.
     * @param str_arg The string argument parameter.
     * @return A std::u8string representing the error.
     */
    template <typename ArgType>
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
             && std::convertible_to<
                 ArgType,
                 std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::u8string
        message(ArgType str_arg) const;
    /*!
     * @brief Builds and returns a string representing this object.
     *
     * The string is built using the character input char_arg. It is assumed
     * char_arg was the original character which created the error.
     *
     * @tparam CharT The type of the input character.
     * @param char_arg The input character.
     * @return A string representing the error.
     */
    template <typename CharT>
    requires char_type_is_unicode_c<CharT>
    constexpr std::u8string
        message(const CharT char_arg) const;
};

/*!
 * @brief This error type describes a Unicode error encountered when moving
 * forwards through an iterator over some Unicode string.
 *
 * Uses an instance of forward_scan_unicode_error internally.
 */
struct next_char32_error
{
public:
    // ---- Friend types ----
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::next_char32_error_factory;
    /*!
     * @brief Enum describing the different types of error next_char32_error can
     * hold.
     */
    enum class next_char32_error_code
    {
        /*!
         * @brief The error is fully described by error().
         */
        unicode_error,
        /*!
         * @brief Signifies that the error corresponds to the iterator being
         * exhausted - no more values can be extracted from it.
         */
        iterator_end
    };
private:
    //! Local enum representing the type of error.
    next_char32_error_code _code;
    //! Local variable encoding certain types of error.
    forward_scan_unicode_error _error;
    /*!
     * @brief Constructor.
     * @param code_arg Value to set _code to.
     * @param error_arg Value to set _error to.
     */
    constexpr next_char32_error(
        const next_char32_error_code      code_arg,
        const forward_scan_unicode_error& error_arg
    ) noexcept;
    /*!
     * @brief Given a Unicode string object, creates the error
     * message for the object.
     *
     * The string object can either be a std::monostate (no string), a pair of
     * iterators, or a single string_view.
     *
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @tparam Arg_Type The argument type. Tells the function what order the
     * iterator is in (if the string argument is an iterator).
     * @param str_arg The string of interest.
     * @return The error message representing the object.
     */
    template <typename Arg_Type, typename String_Type>
    requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        is_complete_unicode_string_arg_type_c<String_Type>
        constexpr std::u8string
        message(const String_Type& str_arg) const;
public:
    /*!
     * @brief Gets the error code.
     * @return The error code.
     */
    constexpr next_char32_error_code
        get_enum() const noexcept;
    /*!
     * @brief Gets the contained forward_scan_unicode_error.
     * @return A const reference to the contained forward_scan_unicode_error.
     */
    constexpr const forward_scan_unicode_error&
        error() const noexcept;
    /*!
     * @brief Creates error message for the object.
     *
     * This variant is used when the original input string is known.
     *
     * @tparam ItteratorType The type of the string iterator passed to the
     * function.
     * @param itt_begin_arg The beginning iterator.
     * @param itt_end_arg The end iterator.
     * @return A string representative of the error.
     */
    template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
    constexpr std::u8string
        message(ItteratorType itt_begin_arg, ItteratorType itt_end_arg) const;
    /*!
     * @brief Creates error message for the object.
     *
     * This variant is used when the original input string is not known.
     *
     * @return A string representative of the error.
     */
    constexpr std::u8string
        message() const;
};

/*!
 * @brief Error type representing errors found when scanning an iterator
 * containing characters backwards.
 *
 * It contains an instance of basic_unicode_error, which contains all the actual
 * data regarding the error.
 */
struct prev_char32_error
{
public:
    // ---- Friend types ----
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::prev_char32_error_factory;
    /*!
     * @brief Enum representing the different types of error that can be
     * encountered when reading a Unicode iterator pair backwards.
     */
    enum class prev_char32_error_code
    {
        /*!
         * @brief Some errors can be encoded by a basic_unicode_error. This enum
         * signifies the use of one of basic_unicode_error's own error codes.
         */
        base_unicode_error,
        /*!
         * @brief The current iterator is already at the beginning of the
         * range, so there are no more characters to extract.
         */
        iterator_end,
        // ---- UTF-8 Errors ----
        /*!
         * @brief Indicates that a set of continuation bytes have been
         * encountered, but no leading byte associated with them was found. This
         * error is triggered after the fourth continuation byte is found.
         */
        no_valid_leading_byte_found,
        /*!
         * @brief Indicates that the number of continuation bytes found does not
         * match the number the leading byte found indicated.
         */
        leading_byte_sequence_length_mismatch,
        /*!
         * @brief A byte was found that is neither a continuation byte nor a
         * valid leading byte.
         *
         * When scanning forwards, this case is split into
         * invalid_leading_byte and invalid_continuation_byte. When scanning
         * backwards the two cannot be told apart, so a single code is used.
         */
        invalid_utf8_byte,
        /*!
         * @brief Indicates a set of continuation bytes have been found, but the
         * iterator reaches the beginning before the leading byte can be found.
         */
        iterator_begin_reached_before_leading_byte,
        // ---- UTF-16 Errors ----
        /*!
         * @brief In UTF-16, a low surrogate is the first code unit of the
         * input, so it has no high surrogate before it.
         */
        low_surrogate_then_start_of_stream,
        /*!
         * @brief Indicates a low surrogate is encountered, then a UTF-16
         * character that is not a high-surrogate.
         */
        low_surrogate_not_preceded_by_high_surrogate,
        /*!
         * @brief A high surrogate was found that is not followed by a low
         * surrogate (scanning backwards, it was found where a complete
         * character was expected to end).
         */
        unexpected_high_surrogate
    };
private:
    //! Encodes all the error data.
    basic_unicode_error _basic_unicode_error;
    //! Encodes the error itself.
    prev_char32_error_code _code;
    /*!
     * @brief Constructor
     * @param code_arg Value to set _code to
     * @param basic_unicode_error_arg Value to set _basic_unicode_error to.
     */
    constexpr prev_char32_error(
        const prev_char32_error_code code_arg,
        const basic_unicode_error&   basic_unicode_error_arg
    ) noexcept;
    /*!
     * @brief Given a Unicode string object, creates the error
     * message for the object.
     *
     * The string object can either be a std::monostate (no string), a pair of
     * iterators, or a single string_view.
     *
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @param iterator_args The string of interest.
     * @return The error message representing the object.
     */
    template <typename String_Type>
    requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        is_complete_unicode_string_arg_type_c<String_Type>
        constexpr std::u8string
        message(const String_Type& iterator_args) const;
public:
    /*!
     * @brief Gets the error code.
     * @return The error code.
     */
    constexpr prev_char32_error_code
        get_enum() const noexcept;
    /*!
     * @brief Gets the contained basic_unicode_error.
     * @return A const reference to the contained basic_unicode_error.
     */
    constexpr const basic_unicode_error&
        error() const noexcept;
    /*!
     * @brief Given two iterators representing the current position and the
     * beginning of a string, creates the error message representative of the
     * object.
     * @tparam ItteratorType The iterator type. Must contain a Unicode
     * character.
     * @param itt_end_arg The end iterator. This is the current position of the
     * iterator.
     * @param itt_begin_arg The beginning of the iterator. Moving backwards,
     * itt_end_arg should be moving towards this.
     * @return The error message representative of this object.
     */
    template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
    constexpr std::u8string
        message(ItteratorType itt_end_arg, ItteratorType itt_begin_arg) const;
    /*!
     * @brief Creates the error message representative of the object.
     * @return The error message representative of this object.
     */
    constexpr std::u8string
        message() const;
};

/*!
 * @brief Represents an error found when converting a formatted Unicode string
 * to a Unicode string.
 */
struct from_formatted_string_error
{
public:
    // ---- Friend types ----
    friend struct UNICODE_BRIDGE_NAMESPACE_INTERNAL::
        from_formatted_string_error_factory;
    /*!
     * @brief Enum representing the different errors in
     * from_formatted_string_error.
     */
    enum class error_code
    {
        //! An invalid Unicode character was found.
        invalid_unicode_char,
        //! An invalid ASCII character was found.
        ascii_out_of_range,
        //! An escape character was found in the formatted string, but the
        //! Unicode character that should have followed it could not be
        //! extracted.
        escape_char_then_unable_to_extract_unicode,
        //! An escape character was found, then the end of input was
        //! encountered.
        escape_char_then_end_of_input,
        //! A backslash began an escape sequence, but what followed was not
        //! one of the recognised escape characters.
        unrecognised_escape_char,
        //! A set number of hex digits were expected, but the end of the input
        //! was found.
        reading_hex_end_of_input_found,
        //! While reading hex digits, invalid Unicode was found.
        reading_hex_unable_to_extract_unicode,
        //! After an escape character and an identifier for a set-sized hex
        //! sequence was found, not all the set number of characters were hex.
        invalid_hex_digit,
        //! After an escape character and characters representing a Unicode
        //! character were processed, the resulting character was invalid
        //! Unicode.
        invalid_unicode_after_conversion,
        //! The end of the input was found before any characters could be
        //! processed.
        end_of_input
    };
private:
    //! The enum representing the error.
    error_code _code;
    //! A structure representing the error's values.
    forward_scan_unicode_error _forward_scan_error;
    //! The numeric values associated with the error.
    std::array<std::size_t, 3> _numeric_values;
    //! A string representing the error's ASCII values.
    std::string _string;
    //! A UTF-32 character representing the error's values.
    char32_t _char32;
    //! The output character type.
    character_type_enum _character_output_type;
    /*!
     * @brief Constructor for the error.
     * @param code_arg The error code.
     * @param forward_scan_error_arg The forward_scan argument.
     * @param string_arg The ASCII characters.
     * @param numeric_values_arg The array of size_t values.
     * @param char32_arg The UTF-32 character.
     * @param character_output_type_arg The output type.
     */
    constexpr from_formatted_string_error(
        error_code                        code_arg,
        const forward_scan_unicode_error& forward_scan_error_arg,
        const std::string_view            string_arg,
        const std::array<std::size_t, 3>  numeric_values_arg,
        const char32_t                    char32_arg,
        const character_type_enum         character_output_type_arg
    ) noexcept;
    /*!
     * @brief Internal message creation function.
     *
     * Uses generics to have one source where the error is built.
     *
     * @tparam ArgType The ArgType that denotes how the string is read. See
     * is_arg_type_c.
     * @tparam String_Type The string type used to build the error message.
     * @param string_type_arg The string used to build the error message.
     * @return A string representing this object.
     */
    template <typename ArgType, typename String_Type>
    requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
                 is_complete_unicode_string_arg_type_c<String_Type>
             && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<ArgType>
    constexpr std::u8string
        message_internal(const String_Type& string_type_arg) const;
public:
    /*!
     * @brief Returns the object's error code.
     * @return The object's error_code.
     */
    constexpr error_code
        code() const noexcept;
    /*!
     * @brief Returns a cref of the object's forward_scan_unicode_error.
     * @return A cref to the object's forward_scan_unicode_error.
     */
    constexpr const forward_scan_unicode_error&
        get_forward_scan_error() const noexcept;
    /*!
     * @brief Returns a cref to the object's internal numeric array.
     * @return A cref to the object's numeric array.
     */
    constexpr const std::array<std::size_t, 3>&
        numeric_values() const noexcept;
    /*!
     * @brief Returns a string_view to the object's ASCII string.
     * @return A string_view to the object's ASCII string.
     */
    constexpr const std::string_view
        string() const noexcept;
    /*!
     * @brief Returns the object's UTF-32 character.
     * @return The object's UTF-32 character.
     */
    constexpr char32_t
        char32() const noexcept;
    /*!
     * @brief Returns the object's input character type.
     * @return The object's input character type.
     */
    constexpr character_type_enum
        input_character_type() const noexcept;
    /*!
     * @brief Builds and returns a string representing this error.
     *
     * The string is built using a pair of iterators which it is assumed
     * represent the original string that created the error.
     *
     * @tparam ItteratorType The type of the iterator arguments.
     * @param itt_begin_arg The iterator representing the beginning of the
     * string.
     * @param itt_end_arg The iterator representing the end of the string.
     * @return A string representing the error.
     */
    template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
    constexpr std::u8string
        message(ItteratorType itt_begin_arg, ItteratorType itt_end_arg) const;
    /*!
     * @brief Builds and returns a string representing this error.
     *
     * @return A string representing the error.
     */
    constexpr std::u8string
        message() const;
    /*!
     * @brief Builds and returns a string representing this error.
     *
     * The string is built using a string argument which it is assumed
     * represents the original string that created the error.
     * @tparam ArgType The type of string argument, which it is assumed can be
     * converted to a string_view.
     * @param str_arg The string that created the error.
     * @return A string representing the error.
     */
    template <typename ArgType>
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
             && std::convertible_to<
                 ArgType,
                 std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::u8string
        message(ArgType str_arg) const;
    /*!
     * @brief Builds and returns a string representing this error.
     *
     * The string is built using a character argument which it is assumed
     * represents the original character that created the error.
     * @tparam CharT The type of the character argument.
     * @param char_arg The character argument.
     * @return A string representing the error.
     */
    template <typename CharT>
    requires char_type_is_unicode_c<CharT>
    constexpr std::u8string
        message(const CharT char_arg) const;
};

/*!
 * @brief Exception type for the errors exposed by unicode_bridge.
 *
 * The concept ensures that this object can only hold the error types exposed
 * by the library.
 * @tparam Error_Type The internal type of the exception.
 */
template <typename Error_Type>
requires is_error_type_c<Error_Type>
class unicode_bridge_exception : public std::exception
{
private:
    //! The internal error.
    Error_Type _error;
    //! The error message, built on the first call to what() and then reused.
    //! Mutable so that what(), a const function, can build it.
    mutable std::string _what_cache;
public:
    /*!
     * @brief Constructor.
     * @param error_arg The error this exception holds.
     */
    constexpr explicit unicode_bridge_exception(const Error_Type& error_arg
    ) noexcept;
    /*!
     * @brief Returns a string containing the error message.
     *
     * The message is UTF-8 encoded: the returned bytes should be treated as
     * UTF-8 text.
     * @return A null-terminated, UTF-8 encoded explanation of the error.
     */
    const char*
        what() const noexcept override;
    /*!
     * @brief Gets the error this exception holds.
     * @return A const reference to the error.
     */
    constexpr const Error_Type&
        error() const noexcept;
};

// Forward declarations.
template <typename CharT>
requires char_type_is_unicode_c<CharT>
struct unicode_print;
template <typename CharT>
requires char_type_is_unicode_c<CharT>
std::ostream&
    operator<<(
        std::ostream&               ostream_arg,
        const unicode_print<CharT>& up_print_arg
    );

// ---- unicode_print object
/*!
 * @brief Object used to make printing Unicode characters using std::cout
 * easier.
 *
 * std::cout only works with std::string. By casting a std::u8string to a
 * std::string, a std::u8string's bytes can be sent to the console. Assuming the
 * console understands Unicode, the Unicode strings can then be printed.
 *
 * Typically this code looks something like this:
 *
 * @code
 * std::cout << reinterpret_cast<const char*>(str.data()) << std::endl;
 * @endcode
 *
 * unicode_print is designed to streamline this process, while also providing
 * functionality to print any of the Unicode string types available in C++ -
 * that is, std::u8string, std::u16string, std::u32string and std::wstring.
 *
 * Below are intended examples of its use:
 *
 * @code
 * std::cout << unicode_print(u8"hello") << std::endl;
 * std::cout << unicode_print(U"hello") << std::endl;
 * std::string result = unicode_print(u"hello").str();
 * @endcode
 *
 * To be clear, it works as follows. UTF-8 input is copied through unchanged.
 * For UTF-16, UTF-32 and wchar_t input, each character is decoded and
 * re-encoded as UTF-8. Values above U+10FFFF cannot be encoded and are replaced
 * with U+FFFD. Lone surrogates are encoded as UTF-8 anyway, producing invalid
 * UTF-8, rather than being rejected.
 *
 * str() extracts the actual std::string created as a result.
 *
 * Be careful with unicode_print's use, as it does not own the
 * argument given. If the original std::basic_string used to initialise it goes
 * out of scope, using it is undefined behaviour.
 *
 * Deduction guides mean the template argument can be omitted.
 *
 * @tparam CharT Internal Unicode character type.
 */
template <typename CharT>
requires char_type_is_unicode_c<CharT>
struct unicode_print
{
private:
    //! The string_view pointing to the original string.
    std::basic_string_view<CharT> _str;
    // TODO: Remove wchar_t output type.
    /*!
     * @brief Writes the object's string_view to out, an output iterator.
     *
     * Depending on `CharT`, this function works as follows. UTF-8 input is
     * copied through unchanged. For UTF-16, UTF-32 and wchar_t input, each
     * character is decoded and re-encoded as UTF-8. Values above U+10FFFF
     * cannot be encoded and are replaced with U+FFFD. Lone surrogates are
     * encoded as UTF-8 anyway, producing invalid UTF-8, rather than being
     * rejected.
     *
     * OutChar may also be wchar_t, though the library itself only uses char;
     * support for wchar_t output will be removed.
     *
     * @tparam OutChar The character type of the output iterator.
     * @tparam Out The output iterator's type.
     * @param out_arg The output iterator.
     * @return The output iterator, advanced past the written characters.
     */
    template <typename OutChar, typename Out>
    requires (std::same_as<OutChar, char> || std::same_as<OutChar, wchar_t>)
             && std::output_iterator<Out, OutChar>
    constexpr Out
        write_to(Out out_arg) const;
public:
    /*!
     * @brief Constructor.
     * @param str_arg The string to print. It is not copied, so it must outlive
     * this object.
     */
    constexpr explicit unicode_print(const std::basic_string_view<CharT> str_arg
    ) noexcept;
    /*!
     * @brief Converts the object's string to a UTF-8 encoded `std::string`.
     *
     * See the class description for how each Unicode character type is
     * converted.
     *
     * @return A string representing the Unicode string the object points to.
     */
    constexpr std::string
        str() const;
    /*!
     * @brief Streaming operator for unicode_print. Writes to the stream as
     * UTF-8.
     *
     * See the class description for how each Unicode character type is
     * converted.
     *
     * @param ostream_arg The stream the output is sent to.
     * @param up_print_arg The object that holds the string to be printed.
     * @return A reference to the input parameter ostream_arg.
     */
    friend std::ostream& operator<< <CharT>(
        std::ostream&        ostream_arg,
        const unicode_print& up_print_arg
    );
};

/// @cond
unicode_print(std::u8string_view) -> unicode_print<char8_t>;
unicode_print(std::u16string_view) -> unicode_print<char16_t>;
unicode_print(std::u32string_view) -> unicode_print<char32_t>;
unicode_print(std::wstring_view) -> unicode_print<wchar_t>;

/// @endcond
// ---- Exported functions ----
// ---- convert_unicode_to_ascii and related functions
// clang-format off
/** @addtogroup to_ascii
 *  @{
 */

 /*!
  * @brief Converts a Unicode string to an ASCII string.
  *
  * See @ref to_ascii for the accepted inputs and how the variants differ.
  *
  * @tparam ArgType The type of the string-like argument.
  * @param str_arg The Unicode string to convert.
  * @return The ASCII string, or the error describing why conversion failed.
  */
template <typename ArgType>
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr unicode_to_ascii_result<std::string>
    convert_unicode_to_ascii(ArgType str_arg) noexcept;
/*!
 * @brief Converts a Unicode string to ASCII, appending the result to
 * str_to_append_to_arg.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The Unicode string to convert.
 * @param str_to_append_to_arg The string to append the result to.
 * @return `std::nullopt` on success, otherwise the error describing why
 * conversion failed.
 */
template <typename ArgType>
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::optional<unicode_to_ascii_error>
    convert_unicode_to_ascii_append(
        ArgType      str_arg,
        std::string& str_to_append_to_arg
    ) noexcept;
/*!
 * @brief Converts a Unicode string to an ASCII string, without error details.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The Unicode string to convert.
 * @return The ASCII string, or `std::nullopt` if conversion failed.
 */
template <typename ArgType>
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::optional<std::string>
    convert_unicode_to_ascii_no_error(ArgType str_arg) noexcept;
/*!
 * @brief Converts a Unicode string to ASCII, appending the result to
 * str_to_append_to_arg, without error details.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The Unicode string to convert.
 * @param str_to_append_to_arg The string to append the result to.
 * @return `std::nullopt` on success. If conversion failed, the number of
 * characters appended to str_to_append_to_arg before the failure.
 */
template <typename ArgType>
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::optional<std::size_t>
    convert_unicode_to_ascii_append_no_error(
        ArgType      str_arg,
        std::string& str_to_append_to_arg
    ) noexcept;
/*!
 * @brief Converts a single Unicode character to an ASCII string.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @return A one-character ASCII string, or the error describing why
 * conversion failed.
 */
template <typename InputChar>
    requires char_type_is_unicode_c<InputChar>
constexpr unicode_to_ascii_result<std::string>
convert_unicode_to_ascii(const InputChar char_arg) noexcept;
/*!
 * @brief Converts a single Unicode character to ASCII, appending the result to
 * str_to_append_to_arg.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @param str_to_append_to_arg The string to append the result to.
 * @return `std::nullopt` on success, otherwise the error describing why
 * conversion failed.
 */
template <typename InputChar>
    requires char_type_is_unicode_c<InputChar>
constexpr std::optional<unicode_to_ascii_error>
convert_unicode_to_ascii_append(
    const InputChar char_arg,
    std::string& str_to_append_to_arg
) noexcept;
/*!
 * @brief Converts a single Unicode character to an ASCII string, without error
 * details.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @return A one-character ASCII string, or `std::nullopt` if conversion
 * failed.
 */
template <typename InputChar>
    requires char_type_is_unicode_c<InputChar>
constexpr std::optional<std::string>
convert_unicode_to_ascii_no_error(const InputChar char_arg) noexcept;
/*!
 * @brief Converts a single Unicode character to ASCII, appending the result to
 * str_to_append_to_arg, without error details.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @param str_to_append_to_arg The string to append the result to.
 * @return `std::nullopt` on success. If conversion failed, the number of
 * characters appended to str_to_append_to_arg before the failure (always 0).
 */
template <typename InputChar>
    requires char_type_is_unicode_c<InputChar>
constexpr std::optional<std::size_t>
convert_unicode_to_ascii_append_no_error(
    const InputChar char_arg,
    std::string& str_to_append_to_arg
) noexcept;
/*!
 * @brief Converts a Unicode string to an ASCII string, throwing on failure.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The Unicode string to convert.
 * @return The ASCII string.
 * @throws unicode_bridge_exception<unicode_to_ascii_error> If conversion fails.
 */
template <typename ArgType>
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::string
    convert_unicode_to_ascii_with_exception(ArgType str_arg);
/*!
 * @brief Converts a Unicode string to ASCII, appending the result to
 * str_to_append_to_arg, throwing on failure.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The Unicode string to convert.
 * @param str_to_append_to_arg The string to append the result to.
 * @throws unicode_bridge_exception<unicode_to_ascii_error> If conversion fails.
 */
template <typename ArgType>
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr void
    convert_unicode_to_ascii_append_with_exception(
        ArgType      str_arg,
        std::string& str_to_append_to_arg
    );
/*!
 * @brief Converts a single Unicode character to an ASCII string, throwing on
 * failure.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @return A one-character ASCII string.
 * @throws unicode_bridge_exception<unicode_to_ascii_error> If conversion fails.
 */
template <typename InputChar>
    requires char_type_is_unicode_c<InputChar>
constexpr std::string
convert_unicode_to_ascii_with_exception(const InputChar char_arg);
/*!
 * @brief Converts a single Unicode character to ASCII, appending the result to
 * str_to_append_to_arg, throwing on failure.
 *
 * See @ref to_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @param str_to_append_to_arg The string to append the result to.
 * @throws unicode_bridge_exception<unicode_to_ascii_error> If conversion fails.
 */
template <typename InputChar>
    requires char_type_is_unicode_c<InputChar>
constexpr void
convert_unicode_to_ascii_append_with_exception(
    const InputChar char_arg,
    std::string& str_to_append_to_arg
);

/** @} */ // end of group to_ascii
// ---- convert_ascii_to_unicode and related functions
/** @addtogroup from_ascii
 *  @{
 */

 /*!
  * @brief Converts an ASCII string to a Unicode string.
  *
  * See @ref from_ascii for the accepted inputs and how the variants differ.
  *
  * @tparam OutputChar The Unicode character type of the output string.
  * @tparam ArgType The type of the string-like argument.
  * @param str_arg The ASCII string to convert.
  * @return The Unicode string, or the error describing why conversion failed.
  */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& std::convertible_to<ArgType, std::string_view>
constexpr ascii_to_unicode_result<std::basic_string<OutputChar>>
convert_ascii_to_unicode(ArgType str_arg) noexcept;
/*!
 * @brief Converts an ASCII string to Unicode, appending the result to
 * output_arg.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The ASCII string to convert.
 * @param output_arg The string to append the result to.
 * @return `std::nullopt` on success, otherwise the error describing why
 * conversion failed.
 */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& std::convertible_to<ArgType, std::string_view>
constexpr std::optional<ascii_to_unicode_error>
convert_ascii_to_unicode_append(
    ArgType                        str_arg,
    std::basic_string<OutputChar>& output_arg
) noexcept;
/*!
 * @brief Converts an ASCII string to a Unicode string, without error details.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The ASCII string to convert.
 * @return The Unicode string, or `std::nullopt` if conversion failed.
 */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& std::convertible_to<ArgType, std::string_view>
constexpr std::optional<std::basic_string<OutputChar>>
convert_ascii_to_unicode_no_error(ArgType str_arg) noexcept;
/*!
 * @brief Converts an ASCII string to Unicode, appending the result to
 * output_arg, without error details.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The ASCII string to convert.
 * @param output_arg The string to append the result to.
 * @return `std::nullopt` on success. If conversion failed, the number of
 * characters appended to output_arg before the failure.
 */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& std::convertible_to<ArgType, std::string_view>
constexpr std::optional<std::size_t>
convert_ascii_to_unicode_append_no_error(
    ArgType                        str_arg,
    std::basic_string<OutputChar>& output_arg
) noexcept;
/*!
 * @brief Converts a single ASCII character to a Unicode string.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @param char_arg The ASCII character to convert.
 * @return A one-character Unicode string, or the error describing why
 * conversion failed.
 */
template <typename OutputChar>
    requires char_type_is_unicode_c<OutputChar>
constexpr ascii_to_unicode_result<std::basic_string<OutputChar>>
convert_ascii_to_unicode(const char char_arg) noexcept;
/*!
 * @brief Converts a single ASCII character to Unicode, appending the result to
 * output_arg.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @param char_arg The ASCII character to convert.
 * @param output_arg The string to append the result to.
 * @return `std::nullopt` on success, otherwise the error describing why
 * conversion failed.
 */
template <typename OutputChar>
    requires char_type_is_unicode_c<OutputChar>
constexpr std::optional<ascii_to_unicode_error>
convert_ascii_to_unicode_append(
    const char                     char_arg,
    std::basic_string<OutputChar>& output_arg
) noexcept;
/*!
 * @brief Converts a single ASCII character to a Unicode string, without error
 * details.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @param char_arg The ASCII character to convert.
 * @return A one-character Unicode string, or `std::nullopt` if conversion
 * failed.
 */
template <typename OutputChar>
    requires char_type_is_unicode_c<OutputChar>
constexpr std::optional<std::basic_string<OutputChar>>
convert_ascii_to_unicode_no_error(const char char_arg) noexcept;
/*!
 * @brief Converts a single ASCII character to Unicode, appending the result to
 * output_arg, without error details.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @param char_arg The ASCII character to convert.
 * @param output_arg The string to append the result to.
 * @return `std::nullopt` on success. If conversion failed, the number of
 * characters appended to output_arg before the failure (always 0).
 */
template <typename OutputChar>
    requires char_type_is_unicode_c<OutputChar>
constexpr std::optional<std::size_t>
convert_ascii_to_unicode_append_no_error(
    const char                     char_arg,
    std::basic_string<OutputChar>& output_arg
) noexcept;
/*!
 * @brief Converts an ASCII string to a Unicode string, throwing on failure.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The ASCII string to convert.
 * @return The Unicode string.
 * @throws unicode_bridge_exception<ascii_to_unicode_error> If conversion fails.
 */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& std::convertible_to<ArgType, std::string_view>
constexpr std::basic_string<OutputChar>
convert_ascii_to_unicode_with_exception(ArgType str_arg);
/*!
 * @brief Converts an ASCII string to Unicode, appending the result to
 * output_arg, throwing on failure.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The ASCII string to convert.
 * @param output_arg The string to append the result to.
 * @throws unicode_bridge_exception<ascii_to_unicode_error> If conversion fails.
 */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& std::convertible_to<ArgType, std::string_view>
constexpr void
convert_ascii_to_unicode_append_with_exception(
    ArgType                        str_arg,
    std::basic_string<OutputChar>& output_arg
);
/*!
 * @brief Converts a single ASCII character to a Unicode string, throwing on
 * failure.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @param char_arg The ASCII character to convert.
 * @return A one-character Unicode string.
 * @throws unicode_bridge_exception<ascii_to_unicode_error> If conversion fails.
 */
template <typename OutputChar>
    requires char_type_is_unicode_c<OutputChar>
constexpr std::basic_string<OutputChar>
convert_ascii_to_unicode_with_exception(const char char_arg);
/*!
 * @brief Converts a single ASCII character to Unicode, appending the result to
 * output_arg, throwing on failure.
 *
 * See @ref from_ascii for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @param char_arg The ASCII character to convert.
 * @param output_arg The string to append the result to.
 * @throws unicode_bridge_exception<ascii_to_unicode_error> If conversion fails.
 */
template <typename OutputChar>
    requires char_type_is_unicode_c<OutputChar>
constexpr void
convert_ascii_to_unicode_append_with_exception(
    const char                     char_arg,
    std::basic_string<OutputChar>& output_arg
);

/** @} */ // end of group from_ascii
// ---- unicode_conversion and related functions
/** @addtogroup conversion
 *  @{
 */

 /*!
  * @brief Converts a Unicode string to another Unicode encoding.
  *
  * See @ref conversion for the accepted inputs and how the variants differ.
  *
  * @tparam OutputChar The Unicode character type of the output string.
  * @tparam ArgType The type of the string-like argument.
  * @param str_arg The Unicode string to convert.
  * @return The converted string, or the error describing why conversion failed.
  */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr unicode_conversion_result<std::basic_string<OutputChar>>
    unicode_conversion(ArgType str_arg) noexcept;
/*!
 * @brief Converts a Unicode string to another Unicode encoding, appending the
 * result to output_arg.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The Unicode string to convert.
 * @param output_arg The string to append the result to.
 * @return `std::nullopt` on success, otherwise the error describing why
 * conversion failed.
 */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::optional<unicode_conversion_error>
    unicode_conversion_append(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept;
/*!
 * @brief Converts a Unicode string to another Unicode encoding, without error
 * details.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The Unicode string to convert.
 * @return The converted string, or `std::nullopt` if conversion failed.
 */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::optional<std::basic_string<OutputChar>>
    unicode_conversion_no_error(ArgType str_arg) noexcept;
/*!
 * @brief Converts a Unicode string to another Unicode encoding, appending the
 * result to output_arg, without error details.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The Unicode string to convert.
 * @param output_arg The string to append the result to.
 * @return `std::nullopt` on success. If conversion failed, the number of code
 * units appended to output_arg before the failure.
 */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::optional<std::size_t>
    unicode_conversion_append_no_error(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept;
/*!
 * @brief Converts a single Unicode character to a string in another Unicode
 * encoding.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @return The converted string, or the error describing why conversion failed.
 */
template <typename OutputChar, typename InputChar>
    requires char_type_is_unicode_c<OutputChar>&& char_type_is_unicode_c<InputChar>
constexpr unicode_conversion_result<std::basic_string<OutputChar>>
unicode_conversion(const InputChar char_arg) noexcept;
/*!
 * @brief Converts a single Unicode character to another Unicode encoding,
 * appending the result to output_arg.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @param output_arg The string to append the result to.
 * @return `std::nullopt` on success, otherwise the error describing why
 * conversion failed.
 */
template <typename OutputChar, typename InputChar>
    requires char_type_is_unicode_c<OutputChar>&& char_type_is_unicode_c<InputChar>
constexpr std::optional<unicode_conversion_error>
unicode_conversion_append(
    const InputChar                char_arg,
    std::basic_string<OutputChar>& output_arg
) noexcept;
/*!
 * @brief Converts a single Unicode character to a string in another Unicode
 * encoding, without error details.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @return The converted string, or `std::nullopt` if conversion failed.
 */
template <typename OutputChar, typename InputChar>
    requires char_type_is_unicode_c<OutputChar>&& char_type_is_unicode_c<InputChar>
constexpr std::optional<std::basic_string<OutputChar>>
unicode_conversion_no_error(const InputChar char_arg) noexcept;
/*!
 * @brief Converts a single Unicode character to another Unicode encoding,
 * appending the result to output_arg, without error details.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @param output_arg The string to append the result to.
 * @return `std::nullopt` on success. If conversion failed, the number of code
 * units appended to output_arg before the failure (always 0).
 */
template <typename OutputChar, typename InputChar>
    requires char_type_is_unicode_c<OutputChar>&& char_type_is_unicode_c<InputChar>
constexpr std::optional<std::size_t>
unicode_conversion_append_no_error(
    const InputChar                char_arg,
    std::basic_string<OutputChar>& output_arg
) noexcept;
/*!
 * @brief Converts a Unicode string to another Unicode encoding, throwing on
 * failure.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The Unicode string to convert.
 * @return The converted string.
 * @throws unicode_bridge_exception<unicode_conversion_error> If conversion
 * fails.
 */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::basic_string<OutputChar>
    unicode_conversion_with_exception(ArgType str_arg);
/*!
 * @brief Converts a Unicode string to another Unicode encoding, appending the
 * result to output_arg, throwing on failure.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The Unicode string to convert.
 * @param output_arg The string to append the result to.
 * @throws unicode_bridge_exception<unicode_conversion_error> If conversion
 * fails.
 */
template <typename OutputChar, typename ArgType>
    requires char_type_is_unicode_c<OutputChar>
&& char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr void
    unicode_conversion_append_with_exception(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    );
/*!
 * @brief Converts a single Unicode character to a string in another Unicode
 * encoding, throwing on failure.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @return The converted string.
 * @throws unicode_bridge_exception<unicode_conversion_error> If conversion
 * fails.
 */
template <typename OutputChar, typename InputChar>
    requires char_type_is_unicode_c<OutputChar>&& char_type_is_unicode_c<InputChar>
constexpr std::basic_string<OutputChar>
unicode_conversion_with_exception(const InputChar char_arg);
/*!
 * @brief Converts a single Unicode character to another Unicode encoding,
 * appending the result to output_arg, throwing on failure.
 *
 * See @ref conversion for the accepted inputs and how the variants differ.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The Unicode character to convert.
 * @param output_arg The string to append the result to.
 * @throws unicode_bridge_exception<unicode_conversion_error> If conversion
 * fails.
 */
template <typename OutputChar, typename InputChar>
    requires char_type_is_unicode_c<OutputChar>&& char_type_is_unicode_c<InputChar>
constexpr void
unicode_conversion_append_with_exception(
    const InputChar                char_arg,
    std::basic_string<OutputChar>& output_arg
);

/** @} */ // end of group conversion
/** @addtogroup validation
 *  @{
 */

 /*!
  * @brief Checks whether a string is valid Unicode.
  *
  * See @ref validation for what counts as valid.
  *
  * @tparam ArgType The type of the string-like argument.
  * @param str_arg The string to check.
  * @return `true` if str_arg is valid Unicode, `false` otherwise.
  */
template <typename ArgType>
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr bool
    is_valid_unicode(ArgType str_arg) noexcept;
// TODO: Consider name change to valid_unicode_prefix_length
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
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::size_t
    validate_unicode(ArgType str_arg) noexcept;
/*!
 * @brief Checks whether a single character is valid Unicode on its own.
 *
 * See @ref validation for what counts as valid.
 *
 * @tparam InputChar The Unicode character type of the input.
 * @param char_arg The character to check.
 * @return `true` if char_arg is a complete, valid code point on its own,
 * `false` otherwise.
 */
template <typename InputChar>
    requires char_type_is_unicode_c<InputChar>
constexpr bool
is_valid_unicode(const InputChar char_arg) noexcept;
/*!
 * @brief Checks whether every character in a string is ASCII.
 *
 * See @ref validation for what counts as valid.
 *
 * @tparam ArgType The type of the string-like argument. Its character type can
 * be any character type, including `char` and `wchar_t`.
 * @param str_arg The string to check.
 * @return `true` if every character in str_arg is ASCII, `false` otherwise.
 */
template <typename ArgType>
    requires is_char_type_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr bool
    is_valid_ascii(ArgType str_arg) noexcept;
/*!
 * @brief Checks whether a single character is ASCII.
 *
 * See @ref validation for what counts as valid.
 *
 * @tparam InputChar The character type of the input. Can be any character
 * type, including `char` and `wchar_t`.
 * @param char_arg The character to check.
 * @return `true` if char_arg is ASCII, `false` otherwise.
 */
template <typename InputChar>
    requires is_char_type_c<InputChar>
constexpr bool
is_valid_ascii(const InputChar char_arg) noexcept;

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
    requires char_type_is_unicode_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::size_t
    count_chars(ArgType str_arg) noexcept;

/** @} */ // end of group utilities
// ---- next_char32 and related functions ----

/** @addtogroup next_char32
 *  @{
 */
// TODO: Needs std::forward_iterator<ItteratorType> on concept.
 /*!
  * @brief Decodes the code point starting at iterator_arg.
  *
  * See @ref next_char32 for how decoding works and how the variants differ.
  *
  * @tparam ItteratorType The iterator type. Its value type must be a Unicode
  * character type.
  * @param iterator_arg The position to decode from.
  * @param itt_end_arg The end of the range.
  * @return The code point and the number of code units it took, or the error
  * describing why decoding failed.
  */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr next_char32_result<std::pair<char32_t, std::size_t>>
next_char32(
    const ItteratorType iterator_arg,
    const ItteratorType itt_end_arg
) noexcept;
/*!
 * @brief Decodes the code point starting at iterator_arg, without error
 * details.
 *
 * See @ref next_char32 for how decoding works and how the variants differ.
 *
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position to decode from.
 * @param itt_end_arg The end of the range.
 * @return The code point and the number of code units it took, or
 * `std::nullopt` if decoding failed.
 */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::optional<std::pair<char32_t, std::size_t>>
next_char32_no_error(
    const ItteratorType iterator_arg,
    const ItteratorType itt_end_arg
) noexcept;
/*!
 * @brief Decodes the code point starting at iterator_arg and advances
 * iterator_arg past it.
 *
 * See @ref next_char32 for how decoding works and how the variants differ.
 *
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position to decode from. Advanced past the code point
 * on success; unchanged on failure.
 * @param itt_end_arg The end of the range.
 * @return The code point, or the error describing why decoding failed.
 */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr next_char32_result<char32_t>
next_char32_and_increment_iterator(
    ItteratorType& iterator_arg,
    const ItteratorType itt_end_arg
) noexcept;
/*!
 * @brief Decodes the code point starting at iterator_arg and advances
 * iterator_arg past it, without error details.
 *
 * See @ref next_char32 for how decoding works and how the variants differ.
 *
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position to decode from. Advanced past the code point
 * on success; unchanged on failure.
 * @param itt_end_arg The end of the range.
 * @return The code point, or `std::nullopt` if decoding failed.
 */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::optional<char32_t>
next_char32_and_increment_iterator_no_error(
    ItteratorType& iterator_arg,
    const ItteratorType itt_end_arg
) noexcept;
/*!
 * @brief Decodes the code point starting at iterator_arg, throwing on failure.
 *
 * See @ref next_char32 for how decoding works and how the variants differ.
 *
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position to decode from.
 * @param itt_end_arg The end of the range.
 * @return The code point and the number of code units it took.
 * @throws unicode_bridge_exception<next_char32_error> If decoding fails.
 */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::pair<char32_t, std::size_t>
next_char32_with_exception(
    const ItteratorType iterator_arg,
    const ItteratorType itt_end_arg
);
/*!
 * @brief Decodes the code point starting at iterator_arg and advances
 * iterator_arg past it, throwing on failure.
 *
 * See @ref next_char32 for how decoding works and how the variants differ.
 *
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position to decode from. Advanced past the code point
 * on success; unchanged on failure.
 * @param itt_end_arg The end of the range.
 * @return The code point.
 * @throws unicode_bridge_exception<next_char32_error> If decoding fails.
 */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr char32_t
next_char32_and_increment_iterator_with_exception(
    ItteratorType& iterator_arg,
    const ItteratorType itt_end_arg
);

/** @} */ // end of group next_char32
// ---- prev_char32 and related functions ----
/** @addtogroup prev_char32
 *  @{
 */

 /*!
  * @brief Decodes the code point ending just before iterator_arg.
  *
  * See @ref prev_char32 for how decoding works and how the variants differ.
  *
  * @tparam ItteratorType The iterator type. Its value type must be a Unicode
  * character type.
  * @param iterator_arg The position just past the code point to decode.
  * @param itt_start_arg The start of the range.
  * @return The code point and the number of code units it took, or the error
  * describing why decoding failed.
  */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr prev_char32_result<std::pair<char32_t, std::size_t>>
prev_char32(
    const ItteratorType iterator_arg,
    const ItteratorType itt_start_arg
) noexcept;
/*!
 * @brief Decodes the code point ending just before iterator_arg, without error
 * details.
 *
 * See @ref prev_char32 for how decoding works and how the variants differ.
 *
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position just past the code point to decode.
 * @param itt_start_arg The start of the range.
 * @return The code point and the number of code units it took, or
 * `std::nullopt` if decoding failed.
 */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::optional<std::pair<char32_t, std::size_t>>
prev_char32_no_error(
    const ItteratorType iterator_arg,
    const ItteratorType itt_start_arg
) noexcept;
/*!
 * @brief Decodes the code point ending just before iterator_arg and moves
 * iterator_arg back to its start.
 *
 * See @ref prev_char32 for how decoding works and how the variants differ.
 *
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position just past the code point to decode. Moved
 * back to the code point's first code unit on success; unchanged on failure.
 * @param itt_start_arg The start of the range.
 * @return The code point, or the error describing why decoding failed.
 */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr prev_char32_result<char32_t>
prev_char32_and_decrement_iterator(
    ItteratorType& iterator_arg,
    const ItteratorType itt_start_arg
) noexcept;
/*!
 * @brief Decodes the code point ending just before iterator_arg and moves
 * iterator_arg back to its start, without error details.
 *
 * See @ref prev_char32 for how decoding works and how the variants differ.
 *
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position just past the code point to decode. Moved
 * back to the code point's first code unit on success; unchanged on failure.
 * @param itt_start_arg The start of the range.
 * @return The code point, or `std::nullopt` if decoding failed.
 */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::optional<char32_t>
prev_char32_and_decrement_iterator_no_error(
    ItteratorType& iterator_arg,
    const ItteratorType itt_start_arg
) noexcept;
/*!
 * @brief Decodes the code point ending just before iterator_arg, throwing on
 * failure.
 *
 * See @ref prev_char32 for how decoding works and how the variants differ.
 *
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position just past the code point to decode.
 * @param itt_start_arg The start of the range.
 * @return The code point and the number of code units it took.
 * @throws unicode_bridge_exception<prev_char32_error> If decoding fails.
 */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::pair<char32_t, std::size_t>
prev_char32_with_exception(
    const ItteratorType iterator_arg,
    const ItteratorType itt_start_arg
);
/*!
 * @brief Decodes the code point ending just before iterator_arg and moves
 * iterator_arg back to its start, throwing on failure.
 *
 * See @ref prev_char32 for how decoding works and how the variants differ.
 *
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position just past the code point to decode. Moved
 * back to the code point's first code unit on success; unchanged on failure.
 * @param itt_start_arg The start of the range.
 * @return The code point.
 * @throws unicode_bridge_exception<prev_char32_error> If decoding fails.
 */
template <typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
constexpr char32_t
prev_char32_and_decrement_iterator_with_exception(
    ItteratorType& iterator_arg,
    const ItteratorType itt_start_arg
);

/** @} */ // end of group prev_char32
// ---- to_formatted_unicode_string and related functions ----
/** @addtogroup formatting
 *  @{
 */

 /*!
  * @brief Converts a string to a printable form, escaping control and
  * hard-to-see characters.
  *
  * See @ref formatting for exactly which characters are escaped and how.
  *
  * @tparam OutputChar The character type of the output string. Can be any
  * character type.
  * @tparam ArgType The type of the string-like argument. Its character type can
  * be any character type.
  * @param str_arg The string to format.
  * @return The formatted string.
  */
template <typename OutputChar, typename ArgType>
    requires is_char_type_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    && is_char_type_c<OutputChar>
    constexpr std::basic_string<OutputChar>
    to_formatted_unicode_string(ArgType str_arg) noexcept;
/*!
 * @brief Converts a single character to a printable form, escaping it if it is
 * a control or hard-to-see character.
 *
 * See @ref formatting for exactly which characters are escaped and how.
 *
 * @tparam OutputChar The character type of the output string. Can be any
 * character type.
 * @tparam InputChar The character type of the input. Can be any character
 * type.
 * @param char_arg The character to format.
 * @return The formatted string.
 */
template <typename OutputChar, typename InputChar>
    requires is_char_type_c<OutputChar>&& is_char_type_c<InputChar>
constexpr std::basic_string<OutputChar>
to_formatted_unicode_string(const InputChar char_arg) noexcept;

/** @} */ // end of group formatting
/** @addtogroup formatting
 *  @{
 */

 /*!
  * @brief Parses a formatted string, replacing its escape sequences with the
  * characters they describe, without error details.
  *
  * See @ref formatting for the escape sequences recognised and when parsing
  * fails.
  *
  * @warning `char` input is accepted by the constraints but does not compile.
  *
  * @tparam OutputChar The character type of the output string.
  * @tparam ArgType The type of the string-like argument.
  * @param str_arg The formatted string to parse.
  * @return The parsed string, or `std::nullopt` if parsing failed.
  */
template <typename OutputChar, typename ArgType>
    requires is_char_type_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    && is_char_type_c<OutputChar>
    constexpr std::optional<std::basic_string<OutputChar>>
    from_formatted_unicode_string_no_error(ArgType str_arg) noexcept;
/*!
 * @brief Parses a formatted string, replacing its escape sequences with the
 * characters they describe.
 *
 * See @ref formatting for the escape sequences recognised and when parsing
 * fails.
 *
 * @warning `char` input is accepted by the constraints but does not compile.
 *
 * @tparam OutputChar The character type of the output string.
 * @tparam ArgType The type of the string-like argument.
 * @param str_arg The formatted string to parse.
 * @return The parsed string, or the error describing why parsing failed.
 */
template <typename OutputChar, typename ArgType>
    requires is_char_type_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    && is_char_type_c<OutputChar>
    constexpr std::
    expected<std::basic_string<OutputChar>, from_formatted_string_error>
    from_formatted_unicode_string(ArgType str_arg) noexcept;
/*!
 * @brief Parses a single formatted character.
 *
 * See @ref formatting for the escape sequences recognised and when parsing
 * fails.
 *
 * @warning `char` input is accepted by the constraints but does not compile.
 *
 * @tparam OutputChar The character type of the output string.
 * @tparam InputChar The character type of the input.
 * @param char_arg The character to parse.
 * @return The parsed string, or the error describing why parsing failed.
 */
template <typename OutputChar, typename InputChar>
    requires is_char_type_c<OutputChar>&& is_char_type_c<InputChar>
constexpr std::
expected<std::basic_string<OutputChar>, from_formatted_string_error>
from_formatted_unicode_string(const InputChar char_arg) noexcept;
/*!
 * @brief Parses a single formatted character, without error details.
 *
 * See @ref formatting for the escape sequences recognised and when parsing
 * fails.
 *
 * @warning `char` input is accepted by the constraints but does not compile.
 *
 * @tparam OutputChar The character type of the output string.
 * @tparam InputChar The character type of the input.
 * @param char_arg The character to parse.
 * @return The parsed string, or `std::nullopt` if parsing failed.
 */
template <typename OutputChar, typename InputChar>
    requires is_char_type_c<OutputChar>&& is_char_type_c<InputChar>
constexpr std::optional<std::basic_string<OutputChar>>
from_formatted_unicode_string_no_error(const InputChar char_arg) noexcept;

/** @} */ // end of group formatting
/** @addtogroup formatting
 *  @{
 */

 /*!
  * @brief Parses the next plain character or escape sequence from a range of a
  * formatted string.
  *
  * See @ref formatting for the escape sequences recognised and when parsing
  * fails.
  *
  * @tparam OutputChar The character type of the output string.
  * @tparam ItteratorType The iterator type. Its value type must be a Unicode
  * character type.
  * @param iterator_arg The position to parse from.
  * @param itt_end_arg The end of the range.
  * @return The parsed output and an iterator just past the input consumed, or
  * the error describing why parsing failed.
  */
template <typename OutputChar, typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
&& is_char_type_c<OutputChar>
constexpr std::expected<
    std::pair<std::basic_string<OutputChar>, ItteratorType>,
    from_formatted_string_error>
    next_formatted_unicode_char(
        const ItteratorType iterator_arg,
        const ItteratorType itt_end_arg
    ) noexcept;
/*!
 * @brief Parses the next plain character or escape sequence from a range of a
 * formatted string, without error details.
 *
 * See @ref formatting for the escape sequences recognised and when parsing
 * fails.
 *
 * @tparam OutputChar The character type of the output string.
 * @tparam ItteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position to parse from.
 * @param itt_end_arg The end of the range.
 * @return The parsed output and an iterator just past the input consumed, or
 * `std::nullopt` if parsing failed.
 */
template <typename OutputChar, typename ItteratorType>
    requires char_type_is_unicode_c<
        typename std::iterator_traits<ItteratorType>::value_type>
&& is_char_type_c<OutputChar>
constexpr std::optional<std::pair<std::basic_string<OutputChar>, ItteratorType>>
next_formatted_unicode_char_no_error(
    const ItteratorType iterator_arg,
    const ItteratorType itt_end_arg
) noexcept;
/** @} */ // end of group formatting
// TODO: Rename ascii_cast/unchecked_ascii_cast instead?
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
    requires is_char_type_c<OutputChar>&& is_char_type_c<InputChar>
constexpr OutputChar
cast_ascii(const InputChar char_arg) noexcept;
/*!
 * @brief Appends an ASCII character to a string of another character type,
 * without checking it.
 *
 * See @ref utilities for when to use the unchecked casts.
 *
 * @pre char_arg is ASCII. If not, the value appended is just `static_cast` of
 * its value.
 *
 * @tparam OutputChar The character type of str_arg.
 * @tparam InputChar The character type of the input.
 * @param str_arg The string to append to.
 * @param char_arg The character to append.
 */
template <typename OutputChar, typename InputChar>
    requires is_char_type_c<OutputChar>&& is_char_type_c<InputChar>
constexpr void
append_ascii(
    std::basic_string<OutputChar>& str_arg,
    const InputChar                char_arg
);
/*!
 * @brief Appends an ASCII string to a string of another character type,
 * without checking it.
 *
 * See @ref utilities for when to use the unchecked casts.
 *
 * @pre str_arg is ASCII. If not, each code unit is just `static_cast` to
 * OutputChar.
 *
 * @tparam OutputChar The character type of output_arg.
 * @tparam ArgType The type of the string-like argument. Its character type can
 * be any character type.
 * @param output_arg The string to append to.
 * @param str_arg The string to append.
 */
template <typename OutputChar, typename ArgType>
    requires is_char_type_c<OutputChar>&& is_char_type_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr void
    append_ascii(std::basic_string<OutputChar>& output_arg, ArgType str_arg);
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
    requires is_char_type_c<OutputChar>&& is_char_type_c<char_type_of_t<ArgType>>
&& std::convertible_to<
    ArgType,
    std::basic_string_view<char_type_of_t<ArgType>>>
    constexpr std::basic_string<OutputChar>
    cast_ascii(ArgType str_arg);

/** @} */ // end of group utilities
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
constexpr bool
is_whitespace(const CharT char_arg) noexcept;

/*!
 * @brief Describes a window into a string: a "focus", plus some context on
 * either side of it.
 *
 * Used to show where something is in a long string, such as the position of
 * an error, without printing the whole string. The window has three parts:
 * the left context, the focus, and the right context. All positions and sizes
 * are in code units, as indices into the original string.
 *
 * Create one with make_focused_string_info(), and get the window as a
 * `std::basic_string_view` with make_focused_string().
 *
 * Example:
 * @code
 * std::u8string_view str = u8"The quick brown fox";
 * // Focus on the 'b' at index 10 (1 code unit), with up to 4 characters
 * // either side.
 * auto info = make_focused_string_info(str, 10, 1, 4, 4);
 * // info.left_begin_str == 6,    info.left_str_size == 4    ("ick ")
 * // info.central_begin_str == 10, info.central_str_size == 1 ("b")
 * // info.right_begin_str == 11,   info.right_str_size == 4   ("rown")
 * auto [more_on_left, more_on_right, window] = info.make_focused_string(str);
 * // more_on_left == true, more_on_right == true, window == u8"ick brown"
 * // So it could be shown to the user as "...ick brown...".
 * @endcode
 */
struct focused_string_info
{
    //! `true` if the original string has more characters before the left
    //! context; `false` if the left context starts at the start of the string.
    bool left_had_more_input;
    //! Index of the first code unit of the left context.
    std::size_t left_begin_str;
    //! Size of the left context, in code units.
    std::size_t left_str_size;
    //! Index of the first code unit of the focus.
    std::size_t central_begin_str;
    //! Size of the focus, in code units.
    std::size_t central_str_size;
    //! Index of the first code unit of the right context.
    std::size_t right_begin_str;
    //! Size of the right context, in code units.
    std::size_t right_str_size;
    //! `true` if the original string has more characters after the right
    //! context; `false` if the right context ends at the end of the string.
    bool right_had_more_input;
    /*!
     * @brief Gets the window this object describes, as a view into str_arg.
     *
     * @pre str_arg is the string this object was made from.
     *
     * @tparam Char The character type of str_arg.
     * @param str_arg The string this object was made from.
     * @return A tuple of left_had_more_input, right_had_more_input, and a view
     * of the left context, focus and right context together.
     */
    template <typename Char>
    constexpr std::tuple<bool, bool, std::basic_string_view<Char>>
        make_focused_string(const std::basic_string_view<Char> str_arg);
};

/*!
 * @brief Works out a window into a string around a given position.
 *
 * The left and right contexts are limited by number of characters, not code
 * units. For Unicode strings a character is a code point, so a context may be
 * several code units per character; anything that cannot be decoded counts as
 * one character per code unit. For `char` strings a character is one code
 * unit. The contexts stop early at the start or end of the string.
 *
 * See focused_string_info for an example.
 *
 * @tparam T The character type of the string.
 * @param string_view_arg The string to make the window into.
 * @param idx_to_focus_on_arg Index of the first code unit of the focus. If it
 * is past the end of the string, the end of the string is used.
 * @param focus_size_arg The size of the focus, in code units. It is cut short
 * if it would run past the end of the string.
 * @param maximum_left_chars_arg The most characters to include before the
 * focus.
 * @param maximum_right_chars_arg The most characters to include after the
 * focus.
 * @return The positions and sizes of the left context, focus and right
 * context.
 */
template <typename T>
[[nodiscard]]
constexpr focused_string_info
make_focused_string_info(
    const std::basic_string_view<T> string_view_arg,
    const std::size_t               idx_to_focus_on_arg,
    const std::size_t               focus_size_arg,
    const std::size_t               maximum_left_chars_arg = 8,
    const std::size_t               maximum_right_chars_arg = 8
) noexcept;

/*!
 * @brief Reinterprets a pointer to characters as a pointer to another
 * character type with the same underlying type.
 *
 * For example, `const char8_t*` to `const char*`, or `const char16_t*` to a
 * `const wchar_t*` where `wchar_t` is 16 bits. This is a `reinterpret_cast`:
 * no characters are copied or converted.
 *
 * @warning Because it uses `reinterpret_cast`, it cannot be used in a constant
 * expression, despite being `constexpr`. Reading through the result is only
 * well-defined when To is `char` (or `unsigned char`), which may alias any
 * type. Reading through it as any other type, for example `const char8_t*`
 * from a `const char*`, breaks the strict aliasing rule. It usually works in
 * practice, but is undefined behaviour.
 *
 * @tparam To The character type to cast to.
 * @tparam FromChar The character type of the input.
 * @param ptr_arg The pointer to cast.
 * @return ptr_arg, as a `const To*`.
 */
template <typename To, typename FromChar>
    requires is_char_type_c<To>&& is_char_type_c<FromChar>
&& char_convertible_to_c<FromChar, To>
constexpr const To*
cast_char_ptr(const FromChar* ptr_arg) noexcept;
/*!
 * @brief Views a string as a string of another character type with the same
 * underlying type, without copying it.
 *
 * For example, a `std::u8string` viewed as a `std::string_view`. The view
 * refers to the same characters as str_arg, using cast_char_ptr().
 *
 * @warning The same limits as cast_char_ptr() apply: it cannot be used in a
 * constant expression, and reading through the view is only well-defined
 * when To is `char`. The view does not own the characters, so str_arg must
 * outlive it.
 *
 * @tparam To The character type of the view.
 * @tparam StringLike The type of the string-like argument.
 * @param str_arg The string to view.
 * @return A view of str_arg's characters as To.
 */
template <typename To, typename StringLike>
    requires is_char_type_c<To>&& is_char_type_c<char_type_of_t<StringLike>>
&& char_convertible_to_c<char_type_of_t<StringLike>, To>
&& std::convertible_to<
    StringLike,
    std::basic_string_view<char_type_of_t<StringLike>>>
    constexpr std::basic_string_view<To>
    cast_string_view(const StringLike& str_arg) noexcept;

/** @} */ // end of group utilities

UNICODE_BRIDGE_INTERNAL_NS_BEGIN
// ---- Internal namespace definitions
// ---- Concepts and related definitions
/*!
 * constexpr expression used for a false parameter; used for static asserts.
 */
template <typename>
constexpr bool dependent_false = false; // workaround before CWG2518/P2593R1

// ---- Internal error factory definitions
/*!
 * @brief Type used to create basic_unicode_error errors. Used instead of
 * having basic_unicode_error have a public constructor, as it is easy to
 * make mistakes initailising variables.
 */
struct basic_unicode_error_factory
{
public:
    /*!
     * @brief Constructor representing a UTF-8 overlong encoding.
     * @param u8_code_points_arg The UTF-8 characters in question.
     * @param code_points_encountered_arg The number of pertinant UTF-8
     * characters in u8_code_points_arg.
     * @param char32_character_arg The Unicode character the characters in
     * u8_code_points_arg represents.
     * @return basic_unicode_error representation of the error.
     */
  //  static constexpr basic_unicode_error
   //     overlong_encoding(
   //         const std::array<char8_t, 4>& u8_code_points_arg,
    //        const std::uint8_t            code_points_encountered_arg,
    //        const char32_t                char32_character_arg
    //    ) noexcept;
    /*!
     * @brief Constructor representing a set of UTF-8 bytes converted to a
     * Unicode scalar value that is invalid..
     * @param u8_code_points_arg The UTF-8 characters in question.
     * @param code_points_encountered_arg The number of pertinant UTF-8
     * characters in u8_code_points_arg.
     * @param char32_character_arg The Unicode character the characters in
     * u8_code_points_arg represents.
     * @return basic_unicode_error representation of the error.
     */
    static constexpr basic_unicode_error
        invalid_utf32_code_point_after_utf8_conversion(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const std::uint8_t            code_points_encountered_arg,
            const char32_t                char32_character_arg
        ) noexcept;
    /*!
     * @brief Constructor representing a UTF-32 code point that is invalid.
     * @param char32_character_arg The Unicode character in question.
     * @param is_wchar_arg Whether the original encoding was a wchar_t or
     * not.
     * @return basic_unicode_error representation of the error.
     */
    static constexpr basic_unicode_error
        invalid_utf32_code_point(
            const char32_t char32_character_arg,
            const bool     is_wchar_arg
        ) noexcept;
};

struct forward_scan_unicode_error_factory
{
    static constexpr forward_scan_unicode_error
        invalid_leading_byte(const char8_t code_points_arg) noexcept;

    static constexpr forward_scan_unicode_error
        truncated_sequence(
            const std::array<char8_t, 4>& code_points_arg,
            const forward_scan_unicode_error::truncated_sequence_sub_error
                truncated_sequence_error_enum_arg
        ) noexcept;

    static constexpr forward_scan_unicode_error
        invalid_continuation_byte(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const forward_scan_unicode_error::
                invalid_continuation_byte_sub_error sub_error_enum_arg
        ) noexcept;

    static constexpr forward_scan_unicode_error
        overlong_encoding(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const std::uint8_t            code_points_encountered_arg,
            const char32_t                char32_character_arg
        ) noexcept;

    static constexpr forward_scan_unicode_error
        invalid_utf32_code_point_after_utf8_conversion(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const std::uint8_t            code_points_encountered_arg,
            const char32_t                char32_character_arg
        ) noexcept;

    static constexpr forward_scan_unicode_error
        high_surrogate_then_end_of_stream(
            const char16_t char16_character_arg,
            const bool     is_wchar_arg
        ) noexcept;

    static constexpr forward_scan_unicode_error
        high_surrogate_not_followed_by_low_surrogate(
            const char16_t char16_first_char_arg,
            const char16_t char16_second_char_arg,
            const bool     is_wchar_arg
        ) noexcept;

    static constexpr forward_scan_unicode_error
        unexpected_low_surrogate(
            const char16_t char16_character_arg,
            const bool     is_wchar_arg
        ) noexcept;
    static constexpr forward_scan_unicode_error
        invalid_utf32_code_point(
            const char32_t char32_character_arg,
            const bool     is_wchar_arg
        ) noexcept;
};

struct unicode_to_ascii_error_factory
{
    static constexpr unicode_to_ascii_error
        non_ascii_character_found_from_utf8(
            const char32_t                character_arg,
            const std::array<char8_t, 4>& utf8_chars_arg,
            const std::size_t             index_arg,
            const std::uint8_t            length_of_chars_arg,
            const std::size_t             partial_output_size_arg
        ) noexcept;
    static constexpr unicode_to_ascii_error
        non_ascii_character_found_from_utf16(
            const char32_t                 character_arg,
            const std::array<char16_t, 2>& utf16_chars_arg,
            const std::size_t              index_arg,
            const std::uint8_t             length_of_chars_arg,
            const bool                     is_wchar_arg,
            const std::size_t              partial_output_size_arg
        ) noexcept;
    static constexpr unicode_to_ascii_error
        non_ascii_character_found_from_utf32(
            const char32_t    character_arg,
            const std::size_t index_arg,
            const bool        is_wchar_arg,
            const std::size_t partial_output_size_arg
        ) noexcept;
    static constexpr unicode_to_ascii_error
        invalid_unicode_character(
            const std::size_t                 index_arg,
            const forward_scan_unicode_error& unicode_error_arg,
            const std::size_t                 partial_output_size_arg
        ) noexcept;
};

struct next_char32_error_factory
{
    static constexpr next_char32_error
        mk_forward_error(const forward_scan_unicode_error& error_arg) noexcept;

    static constexpr next_char32_error
        iterator_exhausted() noexcept;
};

struct from_formatted_string_error_factory
{
    static constexpr from_formatted_string_error
        invalid_unicode_char(
            const std::size_t                 current_pos_arg,
            const forward_scan_unicode_error& forward_scan_error_arg,
            const character_type_enum         character_output_type_arg
        ) noexcept;
    static constexpr from_formatted_string_error
        ascii_out_of_range(
            const std::size_t         current_pos_arg,
            const char32_t            next_char32_arg,
            const character_type_enum character_type_arg
        ) noexcept;
    static constexpr from_formatted_string_error
        escape_char_then_unable_to_extract_unicode(
            const std::size_t                 current_pos_arg,
            const forward_scan_unicode_error& forward_scan_error_arg,
            const character_type_enum         character_output_type_arg
        ) noexcept;
    static constexpr from_formatted_string_error
        escape_char_then_end_of_input(
            const std::size_t         current_pos_arg,
            const character_type_enum character_input_type_arg,
            const character_type_enum character_output_type_arg
        ) noexcept;
    static constexpr from_formatted_string_error
        unrecognised_escape_char(
            const std::size_t         current_pos_arg,
            const char32_t            next_char32_arg,
            const character_type_enum character_input_type_arg,
            const character_type_enum character_output_type_arg
        ) noexcept;
    static constexpr from_formatted_string_error
        reading_hex_unable_to_extract_unicode(
            const std::size_t                 current_pos_arg,
            const forward_scan_unicode_error& forward_scan_error_arg,
            const std::string_view            hex_digits_arg,
            const std::size_t                 idx_arg,
            const std::size_t                 n_chars_to_read_arg,
            const character_type_enum         character_output_type_arg
        ) noexcept;
    static constexpr from_formatted_string_error
        reading_hex_end_of_input_found(
            const std::size_t         current_pos_arg,
            const std::size_t         idx_arg,
            const std::size_t         n_chars_to_read_arg,
            const std::string_view    hex_digits_arg,
            const character_type_enum character_input_type_arg,
            const character_type_enum character_output_type_arg
        ) noexcept;
    static constexpr from_formatted_string_error
        invalid_hex_digit(
            const std::size_t         current_pos_arg,
            const char32_t            chars_to_read_arg,
            const std::size_t         idx_arg,
            const std::size_t         n_chars_to_read_arg,
            const std::string_view    hex_digits_arg,
            const character_type_enum character_input_type_arg,
            const character_type_enum character_output_type_arg
        ) noexcept;
    static constexpr from_formatted_string_error
        invalid_unicode_after_conversion(
            const std::size_t         current_pos_arg,
            const std::size_t         n_digits_read,
            const char32_t            encoded_char_arg,
            const std::string_view    hex_digits_arg,
            const character_type_enum character_input_type_arg,
            const character_type_enum character_output_type_arg
        ) noexcept;
    static constexpr from_formatted_string_error
        end_of_input(
            const character_type_enum input_type_arg,
            const character_type_enum output_type_arg
        ) noexcept;
};

struct prev_char32_error_factory
{
    static constexpr prev_char32_error
        iterator_exhausted() noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::iterator_end,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                U'\0',
                0,
                {u'\0', u'\0'},
                character_type_enum::ascii
            )
        );
    }

    static constexpr prev_char32_error
        invalid_utf32_code_point_after_utf8_conversion(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const std::uint8_t            code_points_encountered_arg,
            const char32_t                char32_character_arg
        ) noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::base_unicode_error,
            basic_unicode_error_factory::
                invalid_utf32_code_point_after_utf8_conversion(
                    u8_code_points_arg,
                    code_points_encountered_arg,
                    char32_character_arg
                )
        );
    }

    static constexpr prev_char32_error
        overlong_encoding(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const std::uint8_t            code_points_encountered_arg,
            const char32_t                char32_character_arg
        ) noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::base_unicode_error,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::overlong_encoding,
                u8_code_points_arg,
                char32_character_arg,
                code_points_encountered_arg,
                { u'\0', u'\0' },
                character_type_enum::utf8
            )
        );
    }

    static constexpr prev_char32_error
        low_surrogate_then_start_of_stream(
            char16_t   last_element_arg,
            const bool is_whcar_arg
        ) noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::
                low_surrogate_then_start_of_stream,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                U'\0',
                0,
                {last_element_arg, u'\0'},
                is_whcar_arg ? character_type_enum::utf16_wchar
                             : character_type_enum::utf16
            )
        );
    }

    static constexpr prev_char32_error
        low_surrogate_not_preceded_by_high_surrogate(
            char16_t   first_element_arg,
            char16_t   last_element_arg,
            const bool is_whcar_arg
        ) noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::
                low_surrogate_not_preceded_by_high_surrogate,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                U'\0',
                0,
                {first_element_arg, last_element_arg},
                is_whcar_arg ? character_type_enum::utf16_wchar
                             : character_type_enum::utf16
            )
        );
    }

    static constexpr prev_char32_error
        unexpected_high_surrogate(
            char16_t   last_element_arg,
            const bool is_whcar_arg
        ) noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::
                unexpected_high_surrogate,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                U'\0',
                0,
                {last_element_arg, u'\0'},
                is_whcar_arg ? character_type_enum::utf16_wchar
                             : character_type_enum::utf16
            )
        );
    }

    static constexpr prev_char32_error
        no_valid_leading_byte_found(
            const std::array<char8_t, 4>& array_arg
        ) noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::
                no_valid_leading_byte_found,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                array_arg,
                U'\0',
                0,
                {u'\0', u'\0'},
                character_type_enum::utf8
            )
        );
    }

    static constexpr prev_char32_error
        leading_byte_sequence_length_mismatch(
            const std::array<char8_t, 4>& char8_arr_arg,
            const std::uint8_t            n_bytes_arg
        ) noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::
                leading_byte_sequence_length_mismatch,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                char8_arr_arg,
                U'\0',
                n_bytes_arg,
                {u'\0', u'\0'},
                character_type_enum::utf8
            )
        );
    }

    static constexpr prev_char32_error
        invalid_utf8_byte(
            const std::array<char8_t, 4>& char8_arr_arg,
            const std::uint8_t            n_bytes_arg
        ) noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::invalid_utf8_byte,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                char8_arr_arg,
                U'\0',
                n_bytes_arg,
                {u'\0', u'\0'},
                character_type_enum::utf8
            )
        );
    }

    static constexpr prev_char32_error
        iterator_begin_reached_before_leading_byte(
            const std::array<char8_t, 4>& char8_arr_arg,
            const std::uint8_t            n_bytes_arg
        ) noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::
                iterator_begin_reached_before_leading_byte,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                char8_arr_arg,
                U'\0',
                n_bytes_arg,
                {u'\0', u'\0'},
                character_type_enum::utf8
            )
        );
    }

    static constexpr prev_char32_error
        invalid_utf32_code_point(
            const char32_t char32_character_arg,
            const bool     is_wchar_arg
        ) noexcept
    {
        return prev_char32_error(
            prev_char32_error::prev_char32_error_code::base_unicode_error,
            basic_unicode_error_factory::invalid_utf32_code_point(
                char32_character_arg, is_wchar_arg
            )
        );
    }
};

template <typename T>
concept unicode_bridge_error_c = requires (const T& error) {
    { error.message() } -> std::same_as<std::u8string>;
};

template <typename ResultT, typename ErrorT>
requires unicode_bridge_error_c<ErrorT>
ResultT
    throw_if_error(std::expected<ResultT, ErrorT> result);
template <typename ErrorT>
requires unicode_bridge_error_c<ErrorT>
void
    throw_no_return_value(const std::optional<ErrorT>& result);

template <typename T, typename E>
constexpr std::optional<T>
    to_optional(
        std::expected<T, E> expected_arg
    ) noexcept
{
    using namespace std;
    return expected_arg.has_value()
               ? make_optional(std::move(expected_arg.value()))
               : nullopt;
}

template <typename It>
constexpr std::array<char8_t, 4>
    u8_units_to_arr(
        It          itt_arg,
        std::size_t n_elements_arg
    ) noexcept
{
    using namespace std;
    array<char8_t, 4> return_value{};
    auto              element = itt_arg;
    for (size_t idx = 0; idx < n_elements_arg && idx < 4; ++idx)
    {
        return_value[idx] = static_cast<char8_t>(*(element));
        ++element;
    }
    return return_value;
}

template <typename Fn, typename Out>
using append_error_t = typename std::invoke_result_t<Fn&, Out&>::value_type;
template <typename Fn, typename Out>
concept append_function_c
    = std::invocable<Fn&, Out&>
      && requires { typename std::invoke_result_t<Fn&, Out&>::value_type; }
      && std::same_as<
          std::invoke_result_t<Fn&, Out&>,
          std::optional<append_error_t<Fn, Out>>>;

template <typename Result, typename AppendFn>
requires std::default_initializable<Result> && std::movable<Result>
         && append_function_c<AppendFn, Result>
constexpr std::expected<Result, append_error_t<AppendFn, Result>>
    run_append(
        AppendFn append_arg
    )
{
    Result result_var;
    if (auto error_opt = append_arg(result_var); error_opt.has_value())
    {
        return std::unexpected(std::move(*error_opt));
    }
    return result_var;
}

/*!
 * @brief Gets the specified constant.
 *
 * Equal to 0x7F.
 *
 * @tparam T The return type paramter.
 * @return The encoded constant.
 */
template <typename T>
requires is_char_type_c<T> && (sizeof(T) >= 1)
constexpr T ascii_limit() noexcept;
/*!
 * @brief Gets the specified constant.
 *
 * Equal to 0xFFFF.
 *
 * @return The encoded constant.
 */

template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr T single_char16_limit_and_three_char8_limit() noexcept;
/*!
 * @brief Gets the specified constant.
 *
 * Equal to 0x7FF.
 *
 * @tparam T The return type paramter.
 * @return The encoded constant.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr T two_char8_limit() noexcept;
/*!
 * @brief Gets the specified constant.
 *
 * Equal to 0x10'FFFF.
 *
 * @tparam T The return type paramter.
 * @return The encoded constant.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 4)
constexpr T char32_limit() noexcept;
/*!
 * @brief Gets the specified constant.
 *
 * Equal to 0xD800.
 *
 * @tparam T The return type paramter.
 * @return The encoded constant.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr T high_surrogate_lower_value() noexcept;
/*!
 * @brief Gets the specified constant.
 *
 * Equal to 0xDFFF.
 *
 * @tparam T The return type paramter.
 * @return The encoded constant.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr T low_surrogate_upper_value() noexcept;


template <typename T>
requires std::unsigned_integral<T>
constexpr std::u8string
    positive_integer_to_placement(const T number_arg) noexcept;
enum class hex_padding
{
    none,
    full_width,  // 2 * sizeof(T):
    min_four,    // Minimum 4.
    value_based, // fits in 2/4/8 bits -> min 2/4/8
    exactly_two, // Exactly 2.
};

enum class str_prefix
{
    none,
    unicode_plus,  // U+
    zero_x,        // 0x
    arg_dependant, // If Unicode char fits in 8/16/32 bits -> \x/\u/\U
    slash_x,       // \x
};

template <
    bool        Use_Capitals,
    hex_padding Hex_Mode,
    str_prefix  Prefix_Mode,
    typename T>
requires is_char_type_c<T>
constexpr std::u8string
    make_hex_from_char(
        const T char_arg
    )
{
    using namespace std;
    using Underlying = char_underlying_type_t<T>;
    constexpr u8string_view digits_as_chars
        = Use_Capitals ? u8"0123456789ABCDEF" : u8"0123456789abcdef";

    const Underlying value_as_uint{static_cast<Underlying>(char_arg)};
    Underlying       value_as_uint_cpy{value_as_uint};
    u8string         result_value;
    result_value.reserve(sizeof(Underlying) * 2);
    do
    {
        result_value.push_back(digits_as_chars[value_as_uint_cpy & 0xF]);
        value_as_uint_cpy >>= 4;
    }
    while (value_as_uint_cpy != 0);
    if constexpr (Hex_Mode == hex_padding::full_width)
    {
        result_value.append(
            u8string((sizeof(T) * 2) - result_value.size(), u8'0')
        );
    }
    else if constexpr (Hex_Mode == hex_padding::exactly_two)
    {
        result_value.append(
            result_value.size() < 2 ? 2 - result_value.size() : 0, u8'0'
        );
    }
    else if constexpr (Hex_Mode == hex_padding::min_four)
    {
        result_value.append(
            result_value.size() < 4 ? 4 - result_value.size() : 0, u8'0'
        );
    }
    else if constexpr (Hex_Mode == hex_padding::none)
    {
    }
    else if constexpr (Hex_Mode == hex_padding::value_based)
    {
        if constexpr (sizeof(T) == 1)
        {
            result_value.append(u8string(2 - result_value.size(), u8'0'));
        }
        else if constexpr (sizeof(T) == 2)
        {
            result_value.append(u8string(
                (value_as_uint <= static_cast<Underlying>(ascii_limit<T>()) ? 2
                                                                            : 4)
                    - result_value.size(),
                u8'0'
            ));
        }
        else if constexpr (sizeof(T) == 4)
        {
            result_value.append(u8string(
                (value_as_uint <= static_cast<Underlying>(
                     std::numeric_limits<uint16_t>::max()
                 )
                     ? (value_as_uint
                                <= static_cast<Underlying>(ascii_limit<T>())
                            ? 2
                            : 4)
                     : 8)
                    - result_value.size(),
                u8'0'
            ));
        }
    }
    if constexpr (Prefix_Mode == str_prefix::none)
    {
    }
    else if constexpr (Prefix_Mode == str_prefix::slash_x)
    {
        result_value.append(u8"x\\");
    }
    else if constexpr (Prefix_Mode == str_prefix::unicode_plus)
    {
        result_value.append(u8"+U");
    }
    else if constexpr (Prefix_Mode == str_prefix::zero_x)
    {
        result_value.append(u8"x0");
    }
    else if constexpr (Prefix_Mode == str_prefix::arg_dependant)
    {
        if constexpr (sizeof(T) == 1)
        {
            result_value.append(u8"x\\");
        }
        else if constexpr (sizeof(T) == 2)
        {
            result_value.append(
                value_as_uint <= static_cast<Underlying>(ascii_limit<T>())
                    ? u8"x\\"
                    : u8"u\\"
            );
        }
        else if constexpr (sizeof(T) == 4)
        {
            result_value.append(
                value_as_uint <= static_cast<Underlying>(
                    std::numeric_limits<uint16_t>::max()
                )
                    ? (value_as_uint
                               <= static_cast<Underlying>(ascii_limit<T>())
                           ? u8"x\\"
                           : u8"u\\")
                    : u8"U\\"
            );
        }
    }
    std::ranges::reverse(result_value);
    return result_value;
}

template <typename T>
using forward_scan_result_t = std::expected<T, forward_scan_unicode_error>;
template <typename T>
requires is_wchar_and_32_bit_c<T> || std::same_as<T, char32_t>
constexpr bool
    is_invalid_char32(const T char_arg) noexcept;
template <typename CharU>
constexpr std::size_t
    add_char_to_unicode_string(
        const char32_t            char_arg,
        std::basic_string<CharU>& str_arg
    ) noexcept;

template <typename OutputChar, typename Out>
requires is_char_type_c<OutputChar> && std::output_iterator<Out, OutputChar>
constexpr Out
    encode_char32(const char32_t char_arg, Out out_arg) noexcept;

template <bool Return_Reason, typename T, typename Original_Value_Type>
requires char_type_is_unicode_c<typename std::iterator_traits<T>::value_type>
         && char_type_is_unicode_c<Original_Value_Type>
constexpr std::conditional_t<
    Return_Reason,
    next_char32_result<std::pair<char32_t, std::size_t>>,
    std::optional<std::pair<char32_t, std::size_t>>>
    next_char32_internal_with_iterator_checking(
        const T iterator_arg,
        const T itt_end_arg
    ) noexcept;

constexpr std::size_t
    utf8_sequence_length(
        const char8_t leading_byte_arg
    ) noexcept
{
    if (is_valid_ascii(leading_byte_arg))
    {
        return 1;
    }
    if ((leading_byte_arg & 0b1110'0000) == 0b1100'0000)
    {
        return 2;
    }
    if ((leading_byte_arg & 0b1111'0000) == 0b1110'0000)
    {
        return 3;
    }
    if ((leading_byte_arg & 0b1111'1000) == 0b1111'0000)
    {
        return 4;
    }
    else
    {
        return 0; // Invalid leading byte.
    }
}

template <
    bool Return_Reason,
    typename Original_Value_Type,
    typename Error_Factory,
    typename Error_Type,
    typename T>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::pair<char32_t, std::size_t>, Error_Type>,
    std::optional<std::pair<char32_t, std::size_t>>>
    process_utf32(
        const T& current_iterator_arg
    )
{
    using namespace std;
    using CharT = iterator_traits<T>::value_type;
    const CharT character{*current_iterator_arg};
    if (is_invalid_char32(character))
    {
        if constexpr (Return_Reason)
        {
            return unexpected(
                Error_Factory::
                    invalid_utf32_code_point(character, same_as<Original_Value_Type, wchar_t>)
            );
        }
        else
        {
            return nullopt;
        }
    }
    return make_pair(static_cast<char32_t>(character), 1);
}

template <bool Return_Reason, typename T, typename Original_Value_Type>
requires char_type_is_unicode_c<typename std::iterator_traits<T>::value_type>
         && char_type_is_unicode_c<Original_Value_Type>
constexpr std::conditional_t<
    Return_Reason,
    prev_char32_result<std::pair<char32_t, std::size_t>>,
    std::optional<std::pair<char32_t, std::size_t>>>
    prev_char32_internal_with_iterator_checking(
        const T iterator_arg,
        const T iterator_begin_arg
    ) noexcept;
template <bool Return_Reason, typename OutputChar, typename ArgType>
requires is_char_type_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
         && is_char_type_c<OutputChar>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::basic_string<OutputChar>, from_formatted_string_error>,
    std::optional<std::basic_string<OutputChar>>>
    from_formatted_unicode_string_internal(ArgType str_arg) noexcept;
template <bool Return_Reason, typename OutputChar, typename ItteratorType>
requires char_type_is_unicode_c<
             typename std::iterator_traits<ItteratorType>::value_type>
         && is_char_type_c<OutputChar>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<
        std::pair<std::basic_string<OutputChar>, ItteratorType>,
        from_formatted_string_error>,
    std::optional<std::pair<std::basic_string<OutputChar>, ItteratorType>>>
    next_formatted_unicode_char_internal(
        const std::size_t   current_pos_arg,
        const ItteratorType iterator_arg,
        const ItteratorType itt_end_arg
    ) noexcept;
template <bool Return_Reason, typename Original_Value_Type, typename T>
requires char_type_is_unicode_c<typename std::iterator_traits<T>::value_type>
         && char_type_is_unicode_c<Original_Value_Type>
constexpr std::conditional_t<
    Return_Reason,
    forward_scan_result_t<std::pair<char32_t, std::size_t>>,
    std::optional<std::pair<char32_t, std::size_t>>>
    forward_scan_for_next_char32(const T iterator_arg, const T itt_end_arg)
        noexcept;
template <bool Return_Reason, typename T, typename Original_Type>
requires char_type_is_unicode_c<typename std::iterator_traits<T>::value_type>
         && char_type_is_unicode_c<Original_Type>
constexpr std::conditional_t<
    Return_Reason,
    next_char32_result<char32_t>,
    std::optional<char32_t>>
    next_char32_and_increment_iterator(T& iterator_arg, const T itt_end_arg)
        noexcept;
template <bool Return_Reason, typename T, typename Original_Type>
requires char_type_is_unicode_c<typename std::iterator_traits<T>::value_type>
         && char_type_is_unicode_c<Original_Type>
constexpr std::conditional_t<
    Return_Reason,
    prev_char32_result<char32_t>,
    std::optional<char32_t>>
    prev_char32_and_decrement_iterator(
        T&      iterator_arg,
        const T iterator_begin_arg
    ) noexcept;

constexpr bool
    is_utf8_continuation_byte(
        const char8_t char_arg
    ) noexcept
{
    return (char_arg & 0b1100'0000) == 0b1000'0000;
}

constexpr char32_t
    leading_byte_data_bits(
        const char8_t     leading_byte_arg,
        const std::size_t sequence_length_arg
    ) noexcept
{
    constexpr std::array<char32_t, 4> leading_masks{
        static_cast<char32_t>(0b0111'1111),
        static_cast<char32_t>(0b0001'1111),
        static_cast<char32_t>(0b0000'1111),
        static_cast<char32_t>(0b0000'0111),
    };
    return static_cast<char32_t>(leading_byte_arg)
           & leading_masks[sequence_length_arg - 1];
}

constexpr void
    accumulate_continuation_byte(
        char32_t&     code_point_arg,
        const char8_t continuation_byte_arg
    ) noexcept
{
    code_point_arg
        = (code_point_arg << 6) | (continuation_byte_arg & 0b0011'1111);
}

template <
    bool Return_Reason,
    typename Original_Value_Type,
    typename Error_Factory,
    typename Error_Type,
    typename T>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::pair<char32_t, std::size_t>, Error_Type>,
    std::optional<std::pair<char32_t, std::size_t>>>
    check_decoded_utf8_codepoint(
        const T           sequence_begin_arg,
        const std::size_t sequence_length_arg,
        const char32_t    code_point_arg
    ) noexcept
{
    using namespace std;

    constexpr array<char32_t, 5> code_point_limits{
        0b0, 0b0, 0b1000'0000, 0b1000'0000'0000, 0b0001'0000'0000'0000'0000
    };
    if (code_point_arg < code_point_limits[sequence_length_arg])
    {
        if constexpr (Return_Reason)
        {
            return unexpected(Error_Factory::overlong_encoding(
                u8_units_to_arr(sequence_begin_arg, sequence_length_arg),
                static_cast<uint8_t>(sequence_length_arg),
                code_point_arg
            ));
        }
        else
        {
            return nullopt;
        }
    }
    if (is_invalid_char32(code_point_arg))
    {
        if constexpr (Return_Reason)
        {
            return unexpected(
                Error_Factory::invalid_utf32_code_point_after_utf8_conversion(
                    u8_units_to_arr(sequence_begin_arg, sequence_length_arg),
                    static_cast<uint8_t>(sequence_length_arg),
                    code_point_arg
                )
            );
        }
        else
        {
            return nullopt;
        }
    }
    return make_pair(code_point_arg, sequence_length_arg);
}

template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 4)
constexpr T char16_offset_for_char32_conversion() noexcept;
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr T high_surrogate_upper_value() noexcept;
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr T low_surrogate_lower_value() noexcept;
template <typename T>
requires is_char_type_c<T>
constexpr T
    zero() noexcept;
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr bool is_surrogate(const T char_arg) noexcept;
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr bool is_high_surrogate(const T char_arg) noexcept;
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr bool is_low_surrogate(const T char_arg) noexcept;
template <
    typename InputChar,
    hex_padding Hex_Padding = hex_padding::value_based,
    str_prefix  Str_Prefix  = str_prefix::arg_dependant>
requires is_char_type_c<InputChar>
constexpr std::optional<std::u8string>
    special_char_as_string(const char32_t char_arg) noexcept;

template <typename T>
constexpr char32_t
    decode_surrogate_pair(const T first_char_arg, const T second_char_arg)
        noexcept;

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

template <typename Arg_Type, typename String_Type>
requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
             is_complete_unicode_string_arg_type_c<String_Type>
         && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<Arg_Type>
std::u8string
    generic_begin_str(
        const std::size_t         character_index_arg,
        const std::u8string&      chars_as_hex_arg,
        const size_t              n_code_units_arg,
        const character_type_enum character_type_arg,
        const String_Type&        string_type_arg
    ) noexcept;
constexpr std::u8string
    small_number_as_string(std::size_t number_arg) noexcept;
constexpr std::u8string
    integer_list(std::size_t begin_int_arg, std::size_t n_ints_arg) noexcept;
template <typename T>
constexpr std::u8string
    chars_to_hex(const T& char_array_arg, std::size_t chars_size_arg) noexcept;
constexpr std::u8string_view
    ending_msg() noexcept;

template <typename CharT>
requires is_char_type_c<CharT>
constexpr character_type_enum
    to_enum() noexcept
{
    using namespace std;
    using enum character_type_enum;
    if constexpr (same_as<CharT, char>)
    {
        return ascii;
    }
    else if constexpr (same_as<CharT, char8_t>)
    {
        return utf8;
    }
    else if constexpr (same_as<CharT, char16_t>)
    {
        return utf16;
    }
    else if constexpr (same_as<CharT, char32_t>)
    {
        return utf32;
    }
    else if constexpr (is_wchar_and_16_bit_c<CharT>)
    {
        return utf16_wchar;
    }
    else if constexpr (is_wchar_and_32_bit_c<CharT>)
    {
        return utf32_wchar;
    }
    else
    {
        UNICODE_BRIDGE_STATIC_ASSERT(
            CharT, "to_enum: unsupported character type"
        );
    }
}

constexpr std::array<std::pair<char8_t, char8_t>, 11>
    escape_sequences() noexcept
{
    return {
        {
         {u8'0', u8'\0'},
         {u8'a', u8'\a'},
         {u8'b', u8'\b'},
         {u8't', u8'\t'},
         {u8'n', u8'\n'},
         {u8'v', u8'\v'},
         {u8'f', u8'\f'},
         {u8'r', u8'\r'},
         {u8'"', u8'"'},
         {u8'\'', u8'\''},
         {u8'\\', u8'\\'},
         }
    };
}

constexpr std::vector<std::pair<char8_t, size_t>>
    get_hex_escape_sequences(
        const bool ascii_output_arg
    )
{
    using namespace std;
    if (ascii_output_arg)
    {
        return vector<pair<char8_t, size_t>>{
            {'x', 2}
        };
    }
    else
    {
        return vector<pair<char8_t, size_t>>{
            {'x', 2},
            {'u', 4},
            {'U', 8}
        };
    }
}

constexpr std::u8string
    escape_sequence_list(
        bool ascii_output_arg
    ) noexcept
{
    using namespace std;
    constexpr auto escape_sequences_var = escape_sequences();
    u8string       msg;
    size_t         idx          = 1;
    auto   hex_escape_sequences = get_hex_escape_sequences(ascii_output_arg);
    size_t total_escape_sequences
        = escape_sequences_var.size() + hex_escape_sequences.size();
    for (const auto& escape_sequence : escape_sequences_var)
    {
        msg.append(u8"'\\");
        msg.push_back(get<0>(escape_sequence));
        msg.append(u8"'");
        if (idx + 1 == total_escape_sequences)
        {
            msg.append(u8" and ");
        }
        else
        {
            msg.append(u8", ");
        }
        ++idx;
    }
    u8string second_msg;
    size_t   jdx = 1;
    for (const auto& hex_escape_sequence : hex_escape_sequences)
    {
        msg.append(u8"'\\");
        msg.push_back(get<0>(hex_escape_sequence));
        msg.append(u8"'");
        if (idx < total_escape_sequences)
        {
            if (idx + 1 == total_escape_sequences)
            {
                msg.append(u8" and ");
            }
            else
            {
                msg.append(u8", ");
            }
        }
        idx++;
        second_msg.append(small_number_as_string(get<1>(hex_escape_sequence)));
        if (hex_escape_sequences.size() > 1)
        {
            if (jdx < hex_escape_sequences.size())
            {
                if (jdx + 1 == hex_escape_sequences.size())
                {
                    second_msg.append(u8" and ");
                }
                else
                {
                    second_msg.append(u8", ");
                }
            }
        }
        jdx++;
    }
    msg.append(u8" (the last");
    if (hex_escape_sequences.size() > 1)
    {
        msg.append(u8" ");
        msg.append(small_number_as_string(hex_escape_sequences.size()));
    }
    msg.append(u8" of which must be followed by exactly ");
    msg.append(second_msg);
    if (hex_escape_sequences.size() > 1)
    {
        msg.append(u8" hexadecimal digits, respectively)");
    }
    else
    {
        msg.append(u8" hexadecimal digits)");
    }
    return msg;
}

UNICODE_BRIDGE_INTERNAL_NS_END
UNICODE_BRIDGE_NS_END

// ---- Implementations ---- //
UNICODE_BRIDGE_NS_BEGIN
constexpr basic_unicode_error::basic_unicode_error(
    const basic_unicode_error_code code_arg,
    const std::array<char8_t, 4>&  u8_code_points_arg,
    const char32_t                 char32_character_arg,
    const std::uint8_t             auxillery_data_arg,
    const std::array<char16_t, 2>& u16_code_points_arg,
    const character_type_enum      character_type_arg
) noexcept
    : _code(code_arg)
    , _u8_code_points(u8_code_points_arg)
    , _char32_character(char32_character_arg)
    , _auxillery_data(auxillery_data_arg)
    , _u16_code_points(u16_code_points_arg)
    , _character_type(character_type_arg)
{}

template <typename Arg_Type, typename String_Type>
requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
             is_complete_unicode_string_arg_type_c<String_Type>
         && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<Arg_Type>
constexpr std::u8string
    basic_unicode_error::internal_message(
        const std::size_t  character_index_arg,
        const String_Type& string_arg
    ) const noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    u8string msg;
    auto     utf32_invalid = [&](const std::u8string_view codepoint_as_hex_arg)
    {
        msg.append(codepoint_as_hex_arg);
        msg.append(u8" falls outside the valid Unicode range — valid Unicode "
                   u8"scalar "
                   u8"values must be inclusively between U+0000 and U+10FFFF, "
                   u8"excluding the surrogate range U+D800 to U+DFFF. As ");
        msg.append(codepoint_as_hex_arg);
        msg.append(
            is_surrogate(_char32_character)
                ? u8" falls within the surrogate range"
                : u8" exceeds the maximum valid codepoint"
        );
        msg.append(u8", it ");
        msg.append(ending_msg());
    };
    auto utf8_begin_str
        = [&](const u8string& chars_as_hex, const size_t n_code_units)
    {
        msg.append(generic_begin_str<Arg_Type>(
            character_index_arg,
            chars_as_hex,
            n_code_units,
            character_type(),
            string_arg
        ));
    };
    using enum basic_unicode_error::basic_unicode_error_code;
    switch (_code)
    {
    case invalid_utf32_code_point:
    {
        const u8string codepoint_as_hex = make_hex_from_char<
            true,
            hex_padding::min_four,
            str_prefix::unicode_plus>(_char32_character);
        u8string chars_as_hex;
        chars_as_hex.append(
            make_hex_from_char<true, hex_padding::min_four, str_prefix::zero_x>(
                _char32_character
            )
        );
        msg.append(generic_begin_str<Arg_Type>(
            character_index_arg, chars_as_hex, 1, character_type(), string_arg
        ));
        msg.append(u8" decodes to ");
        msg.append(codepoint_as_hex);
        msg.append(u8". However, ");
        utf32_invalid(codepoint_as_hex);
        break;
    }
    case overlong_encoding:
    {
        const u8string codepoint_as_hex = make_hex_from_char<
            true,
            hex_padding::min_four,
            str_prefix::unicode_plus>(_char32_character);
        u8string char_as_u8;
        add_char_to_unicode_string(_char32_character, char_as_u8);
        utf8_begin_str(
            chars_to_hex(_u8_code_points, _auxillery_data), _auxillery_data
        );
        msg.append(u8" form a ");
        msg.append(small_number_as_string(_auxillery_data));
        msg.append(u8"-byte sequence encoding ");
        msg.append(codepoint_as_hex);
        msg.append(u8". This is an overlong encoding — ");
        msg.append(codepoint_as_hex);
        msg.append(u8" can be represented using ");
        if (char_as_u8.size() == 1)
        {
            msg.append(u8"a single byte (");
        }
        else
        {
            msg.append(small_number_as_string(char_as_u8.size()));
            msg.append(u8" bytes (");
        }
        msg.append(chars_to_hex(char_as_u8, char_as_u8.size()));
        msg.append(u8"), which is the shortest valid UTF-8 representation. The "
                   u8"UTF-8 standard requires that code points are always "
                   u8"encoded using the shortest possible sequence. As this "
                   u8"requirement is not met, the sequence does not represent "
                   u8"a valid Unicode scalar value, and the function was "
                   u8"terminated.");
    }
    break;
    case invalid_utf32_code_point_after_utf8_conversion:
    {
        const u8string codepoint_as_hex = make_hex_from_char<
            true,
            hex_padding::min_four,
            str_prefix::unicode_plus>(_char32_character);
        utf8_begin_str(
            chars_to_hex(_u8_code_points, _auxillery_data), _auxillery_data
        );
        msg.append(u8" form a ");
        msg.append(small_number_as_string(_auxillery_data));
        msg.append(u8"-byte sequence encoding ");
        msg.append(codepoint_as_hex);
        msg.append(u8". However, ");
        utf32_invalid(codepoint_as_hex);
    }
    break;
    case generic_error:
        // The wrapping error writes its own message.
        break;
    }
    return msg;
}

constexpr basic_unicode_error::basic_unicode_error_code
    basic_unicode_error::code() const noexcept
{
    return _code;
}

constexpr const std::array<char8_t, 4>&
    basic_unicode_error::u8_code_points() const noexcept
{
    return _u8_code_points;
}

constexpr char32_t
    basic_unicode_error::char32_character() const noexcept
{
    return _char32_character;
}

constexpr std::uint8_t
    basic_unicode_error::auxillery_data() const noexcept
{
    return _auxillery_data;
}

constexpr const std::array<char16_t, 2>&
    basic_unicode_error::u16_code_points() const noexcept
{
    return _u16_code_points;
}

constexpr character_type_enum
    basic_unicode_error::character_type() const noexcept
{
    return _character_type;
}

constexpr forward_scan_unicode_error::forward_scan_unicode_error(
    const forward_scan_unicode_error_code code_arg,
    const basic_unicode_error&            basic_unicode_error_arg
) noexcept
    : _code(code_arg), _basic_unicode_error(basic_unicode_error_arg)
{}

template <typename Arg_Type, typename String_Type>
requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
             is_complete_unicode_string_arg_type_c<String_Type>
         && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<Arg_Type>
constexpr std::u8string
    forward_scan_unicode_error::message(
        const std::size_t  character_index_arg,
        const String_Type& string_arg
    ) const noexcept
{
    using enum forward_scan_unicode_error_code;
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    u8string msg;
    auto     utf8_begin_str
        = [&](const u8string& chars_as_hex, const size_t n_code_units)
    {
        msg.append(generic_begin_str<Arg_Type>(
            character_index_arg,
            chars_as_hex,
            n_code_units,
            _basic_unicode_error.character_type(),
            string_arg
        ));
    };
    auto utf16_begin_str
        = [&](const u8string& chars_as_hex, const size_t n_code_units)
    {
        msg.append(generic_begin_str<Arg_Type>(
            character_index_arg,
            chars_as_hex,
            n_code_units,
            _basic_unicode_error.character_type(),
            string_arg
        ));
    };
    auto u8_code_points{_basic_unicode_error.u8_code_points()};
    switch (_code)
    {
    case invalid_leading_byte:
    {
        utf8_begin_str(chars_to_hex(u8_code_points, 1), 1);
        msg.append(
            u8" was found to be an invalid leading byte. A valid leading "
            u8"byte must be inclusively within one of the following "
            u8"ranges: "
            u8"0x00 to 0x7F (single-byte sequence), 0xC0 to 0xDF (two-byte "
            u8"sequence), 0xE0 to 0xEF (three-byte sequence), or 0xF0 to "
            u8"0xF7 "
            u8"(four-byte sequence). As "
        );
        msg.append(make_hex_from_char<
                   true,
                   hex_padding::full_width,
                   str_prefix::zero_x>(u8_code_points[0]));
        msg.append(u8" falls outside all of these ranges, it cannot begin a "
                   u8"sequence representing a valid Unicode scalar value, and "
                   u8"the function was terminated.");
    }
    break;
    case truncated_sequence:
    {
        static constexpr tuple<uint8_t, uint8_t, const char8_t*>
            truncated_sequence_byte_table[] = {
                {2,
                 1, u8" was found to be a valid leading byte, indicating the "
                 u8"start of a two-byte sequence. However, the input ended "
                 u8"after the first code unit — one continuation byte was "
                 u8"expected but was not present. As the sequence is "
                 u8"incomplete, it "                }, //
                // case 0
                {3,
                 1, u8" was found to be a valid leading byte, indicating "
                 u8"the "
                 u8"start of a three-byte sequence. However, the input "
                 u8"ended "
                 u8"after the first code unit — two continuation bytes "
                 u8"were "
                 u8"expected but none were present. As the sequence is "
                 u8"incomplete, it "                }, //   case 1
                {3,
                 2, u8" form the start of a three-byte sequence. However, "
                 u8"the "
                 u8"input ended after the second code unit — one "
                 u8"further "
                 u8"continuation byte was expected but was not present. "
                 u8"As "
                 u8"the sequence is incomplete, it "}, // case 2
                {4,
                 1, u8" was found to be a valid leading byte, indicating the "
                 u8"start of a four-byte sequence. However, the input "
                 u8"ended "
                 u8"after the first code unit — three continuation bytes "
                 u8"were "
                 u8"expected but none were present. As the sequence is "
                 u8"incomplete, it "                }, //
                // case 3
                {4,
                 2, u8" form the start of a four-byte sequence. However, "
                 u8"the "
                 u8"input ended after the second code unit — two "
                 u8"further "
                 u8"continuation bytes were expected but none were "
                 u8"present. As "
                 u8"the sequence is incomplete, it "}, // case 4
                {4,
                 3, u8" form the start of a four-byte sequence. However, the "
                 u8"input ended after the third code unit — one further "
                 u8"continuation byte was expected but was not present. As "
                 u8"the sequence is incomplete, it "}, // case 5
        };
        const auto& [expected_code_points, code_points_encountered, error_str]
            = truncated_sequence_byte_table[_basic_unicode_error.auxillery_data(
            )];
        utf8_begin_str(
            chars_to_hex(u8_code_points, code_points_encountered),
            code_points_encountered
        );
        msg.append(error_str);
        msg.append(ending_msg());
    }
    break;
    case invalid_continuation_byte:
    {
        static constexpr tuple<
            uint8_t,
            array<size_t, 3>,
            size_t,
            const char8_t*,
            const char8_t*,
            const char8_t*>
            continuation_byte_error_table[] = {
                {2,
                 {1, 0, 0},
                 1, u8" form the start of a two-byte sequence. The second "
                 u8"code "
                 u8"unit (",                  u8") was expected to be a continuation byte, but was not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ",                  u8" falls outside this range, the sequence "       }, // case 0
                {3,
                 {1, 0, 0},
                 1, u8" form the start of a three-byte sequence. The second "
                 u8"code "
                 u8"unit (",                  u8") was expected to be a continuation byte, but was not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ",                  u8" falls outside this range, the sequence "       }, // case 1
                {3,
                 {2, 0, 0},
                 1, u8" form the start of a three-byte sequence. The third "
                 u8"code "
                 u8"unit (",                  u8") was expected to be a continuation byte, but was not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ",                  u8" falls outside this range, the sequence "       }, // case 2
                {3,
                 {1, 2, 0},
                 2, u8" form the start of a three-byte sequence. The second "
                 u8"and "
                 u8"third code units (",      u8") were expected to be continuation bytes, but were not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ",      u8"both are outside this range, the sequence "     }, // case 3
                {4,
                 {1, 0, 0},
                 1, u8" form the start of a four-byte sequence. The second "
                 u8"code "
                 u8"unit (",                  u8") was expected to be a continuation byte, but was not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ",                  u8" falls outside this range, the sequence "       }, // case 4
                {4,
                 {2, 0, 0},
                 1, u8" form the start of a four-byte sequence. The third "
                 u8"code "
                 u8"unit (",                  u8") was expected to be a continuation byte, but was not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ",                  u8" falls outside this range, the sequence "       }, // case 5
                {4,
                 {3, 0, 0},
                 1, u8" form the start of a four-byte sequence. The fourth "
                 u8"code "
                 u8"unit (",                  u8") was expected to be a continuation byte, but was not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ",                  u8" falls outside this range, the sequence "       }, // case 6
                {4,
                 {1, 2, 0},
                 2, u8" form the start of a four-byte sequence. The second "
                 u8"and "
                 u8"third code units (",      u8") were expected to be continuation bytes, but were not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ",      u8"both are outside this range, the sequence "     }, // case 7
                {4,
                 {1, 3, 0},
                 2, u8" form the start of a four-byte sequence. The second "
                 u8"and "
                 u8"fourth code units (",     u8") were expected to be continuation bytes, but were not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ",     u8"both are outside this range, the sequence "     }, // case 8
                {4,
                 {2, 3, 0},
                 2, u8" form the start of a four-byte sequence. The third and "
                 u8"fourth code units (",     u8") were expected to be continuation bytes, but were not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ",     u8"both are outside this range, the sequence "     }, // case 9
                {4,
                 {1, 2, 3},
                 3, u8" form the start of a four-byte sequence. The second, "
                 u8"third "
                 u8"and fourth code units (", u8") were expected to be continuation bytes, but were not "
                 u8"— a "
                 u8"valid continuation byte must be inclusively between "
                 u8"0x80 "
                 u8"and 0xBF. As ", u8"all three are outside this range, the sequence "
                }, // case 10
        };

        const auto& [expected_code_point_size, invalid_code_point_indexes, numb_invalid_code_points, str_1, str_2, str_3]
            = continuation_byte_error_table[_basic_unicode_error.auxillery_data(
            )];
        u8string invalid_code_points;
        for (size_t idx{0}; idx < numb_invalid_code_points; ++idx)
        {
            const auto& invalid_code_point_index{invalid_code_point_indexes[idx]
            };
            if (idx > 0)
            {
                const bool is_last = (idx + 1 == numb_invalid_code_points);
                invalid_code_points.append(is_last ? u8" and " : u8", ");
            }
            invalid_code_points.append(make_hex_from_char<
                                       true,
                                       hex_padding::full_width,
                                       str_prefix::zero_x>(
                u8_code_points[invalid_code_point_index]
            ));
        }
        utf8_begin_str(
            chars_to_hex(u8_code_points, expected_code_point_size),
            expected_code_point_size
        );
        msg.append(str_1);
        msg.append(invalid_code_points);
        msg.append(str_2);
        msg.append(numb_invalid_code_points == 1 ? invalid_code_points : u8"");
        msg.append(str_3);
        msg.append(ending_msg());
    }
    break;
    case high_surrogate_then_end_of_stream:
    {
        utf16_begin_str(
            chars_to_hex(_basic_unicode_error.u16_code_points(), 1), 1
        );
        msg.append(
            u8" is a high surrogate, indicating the start of a surrogate "
            u8"pair. However, the input ended after this code unit — a low "
            u8"surrogate was expected to follow but was not present. As "
            u8"the "
            u8"surrogate pair is incomplete, it "
        );
        msg.append(ending_msg());
    }
    break;
    case high_surrogate_not_followed_by_low_surrogate:
    {
        utf16_begin_str(
            chars_to_hex(_basic_unicode_error.u16_code_points(), 2), 2
        );
        msg.append(
            u8" form the start of a surrogate pair. The first code unit ("
        );
        msg.append(
            make_hex_from_char<true, hex_padding::min_four, str_prefix::zero_x>(
                _basic_unicode_error.u16_code_points()[0]
            )
        );
        msg.append(u8") is a high surrogate, which must be followed by a low "
                   u8"surrogate inclusively between 0xDC00 and 0xDFFF. "
                   u8"However, the second code unit (");
        msg.append(
            make_hex_from_char<true, hex_padding::min_four, str_prefix::zero_x>(
                _basic_unicode_error.u16_code_points()[1]
            )
        );
        msg.append(u8") falls outside this range, and therefore the two code "
                   u8"units ");
        msg.append(ending_msg());
    }
    break;
    case unexpected_low_surrogate:
    {
        utf16_begin_str(
            chars_to_hex(_basic_unicode_error.u16_code_points(), 1), 1
        );
        msg.append(
            u8" is a low surrogate. Low surrogates must always be preceded "
            u8"by a high surrogate (inclusively between 0xD800 and 0xDBFF) "
            u8"as "
            u8"the second part of a surrogate pair. As this low surrogate "
            u8"appears without a preceding high surrogate, it "
        );
        msg.append(ending_msg());
    }
    break;
    case basic_unicode_error:
        msg.append(_basic_unicode_error.internal_message<Arg_Type>(
            character_index_arg, string_arg
        ));
        break;
    case generic_error:
        // The wrapping error writes its own message.
        break;
    }
    return msg;
}

constexpr forward_scan_unicode_error::forward_scan_unicode_error_code
    forward_scan_unicode_error::code() const noexcept
{
    return _code;
}

constexpr const basic_unicode_error&
    forward_scan_unicode_error::error() const noexcept
{
    return _basic_unicode_error;
}

template <typename Arg_Type, typename String_Type>
requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
             is_complete_unicode_string_arg_type_c<String_Type>
         && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<Arg_Type>
constexpr std::u8string
    unicode_conversion_error::message(
        const String_Type& str_arg
    ) const noexcept
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return _forward_scan_unicode_error.message<string_arg>(
        _character_index, str_arg
    );
}

constexpr unicode_conversion_error::unicode_conversion_error(
    const std::size_t                 character_index_arg,
    const forward_scan_unicode_error& basic_unicode_error_arg,
    const std::size_t                 partial_output_size_arg
) noexcept
    : _forward_scan_unicode_error(basic_unicode_error_arg)
    , _character_index(character_index_arg)
    , _partial_output_size(partial_output_size_arg)
{}

constexpr const forward_scan_unicode_error&
    unicode_conversion_error::error() const noexcept
{
    return _forward_scan_unicode_error;
}

constexpr std::size_t
    unicode_conversion_error::character_index() const noexcept
{
    return _character_index;
}

constexpr std::size_t
    unicode_conversion_error::partial_output_size() const noexcept
{
    return _partial_output_size;
}

constexpr std::u8string
    unicode_conversion_error::message() const noexcept
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message<string_arg>(std::monostate{});
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::u8string
    unicode_conversion_error::message(
        ArgType str_arg
    ) const noexcept
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message<string_arg>(str_arg);
}

template <typename CharT>
requires char_type_is_unicode_c<CharT>
constexpr std::u8string
    unicode_conversion_error::message(
        const CharT char_arg
    ) const noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message<string_arg, basic_string_view<CharT>>(
        basic_string<CharT>(1, char_arg)
    );
}

constexpr from_formatted_string_error::from_formatted_string_error(
    error_code                        code_arg,
    const forward_scan_unicode_error& forward_scan_error_arg,
    const std::string_view            string_arg,
    const std::array<std::size_t, 3>  numeric_values_arg,
    const char32_t                    char32_arg,
    const character_type_enum         character_output_type_arg
) noexcept
    : _code(code_arg)
    , _forward_scan_error(forward_scan_error_arg)
    , _numeric_values(numeric_values_arg)
    , _string(string_arg)
    , _char32(char32_arg)
    , _character_output_type(character_output_type_arg)
{}

/*!
 * @brief Given a UTF-32 string str_arg, and an encoding type
 * character_type_arg, creates a string that represents str_arg as code points
 * in character_type_arg.
 * @param str_arg The UTF-32 input stirng.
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
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    auto encode = [&]<typename CharT>()
    {
        basic_string<CharT> units;
        for (auto& char_var : str_arg)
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

template <typename ArgType, typename String_Type>
requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
             is_complete_unicode_string_arg_type_c<String_Type>
         && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<ArgType>
constexpr std::u8string
    from_formatted_string_error::message_internal(
        const String_Type& string_type_arg
    ) const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using enum error_code;
    auto recognised_escape_sequences_sentence = [](const bool ascii_output_arg)
    {
        std::u8string msg
            = ascii_output_arg
                  ? u8"When the output type is ASCII, the recognised escape "
                    u8"sequences are "
                  : u8"When the output type is a Unicode type, the recognised "
                    u8"escape sequences are ";
        msg.append(escape_sequence_list(ascii_output_arg));
        msg.append(u8".");
        return msg;
    };
    // Returns the escape letter and the anchor sequence for a hex escape error.
    auto hex_escape_anchor = [&](const std::size_t      n_digits_required_arg,
                                 const std::size_t      n_digits_read_arg,
                                 const std::string_view digits_read_arg)
    {
        using namespace std;
        auto escapes = get_hex_escape_sequences(
            _character_output_type == character_type_enum::ascii
        );
        const auto escape_it = ranges::find(
            escapes, n_digits_required_arg, &pair<char8_t, size_t>::second
        );
        if (escape_it == escapes.end())
        {
            std::unreachable();
        }
        u32string sequence{U'\\', escape_it->first};
        for (size_t idx = 0; idx < n_digits_read_arg; ++idx)
        {
            sequence.push_back(static_cast<char32_t>(digits_read_arg[idx]));
        }
        return make_pair(escape_it->first, sequence);
    };
    switch (_code)
    {
    case unrecognised_escape_char:
    {
        const bool ascii_output
            = (_character_output_type == character_type_enum::ascii);
        const char32_t sequence[]          = {U'\\', _char32};
        const auto [units_as_hex, n_units] = u32string_as_code_units_hex(
            u32string_view(sequence, std::size(sequence)),
            input_character_type()
        );
        u8string msg = generic_begin_str<ArgType>(
            _numeric_values[2],
            units_as_hex,
            n_units,
            input_character_type(),
            string_type_arg
        );
        msg.append(u8" form an escape sequence: a backslash followed by ");
        msg.append(make_hex_from_char<
                   true,
                   hex_padding::min_four,
                   str_prefix::unicode_plus>(_char32));
        const auto special = special_char_as_string<char32_t>(_char32);
        if (not special.has_value() || special->size() <= 2)
        {
            msg.append(u8" ('");
            msg.append(to_formatted_unicode_string<char8_t>(_char32));
            msg.append(u8"')");
        }
        msg.append(
            ascii_output && (_char32 == U'u' || _char32 == U'U')
                ? u8". However, this escape sequence is only recognised when "
                  u8"the "
                  u8"output type is a Unicode type. "
                : u8". However, this is not a recognised escape sequence. "
        );
        msg.append(recognised_escape_sequences_sentence(ascii_output));
        msg.append(
            u8" As this escape sequence is not recognised for this output "
            u8"type, it cannot be decoded, and the function was "
            u8"terminated."
        );
        return msg;
    }
    case end_of_input:
        return u8"The current iterator passed to the function was equal to "
               u8"the end iterator — signifying that there were no more code "
               u8"units to read, and the function was terminated.";
    case reading_hex_end_of_input_found:
    {
        const size_t n_digits_read     = _numeric_values[0];
        const size_t n_digits_required = _numeric_values[1];
        auto [letter, sequence]
            = hex_escape_anchor(n_digits_required, n_digits_read, _string);
        // Anchor: backslash, letter, then every digit read.
        const auto [units_as_hex, n_units]
            = u32string_as_code_units_hex(sequence, input_character_type());

        u8string msg = generic_begin_str<ArgType>(
            _numeric_values[2],
            units_as_hex,
            n_units,
            input_character_type(),
            string_type_arg
        );
        msg.append(u8" form the start of the escape sequence '\\");
        msg.push_back(static_cast<char8_t>(letter));
        msg.append(u8"', which must be followed by exactly ");
        msg.append(small_number_as_string(n_digits_required));
        msg.append(u8" hexadecimal digits. However, the input ended ");
        if (n_digits_read == 0)
        {
            msg.append(u8"before any hexadecimal digits were read.");
        }
        else
        {
            msg.append(u8"after only ");
            msg.append(small_number_as_string(n_digits_read));
            msg.append(
                n_digits_read == 1 ? u8" hexadecimal digit (\""
                                   : u8" hexadecimal digits (\""
            );
            msg.append(
                cast_string_view<char8_t>(_string.substr(0, n_digits_read))
            );
            msg.append(
                n_digits_read == 1 ? u8"\") was read." : u8"\") were read."
            );
        }
        msg.append(u8" As the escape sequence is incomplete, it cannot be "
                   u8"decoded, and the function was terminated.");
        return msg;
    }
    case escape_char_then_end_of_input:
    {
        const bool ascii_output
            = (_character_output_type == character_type_enum::ascii);
        const auto [units_as_hex, n_units]
            = u32string_as_code_units_hex(U"\\", input_character_type());
        u8string msg = generic_begin_str<ArgType>(
            _numeric_values[2],
            units_as_hex,
            n_units,
            input_character_type(),
            string_type_arg
        );
        msg.append(u8" is a backslash, indicating the start of an escape "
                   u8"sequence. However, the input ended before the escape "
                   u8"sequence could be completed. ");
        msg.append(recognised_escape_sequences_sentence(ascii_output));
        msg.append(u8" As the escape sequence is incomplete, it cannot be "
                   u8"decoded, and the function was terminated.");
        return msg;
    }
    case invalid_hex_digit:
    {
        const size_t n_digits_read     = _numeric_values[0];
        const size_t n_digits_required = _numeric_values[1];
        auto [letter, sequence]
            = hex_escape_anchor(n_digits_required, n_digits_read, _string);
        sequence.push_back(_char32); // include the offending character
        const auto [units_as_hex, n_units]
            = u32string_as_code_units_hex(sequence, input_character_type());

        u8string msg = generic_begin_str<ArgType>(
            _numeric_values[2],
            units_as_hex,
            n_units,
            input_character_type(),
            string_type_arg
        );
        msg.append(u8" form the start of the escape sequence '\\");
        msg.push_back(static_cast<char8_t>(letter));
        msg.append(u8"', which must be followed by exactly ");
        msg.append(small_number_as_string(n_digits_required));
        msg.append(u8" hexadecimal digits. However, ");
        if (n_digits_read == 0)
        {
            msg.append(u8"the character immediately following it, ");
        }
        else
        {
            msg.append(u8"after ");
            msg.append(small_number_as_string(n_digits_read));
            msg.append(
                n_digits_read == 1 ? u8" hexadecimal digit (\""
                                   : u8" hexadecimal digits (\""
            );
            msg.append(
                cast_string_view<char8_t>(_string.substr(0, n_digits_read))
            );
            msg.append(
                n_digits_read == 1 ? u8"\") was read, the next character, "
                                   : u8"\") were read, the next character, "
            );
        }
        msg.append(make_hex_from_char<
                   true,
                   hex_padding::min_four,
                   str_prefix::unicode_plus>(_char32));
        const auto special = special_char_as_string<char32_t>(_char32);
        if (not special.has_value() || special->size() <= 2)
        {
            msg.append(u8" ('");
            msg.append(to_formatted_unicode_string<char8_t>(_char32));
            msg.append(u8"')");
        }
        msg.append(
            u8", is not a hexadecimal digit — hexadecimal digits must be "
            u8"inclusively between '0' and '9', 'a' and 'f', or 'A' and 'F'. "
            u8"As the "
            u8"escape sequence is invalid, it cannot be decoded, and the "
            u8"function was terminated."
        );
        return msg;
    }
    case invalid_unicode_after_conversion:
    {
        const size_t n_digits = _numeric_values[1];
        const auto [letter, sequence]
            = hex_escape_anchor(n_digits, n_digits, _string);
        const auto [units_as_hex, n_units]
            = u32string_as_code_units_hex(sequence, input_character_type());
        const u8string codepoint_as_hex = make_hex_from_char<
            true,
            hex_padding::min_four,
            str_prefix::unicode_plus>(_char32);
        const u8string_view output_name = utf_standard(_character_output_type);

        u8string            msg         = generic_begin_str<ArgType>(
            _numeric_values[2],
            units_as_hex,
            n_units,
            input_character_type(),
            string_type_arg
        );
        msg.append(u8" form the escape sequence '\\");
        msg.push_back(static_cast<char8_t>(letter));
        msg.append(cast_string_view<char8_t>(_string.substr(0, n_digits)));
        msg.append(u8"', which encodes the value ");
        msg.append(codepoint_as_hex);
        msg.append(u8". However, the output type is UTF-");
        msg.append(output_name);
        if (_character_output_type == character_type_enum::utf16_wchar)
        {
            msg.append(u8" (encoded as wchar_t)");
        }
        msg.append(
            u8", which can only encode values inclusively between U+0000 "
            u8"and U+10FFFF. As "
        );
        msg.append(codepoint_as_hex);
        msg.append(u8" falls outside this range, it cannot be encoded as UTF-");
        msg.append(output_name);
        msg.append(u8", and the function was terminated.");
        return msg;
    }
    case reading_hex_unable_to_extract_unicode:
    {
        const size_t n_digits_read     = _numeric_values[0];
        const size_t n_digits_required = _numeric_values[1];
        const size_t escape_pos        = _numeric_values[2];
        const size_t bad_unit_pos      = escape_pos + 2 + n_digits_read;
        const auto [letter, sequence]
            = hex_escape_anchor(n_digits_required, n_digits_read, _string);

        u8string msg = u8"The escape sequence '\\";
        msg.push_back(static_cast<char8_t>(letter));
        msg.append(u8"' beginning at the ");
        msg.append(positive_integer_to_placement(escape_pos + 1));
        msg.append(u8" code unit must be followed by exactly ");
        msg.append(small_number_as_string(n_digits_required));
        msg.append(u8" hexadecimal digits. However, ");
        if (n_digits_read == 0)
        {
            msg.append(u8"the character immediately following it could not be "
                       u8"decoded. ");
        }
        else
        {
            msg.append(u8"after ");
            msg.append(small_number_as_string(n_digits_read));
            msg.append(
                n_digits_read == 1 ? u8" hexadecimal digit (\""
                                   : u8" hexadecimal digits (\""
            );
            msg.append(
                cast_string_view<char8_t>(_string.substr(0, n_digits_read))
            );
            msg.append(
                n_digits_read == 1 ? u8"\") was read, the next character could "
                                     u8"not be decoded. "
                                   : u8"\") were read, the next character "
                                     u8"could not be decoded. "
            );
        }
        msg.append(_forward_scan_error.template message<ArgType>(
            bad_unit_pos, string_type_arg
        ));
        return msg;
    }
    case escape_char_then_unable_to_extract_unicode:
    {
        const size_t escape_pos   = _numeric_values[2];
        const size_t bad_unit_pos = escape_pos + 1; // backslash is one unit

        u8string     msg          = u8"The ";
        msg.append(positive_integer_to_placement(escape_pos + 1));
        msg.append(
            u8" code unit is a backslash, which begins an escape "
            u8"sequence. However, the character immediately following it "
            u8"could not be decoded. "
        );
        msg.append(_forward_scan_error.template message<ArgType>(
            bad_unit_pos, string_type_arg
        ));
        return msg;
    }
    case invalid_unicode_char:
        return _forward_scan_error.template message<ArgType>(
            _numeric_values[2], string_type_arg
        );
    case ascii_out_of_range:
    {
        const auto [units_as_hex, n_units] = u32string_as_code_units_hex(
            u32string_view(&_char32, 1), input_character_type()
        );
        const u8string codepoint_as_hex = make_hex_from_char<
            true,
            hex_padding::min_four,
            str_prefix::unicode_plus>(_char32);

        u8string msg = generic_begin_str<ArgType>(
            _numeric_values[2],
            units_as_hex,
            n_units,
            input_character_type(),
            string_type_arg
        );
        msg.append(n_units == 1 ? u8" encodes" : u8" encode");
        msg.append(u8" the Unicode scalar value ");
        msg.append(codepoint_as_hex);

        const auto special = special_char_as_string<char32_t>(_char32);
        if (not special.has_value() || special->size() <= 2)
        {
            msg.append(u8" ('");
            msg.append(to_formatted_unicode_string<char8_t>(_char32));
            msg.append(u8"')");
        }

        msg.append(u8". However, the output type can only encode valid ASCII "
                   u8"values — valid ASCII values are inclusively between "
                   u8"U+0000 and U+007F. As ");
        msg.append(codepoint_as_hex);
        msg.append(
            u8" falls outside this range, it cannot be encoded as ASCII, "
            u8"and the function was terminated."
        );
        return msg;
    }
    }
    return u8"";
}

constexpr from_formatted_string_error::error_code
    from_formatted_string_error::code() const noexcept
{
    return _code;
}

constexpr const forward_scan_unicode_error&
    from_formatted_string_error::get_forward_scan_error() const noexcept
{
    return _forward_scan_error;
}

constexpr const std::array<std::size_t, 3>&
    from_formatted_string_error::numeric_values() const noexcept
{
    return _numeric_values;
}

constexpr const std::string_view
    from_formatted_string_error::string() const noexcept
{
    return _string;
}

constexpr char32_t
    from_formatted_string_error::char32() const noexcept
{
    return _char32;
}

constexpr character_type_enum
    from_formatted_string_error::input_character_type() const noexcept
{
    return _forward_scan_error._basic_unicode_error.character_type();
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::u8string
    from_formatted_string_error::message(
        ItteratorType itt_begin_arg,
        ItteratorType itt_end_arg
    ) const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message_internal<string_arg>(make_pair(itt_begin_arg, itt_end_arg));
}

constexpr std::u8string
    from_formatted_string_error::message() const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message_internal<string_arg>(std::monostate{});
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::u8string
    from_formatted_string_error::message(
        ArgType str_arg
    ) const
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message_internal<string_arg>(str_arg);
}

template <typename CharT>
requires char_type_is_unicode_c<CharT>
constexpr std::u8string
    from_formatted_string_error::message(
        const CharT char_arg
    ) const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message_internal<string_arg>(basic_string<CharT>(1, char_arg));
}

template <typename Error_Type>
requires is_error_type_c<Error_Type>
constexpr unicode_bridge_exception<Error_Type>::unicode_bridge_exception(
    const Error_Type& error_arg
) noexcept
    : _error(error_arg)
{}

template <typename Error_Type>
requires is_error_type_c<Error_Type>
const char*
    unicode_bridge_exception<Error_Type>::what() const noexcept
{
    using namespace std;
    if (_what_cache.empty())
    {
        const u8string u8msg = _error.message();
        _what_cache          = cast_string_view<char>(u8msg);
    }
    return _what_cache.c_str();
}

template <typename Error_Type>
requires is_error_type_c<Error_Type>
constexpr const Error_Type&
    unicode_bridge_exception<Error_Type>::error() const noexcept
{
    return _error;
}

template <typename CharT>
requires char_type_is_unicode_c<CharT>
template <typename OutChar, typename Out>
requires (std::same_as<OutChar, char> || std::same_as<OutChar, wchar_t>)
         && std::output_iterator<Out, OutChar>
constexpr Out
    unicode_print<CharT>::write_to(
        Out out_arg
    ) const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    auto emit = [&](char32_t cp)
    {
        if (cp > char32_limit<char32_t>())
        {
            cp = U'\uFFFD';
        }
        out_arg = encode_char32<OutChar>(cp, out_arg);
    };

    constexpr bool same_encoding = same_as<OutChar, char>
                                       ? same_as<CharT, char8_t>
                                       : sizeof(CharT) == sizeof(OutChar);
    if constexpr (same_encoding)
    {
        return ranges::transform(
                   _str,
                   out_arg,
                   [](const CharT c)
                   {
                       return static_cast<OutChar>(c);
                   }
        ).out;
    }
    else if constexpr (sizeof(CharT) == 1)
    {
        for (auto it = _str.begin(), end = _str.end(); it != end;)
        {
            if (auto cp = next_char32_and_increment_iterator_no_error(it, end))
            {
                emit(cp.value());
            }
            else
            {
                emit(U'\uFFFD');
                ++it; // next_char32_and_increment_iterator_no_error doesn't
                      // advance on failure
            }
        }
        return out_arg;
    }
    else if constexpr (sizeof(CharT) == 2)
    {
        for (auto it = _str.begin(), end = _str.end(); it != end;)
        {
            const char16_t unit = static_cast<char16_t>(*it++);
            if (is_high_surrogate(unit) && it != end
                && is_low_surrogate(static_cast<char16_t>(*it)))
            {
                emit(decode_surrogate_pair(unit, static_cast<char16_t>(*it++)));
            }
            else
            {
                emit(unit); // BMP character or lone surrogate
            }
        }
        return out_arg;
    }
    else
    {
        for (const CharT c : _str)
        {
            emit(static_cast<char32_t>(c));
        }
        return out_arg;
    }
}

template <typename CharT>
requires char_type_is_unicode_c<CharT>
constexpr unicode_print<CharT>::unicode_print(
    const std::basic_string_view<CharT> str_arg
) noexcept
    : _str(str_arg)
{}

template <typename CharT>
requires char_type_is_unicode_c<CharT>
constexpr std::string
    unicode_print<CharT>::str() const
{
    std::string rv;
    write_to<char>(std::back_inserter(rv));
    return rv;
}

template <typename CharT>
requires char_type_is_unicode_c<CharT>
inline std::ostream&
    operator<<(
        std::ostream&               ostream_arg,
        const unicode_print<CharT>& u_print_arg
    )
{
    const auto iterator_var = u_print_arg.template write_to<char>(
        std::ostreambuf_iterator<char>(ostream_arg)
    );
    if (iterator_var.failed())
    {
        ostream_arg.setstate(std::ios_base::badbit);
    }
    return ostream_arg;
}

template <typename Arg_Type, typename String_Type>
requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_complete_ascii_string_arg_type_c<
             String_Type>
         && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<Arg_Type>
constexpr std::u8string
    ascii_to_unicode_error::message(
        const String_Type& str_arg
    ) const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    u8string msg;
    msg.append(u8"The ");
    msg.append(positive_integer_to_placement(_index + 1));
    msg.append(u8" character (");
    msg.append(
        make_hex_from_char<true, hex_padding::full_width, str_prefix::zero_x>(
            _character
        )
    );
    msg.append(u8") in the ASCII input ");
    if constexpr (not std::same_as<String_Type, std::monostate>)
    {
        msg.append(u8"(\"");
        auto [cutoff_left, cutoff_right, focused_str_view]
            = make_focused_string_info(str_arg, _index, 1)
                  .make_focused_string(str_arg);
        msg.append(cutoff_left ? u8"..." : u8"");
        msg.append(to_formatted_unicode_string<char8_t>(focused_str_view));
        msg.append(cutoff_right ? u8"..." : u8"");
        msg.append(u8"\") ");
    }
    msg.append(u8"passed to the function was found to be invalid ASCII. This "
               u8"function can only convert ASCII to Unicode — that is, "
               u8"character values inclusively between 0x00 and 0x7F. As ");
    msg.append(
        make_hex_from_char<true, hex_padding::full_width, str_prefix::zero_x>(
            _character
        )
    );
    msg.append(u8" falls outside this "
               u8"range, it cannot be converted to Unicode, and the function "
               u8"was terminated.");
    return msg;
}

constexpr ascii_to_unicode_error::ascii_to_unicode_error(
    const std::size_t index_arg,
    const char        character_arg
) noexcept
    : _character(character_arg), _index(index_arg)
{}

constexpr char
    ascii_to_unicode_error::get_character() const noexcept
{
    return _character;
}

constexpr std::size_t
    ascii_to_unicode_error::get_index() const noexcept
{
    return _index;
}

constexpr std::u8string
    ascii_to_unicode_error::message(
        const std::string_view str_arg
    ) const
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message<string_arg>(str_arg);
}

constexpr std::u8string
    ascii_to_unicode_error::message(
        const char char_arg
    ) const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message<string_arg, string_view>(string(1, char_arg));
}

constexpr std::u8string
    ascii_to_unicode_error::message() const
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message<forward_iterator_arg>(std::monostate{});
}

constexpr unicode_to_ascii_error::unicode_to_ascii_error(
    const unicode_to_ascii_error_code code_arg,
    const unicode_conversion_error&   error_arg
) noexcept
    : _code(code_arg), _error(error_arg)
{}

template <typename String_Type>
requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
    is_complete_unicode_string_arg_type_c<String_Type>
    constexpr std::u8string
    unicode_to_ascii_error::internal_message(
        String_Type str_arg
    ) const
{
    using enum unicode_to_ascii_error_code;
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    u8string msg;
    auto&    basic_error_data{
        _error._forward_scan_unicode_error._basic_unicode_error
    };
    auto has_special_encoding
        = special_char_as_string<char32_t>(basic_error_data._char32_character);
    auto print_func = [&]()
    {
        msg.append(u8" encode");
        msg.append(basic_error_data._auxillery_data == 1 ? u8"s" : u8"");
        msg.append(u8" the Unicode scalar value ");
        msg.append(make_hex_from_char<
                   true,
                   hex_padding::min_four,
                   str_prefix::unicode_plus>(basic_error_data._char32_character)
        );
        if (has_special_encoding.has_value() == false
            || has_special_encoding.value().size() <= 2)
        {
            msg.append(u8" ('");
            msg.append(to_formatted_unicode_string<char8_t>(
                basic_error_data._char32_character
            ));
            msg.append(u8"')");
        }
        msg.append(
            u8". However, this function converts Unicode to ASCII — valid "
            u8"ASCII values are inclusively between U+0000 and U+007F. As "
        );
        msg.append(make_hex_from_char<
                   true,
                   hex_padding::min_four,
                   str_prefix::unicode_plus>(basic_error_data._char32_character)
        );
        msg.append(u8" falls outside this range, it cannot be represented as "
                   "ASCII, and the function was terminated.");
    };
    switch (_code)
    {
    case non_ascii_character_found_from_utf8:
        msg.append(generic_begin_str<string_arg>(
            _error._character_index,
            chars_to_hex(
                basic_error_data._u8_code_points,
                basic_error_data._auxillery_data
            ),
            basic_error_data._auxillery_data,
            basic_error_data.character_type(),
            str_arg
        ));
        print_func();
        break;
    case non_ascii_character_found_from_utf16:
        msg.append(generic_begin_str<string_arg>(
            _error._character_index,
            chars_to_hex(
                basic_error_data._u16_code_points,
                basic_error_data._auxillery_data
            ),
            basic_error_data._auxillery_data,
            basic_error_data.character_type(),
            str_arg
        ));
        print_func();
        break;
    case non_ascii_character_found_from_utf32:
        msg.append(generic_begin_str<string_arg>(
            _error._character_index,
            chars_to_hex(
                std::array<char32_t, 1>{basic_error_data._char32_character},
                basic_error_data._auxillery_data
            ),
            basic_error_data._auxillery_data,
            basic_error_data.character_type(),
            str_arg
        ));
        print_func();
        break;
    case invalid_unicode_character:
        msg.append(_error.message<string_arg>(str_arg));
        break;
    }
    return msg;
}

constexpr unicode_to_ascii_error::unicode_to_ascii_error_code
    unicode_to_ascii_error::get_enum() const noexcept
{
    return _code;
}

constexpr const unicode_conversion_error&
    unicode_to_ascii_error::error() const noexcept
{
    return _error;
}

constexpr std::u8string
    unicode_to_ascii_error::message() const
{
    return internal_message(std::monostate{});
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::u8string
    unicode_to_ascii_error::message(
        ArgType str_arg
    ) const
{
    return internal_message(str_arg);
}

template <typename CharT>
requires char_type_is_unicode_c<CharT>
constexpr std::u8string
    unicode_to_ascii_error::message(
        const CharT char_arg
    ) const
{
    return internal_message<std::basic_string_view<CharT>>(
        std::basic_string<CharT>(1, char_arg)
    );
}

constexpr next_char32_error::next_char32_error(
    const next_char32_error_code      code_arg,
    const forward_scan_unicode_error& error_arg
) noexcept
    : _code(code_arg), _error(error_arg)
{}

template <typename Arg_Type, typename String_Type>
requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
    is_complete_unicode_string_arg_type_c<String_Type>
    constexpr std::u8string
    next_char32_error::message(
        const String_Type& str_arg
    ) const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using enum next_char32_error_code;
    u8string msg;
    switch (_code)
    {
    case unicode_error:
        msg.append(_error.message<Arg_Type>(0, str_arg));
        break;
    case iterator_end:
        msg.append(u8"The current iterator passed to the function was "
                   u8"equal to the "
                   u8"end iterator — "
                   u8"signifying that there were no more code units to "
                   u8"read, and the "
                   u8"function was terminated.");
        break;
    }
    return msg;
}

constexpr next_char32_error::next_char32_error_code
    next_char32_error::get_enum() const noexcept
{
    return _code;
}

constexpr const forward_scan_unicode_error&
    next_char32_error::error() const noexcept
{
    return _error;
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::u8string
    next_char32_error::message(
        ItteratorType itt_begin_arg,
        ItteratorType itt_end_arg
    ) const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message<forward_iterator_arg>(make_pair(itt_begin_arg, itt_end_arg));
}

constexpr std::u8string
    next_char32_error::message() const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return message<forward_iterator_arg>(std::monostate{});
}

constexpr prev_char32_error::prev_char32_error(
    const prev_char32_error_code code_arg,
    const basic_unicode_error&   basic_unicode_error_arg
) noexcept
    : _basic_unicode_error(basic_unicode_error_arg), _code(code_arg)
{}

template <typename String_Type>
requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
    is_complete_unicode_string_arg_type_c<String_Type>
    constexpr std::u8string
    prev_char32_error::message(
        const String_Type& string_type_arg
    ) const
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using enum prev_char32_error_code;
    u8string msg;
    switch (_code)
    {
    case base_unicode_error:
    {
        msg.append(_basic_unicode_error.internal_message<backward_iterator_arg>(
            0, string_type_arg
        ));
        break;
    }
    case no_valid_leading_byte_found:
        msg.append(generic_begin_str<backward_iterator_arg>(
            0,
            chars_to_hex(_basic_unicode_error.u8_code_points(), 4),
            4,
            _basic_unicode_error.character_type(),
            string_type_arg
        ));
        msg.append(
            u8" were scanned backwards. No "
            u8"valid leading byte was found — a valid UTF-8 leading byte "
            u8"must be "
            u8"in one of the following ranges: 0x00 to 0x7F (single-byte), "
            u8"0xC0 to 0xDF (two-byte), 0xE0 to 0xEF (three-byte), or 0xF0 "
            u8"to "
            u8"0xF7 (four-byte). As none of the four code units fall "
            u8"within "
            u8"any "
            u8"of these ranges, and the maximum number of continuation "
            u8"bytes "
            u8"was "
            u8"scanned, it was determined that these code units "
        );
        msg.append(ending_msg());
        break;
    case leading_byte_sequence_length_mismatch:
    {
        const size_t  n_continuation_found{_basic_unicode_error.auxillery_data()
        };
        const size_t  total_units{n_continuation_found + 1};
        const char8_t leading_byte{_basic_unicode_error.u8_code_points()[0]};
        const size_t expected_sequence_length{utf8_sequence_length(leading_byte)
        };
        const size_t expected_continuation{expected_sequence_length - 1};
        const bool   is_ascii{expected_sequence_length == 1};
        msg.append(generic_begin_str<backward_iterator_arg>(
            0,
            chars_to_hex(_basic_unicode_error.u8_code_points(), total_units),
            total_units,
            _basic_unicode_error.character_type(),
            string_type_arg
        ));
        msg.append(
            total_units == 1
                ? u8" is invalid. The code unit is "
                : u8" form an invalid sequence. The first code unit is "
        );
        if (is_ascii)
        {
            msg.append(u8"a single-byte ASCII character and should not be "
                       u8"succeeded by any continuation bytes — however, ");
            msg.append(small_number_as_string(n_continuation_found));
            msg.append(
                n_continuation_found == 1
                    ? u8" continuation byte was found succeeding it. As a "
                      u8"single-byte character cannot be part of a "
                      u8"multi-byte "
                      u8"sequence, these code units "
                    : u8" continuation bytes were found succeeding it. As "
                      u8"a "
                      u8"single-byte character cannot be part of a "
                      u8"multi-byte "
                      u8"sequence, these code units "
            );
            msg.append(ending_msg());
        }
        else
        {
            msg.append(u8"a valid leading byte indicating the start of a ");
            msg.append(small_number_as_string(expected_sequence_length));
            msg.append(u8"-byte sequence, requiring exactly ");
            msg.append(small_number_as_string(expected_continuation));
            msg.append(
                expected_continuation == 1 ? u8" continuation byte to succeed "
                                             u8"the leading byte. However, "
                                           : u8" continuation bytes to succeed "
                                             u8"the leading byte. However, "
            );
            if (n_continuation_found == 0)
            {
                msg.append(u8"no continuation bytes were found. ");
            }
            else
            {
                msg.append(
                    n_continuation_found < expected_continuation ? u8"only "
                                                                 : u8""
                );
                msg.append(small_number_as_string(n_continuation_found));
                msg.append(
                    n_continuation_found == 1
                        ? u8" continuation byte was found. "
                        : u8" continuation bytes were found. "
                );
            }
            msg.append(u8"Therefore, ");
            msg.append(
                n_continuation_found == 0 ? u8"this code unit "
                                          : u8"these code units "
            );
            msg.append(ending_msg());
        }
    }
    break;
    case invalid_utf8_byte:
    {
        const size_t  n_continuation_found{_basic_unicode_error.auxillery_data()
        };
        const size_t  total_units{n_continuation_found + 1};
        const char8_t invalid_byte{_basic_unicode_error.u8_code_points()[0]};
        msg.append(generic_begin_str<backward_iterator_arg>(
            0,
            chars_to_hex(_basic_unicode_error.u8_code_points(), total_units),
            total_units,
            _basic_unicode_error.character_type(),
            string_type_arg
        ));
        if (total_units == 1)
        {
            msg.append(u8" was found to be invalid — ");
        }
        else
        {
            msg.append(u8" were found to be invalid. "
                       u8"After finding ");
            msg.append(small_number_as_string(n_continuation_found));
            msg.append(
                n_continuation_found == 1
                    ? u8" continuation byte, the next code unit ("
                    : u8" continuation bytes, the next code unit ("
            );
            msg.append(make_hex_from_char<
                       true,
                       hex_padding::full_width,
                       str_prefix::zero_x>(invalid_byte));
            msg.append(u8") was found to be invalid — ");
        }
        msg.append(
            u8"a valid UTF-8 byte must be in one of the following ranges: "
            u8"0x00 to 0x7F (single-byte leading byte), 0x80 to 0xBF "
            u8"(continuation byte), 0xC0 to 0xDF (two-byte leading byte), "
            u8"0xE0 to 0xEF (three-byte leading byte), or 0xF0 to 0xF7 "
            u8"(four-byte leading byte). As "
        );
        msg.append(make_hex_from_char<
                   true,
                   hex_padding::full_width,
                   str_prefix::zero_x>(invalid_byte));
        msg.append(
            u8" falls outside all of these ranges, it cannot appear in a "
            u8"valid UTF-8 sequence, and the function was terminated."
        );
    }
    break;
    case iterator_begin_reached_before_leading_byte:
    {
        const size_t n_continuation_found{_basic_unicode_error.auxillery_data()
        };
        msg.append(generic_begin_str<backward_iterator_arg>(
            0,
            chars_to_hex(
                _basic_unicode_error.u8_code_points(), n_continuation_found
            ),
            n_continuation_found,
            _basic_unicode_error.character_type(),
            string_type_arg
        ));
        msg.append(
            n_continuation_found == 1 ? u8" was scanned backwards. "
                                      : u8" were scanned backwards. "
        );
        msg.append(
            n_continuation_found == 1 ? u8"It is a continuation byte, but "
                                      : u8"They are continuation bytes, but "
        );
        msg.append(
            u8"the beginning of the input was reached before a valid "
            u8"leading "
            u8"byte was found. A valid UTF-8 leading byte must be in one "
            u8"of the "
            u8"following ranges: 0x00 to 0x7F (single-byte), 0xC0 to 0xDF "
            u8"(two-byte), 0xE0 to 0xEF (three-byte), or 0xF0 to 0xF7 "
            u8"(four-byte). As the input ends before such a byte is found, "
        );
        msg.append(
            n_continuation_found == 1 ? u8"this code unit "
                                      : u8"these code units "
        );
        msg.append(ending_msg());
    }
    break;
    case low_surrogate_then_start_of_stream:
    {
        msg.append(generic_begin_str<backward_iterator_arg>(
            0,
            chars_to_hex(_basic_unicode_error.u16_code_points(), 1),
            1,
            _basic_unicode_error.character_type(),
            string_type_arg
        ));
        msg.append(
            u8" is a low surrogate. Low surrogates "
            u8"must always be preceded "
            u8"by a high surrogate (inclusively between 0xD800 and 0xDBFF) "
            u8"as "
            u8"the second part of a surrogate pair. However, this low "
            u8"surrogate "
            u8"was found at the start of the stream — no preceding code "
            u8"unit "
            u8"exists. As it cannot be the second part of a surrogate "
            u8"pair, it "
        );
        msg.append(ending_msg());
    }
    break;
    case low_surrogate_not_preceded_by_high_surrogate:
    {
        msg.append(generic_begin_str<backward_iterator_arg>(
            0,
            chars_to_hex(_basic_unicode_error.u16_code_points(), 2),
            2,
            _basic_unicode_error.character_type(),
            string_type_arg
        ));
        msg.append(u8" form the end of a surrogate "
                   u8"pair. The second code unit (");
        msg.append(make_hex_from_char<
                   true,
                   hex_padding::full_width,
                   str_prefix::zero_x>(_basic_unicode_error.u16_code_points()[1]
        ));
        msg.append(u8") is a low surrogate, which must be preceded by a high "
                   u8"surrogate inclusively between 0xD800 and 0xDBFF. "
                   u8"However, the first code unit (");
        msg.append(make_hex_from_char<
                   true,
                   hex_padding::full_width,
                   str_prefix::zero_x>(_basic_unicode_error.u16_code_points()[0]
        ));
        msg.append(u8") falls outside this range, and therefore the two code "
                   u8"units ");
        msg.append(ending_msg());
        break;
    }
    case unexpected_high_surrogate:
    {
        msg.append(generic_begin_str<backward_iterator_arg>(
            0,
            chars_to_hex(_basic_unicode_error.u16_code_points(), 1),
            1,
            _basic_unicode_error.character_type(),
            string_type_arg
        ));
        msg.append(u8" is a high surrogate. When scanned forwards, high "
                   u8"surrogates must always be followed by a low surrogate "
                   u8"(inclusively between 0xDC00 and 0xDFFF). This high "
                   u8"surrogate was encountered while scanning "
                   u8"backwards, and no low surrogate was previously "
                   u8"encountered. Therefore, it is "
                   u8"not part of a surrogate pair, and ");
        msg.append(ending_msg());
        break;
    }
    case iterator_end:
        msg.append(
            u8"The current iterator passed to the function was equal to the "
            u8"begin iterator — signifying that there were no more code units "
            u8"to read before it, and the function was terminated."
        );
        break;
    }
    return msg;
}

constexpr prev_char32_error::prev_char32_error_code
    prev_char32_error::get_enum() const noexcept
{
    return _code;
}

constexpr const basic_unicode_error&
    prev_char32_error::error() const noexcept
{
    return _basic_unicode_error;
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::u8string
    prev_char32_error::message(
        ItteratorType itt_end_arg,
        ItteratorType itt_begin_arg
    ) const
{
    using namespace std;
    return message(make_pair(itt_end_arg, itt_begin_arg));
}

constexpr std::u8string
    prev_char32_error::message() const
{
    using namespace std;
    return message(std::monostate{});
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr unicode_to_ascii_result<std::string>
    convert_unicode_to_ascii(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return run_append<string>(
        [&](auto& output_arg)
        {
            return convert_unicode_to_ascii_append(str_arg, output_arg);
        }
    );
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::optional<unicode_to_ascii_error>
    convert_unicode_to_ascii_append(
        ArgType      str_arg,
        std::string& str_to_append_to_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using CharT = char_type_of_t<ArgType>;
    basic_string_view<CharT> sv(str_arg);
    auto                     string_iterator     = sv.begin();
    auto                     string_iterator_end = sv.end();
    auto                     str_inserter(back_inserter(str_to_append_to_arg));
    size_t                   chars_written{0};
    for (size_t idx{0}; string_iterator != string_iterator_end; ++idx)
    {
        const auto character{*string_iterator};
        // Do this as quicker than finding error. Error handling runs
        // through slower next_char32_t_and_increment_iterator.
        if (is_valid_ascii(character))
        {
            str_inserter = static_cast<char>(character);
            ++string_iterator;
            ++chars_written;
        }
        else
        {
            // Gets the char32_t. There is some redundancy in using this
            // function (there are checks for ascii in next_char32_t)
            // however as this is not the "hot path" we don't think it
            // really matters.
            const auto character_res{forward_scan_for_next_char32<true, CharT>(
                string_iterator, string_iterator_end
            )};
            if (character_res.has_value())
            {
                if constexpr (same_as<CharT, char8_t>)
                {
                    return make_optional(
                        unicode_to_ascii_error_factory::
                            non_ascii_character_found_from_utf8(
                                character_res.value().first,
                                u8_units_to_arr(
                                    string_iterator,
                                    character_res.value().second
                                ),
                                idx,
                                static_cast<uint8_t>(
                                    character_res.value().second
                                ),
                                chars_written
                            )
                    );
                }
                else if constexpr (same_as<CharT, char16_t>
                                   || ( wchar_is_16_bit
                                        && same_as<CharT, wchar_t> ) )
                {
                    array<char16_t, 2> u16_chars
                        = {*string_iterator,
                           (character_res.value().second > 1)
                               ? *(string_iterator + 1)
                               : zero<CharT>()};
                    return make_optional(
                        unicode_to_ascii_error_factory::
                            non_ascii_character_found_from_utf16(
                                character_res.value().first,
                                u16_chars,
                                idx,
                                character_res.value().second,
                                same_as<CharT, wchar_t>,
                                chars_written
                            )
                    );
                }
                else if constexpr (same_as<CharT, char32_t>
                                   || ( wchar_is_32_bit
                                        && same_as<CharT, wchar_t> ) )
                {
                    return make_optional(
                        unicode_to_ascii_error_factory::
                            non_ascii_character_found_from_utf32(
                                character_res.value().first,
                                idx,
                                same_as<CharT, wchar_t>,
                                chars_written
                            )
                    );
                }
            }
            else
            {
                return make_optional(
                    unicode_to_ascii_error_factory::invalid_unicode_character(
                        idx, character_res.error(), chars_written
                    )
                );
            }
        }
    }
    return std::nullopt;
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::optional<std::string>
    convert_unicode_to_ascii_no_error(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return to_optional(convert_unicode_to_ascii(str_arg));
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::optional<std::size_t>
    convert_unicode_to_ascii_append_no_error(
        ArgType      str_arg,
        std::string& str_to_append_to_arg
    ) noexcept
{
    using namespace std;
    auto result
        = convert_unicode_to_ascii_append(str_arg, str_to_append_to_arg);
    return result.has_value()
               ? make_optional(result.value().error().partial_output_size())
               : nullopt;
}

template <typename InputChar>
requires char_type_is_unicode_c<InputChar>
constexpr unicode_to_ascii_result<std::string>
    convert_unicode_to_ascii(
        const InputChar char_arg
    ) noexcept
{
    using namespace std;
    return convert_unicode_to_ascii(basic_string_view<InputChar>(&char_arg, 1));
}

template <typename InputChar>
requires char_type_is_unicode_c<InputChar>
constexpr std::optional<unicode_to_ascii_error>
    convert_unicode_to_ascii_append(
        const InputChar char_arg,
        std::string&    str_to_append_to_arg
    ) noexcept
{
    using namespace std;
    return convert_unicode_to_ascii_append(
        basic_string_view<InputChar>(&char_arg, 1), str_to_append_to_arg
    );
}

template <typename InputChar>
requires char_type_is_unicode_c<InputChar>
constexpr std::optional<std::string>
    convert_unicode_to_ascii_no_error(
        const InputChar char_arg
    ) noexcept
{
    using namespace std;
    return convert_unicode_to_ascii_no_error(
        basic_string_view<InputChar>(&char_arg, 1)
    );
}

template <typename InputChar>
requires char_type_is_unicode_c<InputChar>
constexpr std::optional<std::size_t>
    convert_unicode_to_ascii_append_no_error(
        const InputChar char_arg,
        std::string&    str_to_append_to_arg
    ) noexcept
{
    using namespace std;
    return convert_unicode_to_ascii_append_no_error(
        basic_string_view<InputChar>(&char_arg, 1), str_to_append_to_arg
    );
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::string
    convert_unicode_to_ascii_with_exception(
        ArgType str_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_if_error<string, unicode_to_ascii_error>(
        convert_unicode_to_ascii(str_arg)
    );
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr void
    convert_unicode_to_ascii_append_with_exception(
        ArgType      str_arg,
        std::string& str_to_append_to_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_no_return_value<unicode_to_ascii_error>(
        convert_unicode_to_ascii_append(str_arg, str_to_append_to_arg)
    );
}

template <typename InputChar>
requires char_type_is_unicode_c<InputChar>
constexpr std::string
    convert_unicode_to_ascii_with_exception(
        const InputChar char_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_if_error<string, unicode_to_ascii_error>(
        convert_unicode_to_ascii(char_arg)
    );
}

template <typename InputChar>
requires char_type_is_unicode_c<InputChar>
constexpr void
    convert_unicode_to_ascii_append_with_exception(
        const InputChar char_arg,
        std::string&    str_to_append_to_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    throw_no_return_value<unicode_to_ascii_error>(
        convert_unicode_to_ascii_append(char_arg, str_to_append_to_arg)
    );
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && std::convertible_to<ArgType, std::string_view>
constexpr ascii_to_unicode_result<std::basic_string<OutputChar>>
    convert_ascii_to_unicode(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return run_append<basic_string<OutputChar>>(
        [&](auto& output_arg)
        {
            return convert_ascii_to_unicode_append(str_arg, output_arg);
        }
    );
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && std::convertible_to<ArgType, std::string_view>
constexpr std::optional<ascii_to_unicode_error>
    convert_ascii_to_unicode_append(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept

{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using itt                = typename string_view::const_iterator;
    using U                  = char_type_of_t<ArgType>;
    auto sv                  = basic_string_view<U>(str_arg);
    itt  string_iterator     = sv.begin();
    itt  string_iterator_end = sv.end();
    auto output_string_inserter(back_inserter(output_arg));
    for (size_t idx{0}; string_iterator != string_iterator_end; ++idx)
    {
        const char character{*string_iterator};
        if (not is_valid_ascii(character))
        {
            return make_optional(ascii_to_unicode_error(idx, character));
        }
        else
        {
            output_string_inserter = static_cast<OutputChar>(character);
            ++string_iterator;
        }
    }
    return std::nullopt;
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && std::convertible_to<ArgType, std::string_view>
constexpr std::optional<std::basic_string<OutputChar>>
    convert_ascii_to_unicode_no_error(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return to_optional(convert_ascii_to_unicode<OutputChar>(str_arg));
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && std::convertible_to<ArgType, std::string_view>
constexpr std::optional<std::size_t>
    convert_ascii_to_unicode_append_no_error(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    auto res = convert_ascii_to_unicode_append<OutputChar>(str_arg, output_arg);
    return (res.has_value()) ? make_optional(res.value().get_index()) : nullopt;
}

template <typename OutputChar>
requires char_type_is_unicode_c<OutputChar>
constexpr ascii_to_unicode_result<std::basic_string<OutputChar>>
    convert_ascii_to_unicode(
        const char char_arg
    ) noexcept
{
    using namespace std;
    return convert_ascii_to_unicode<OutputChar>(
        basic_string_view<char>(&char_arg, 1)
    );
}

template <typename OutputChar>
requires char_type_is_unicode_c<OutputChar>
constexpr std::optional<ascii_to_unicode_error>
    convert_ascii_to_unicode_append(
        const char                     char_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept
{
    using namespace std;
    return convert_ascii_to_unicode_append(
        basic_string_view<char>(&char_arg, 1), output_arg
    );
}

template <typename OutputChar>
requires char_type_is_unicode_c<OutputChar>
constexpr std::optional<std::basic_string<OutputChar>>
    convert_ascii_to_unicode_no_error(
        const char char_arg
    ) noexcept
{
    using namespace std;
    return convert_ascii_to_unicode_no_error<OutputChar>(
        basic_string_view<char>(&char_arg, 1)
    );
}

template <typename OutputChar>
requires char_type_is_unicode_c<OutputChar>
constexpr std::optional<std::size_t>
    convert_ascii_to_unicode_append_no_error(
        const char                     char_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept
{
    using namespace std;
    return convert_ascii_to_unicode_append_no_error(
        basic_string_view<char>(&char_arg, 1), output_arg
    );
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && std::convertible_to<ArgType, std::string_view>
constexpr std::basic_string<OutputChar>
    convert_ascii_to_unicode_with_exception(
        ArgType str_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_if_error<basic_string<OutputChar>, ascii_to_unicode_error>(
        convert_ascii_to_unicode<OutputChar>(str_arg)
    );
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && std::convertible_to<ArgType, std::string_view>
constexpr void
    convert_ascii_to_unicode_append_with_exception(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    throw_no_return_value<ascii_to_unicode_error>(
        convert_ascii_to_unicode_append(str_arg, output_arg)
    );
}

template <typename OutputChar>
requires char_type_is_unicode_c<OutputChar>
constexpr std::basic_string<OutputChar>
    convert_ascii_to_unicode_with_exception(
        const char char_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_if_error<basic_string<OutputChar>, ascii_to_unicode_error>(
        convert_ascii_to_unicode<OutputChar>(char_arg)
    );
}

template <typename OutputChar>
requires char_type_is_unicode_c<OutputChar>
constexpr void
    convert_ascii_to_unicode_append_with_exception(
        const char                     char_arg,
        std::basic_string<OutputChar>& output_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    throw_no_return_value<ascii_to_unicode_error>(
        convert_ascii_to_unicode_append(char_arg, output_arg)
    );
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr unicode_conversion_result<std::basic_string<OutputChar>>
    unicode_conversion(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return run_append<basic_string<OutputChar>>(
        [&](auto& output_arg)
        {
            return unicode_conversion_append(str_arg, output_arg);
        }
    );
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::optional<unicode_conversion_error>
    unicode_conversion_append(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using InputChar = char_type_of_t<ArgType>;
    basic_string_view<InputChar> sv(str_arg);
    auto                         begin_str     = std::begin(sv);
    auto                         end_str       = std::end(sv);
    auto                         current_itt   = begin_str;
    size_t                       chars_written = 0;
    while (current_itt != end_str)
    {
        auto next_char32 = forward_scan_for_next_char32<true, InputChar>(
            current_itt, end_str
        );
        if (next_char32.has_value())
        {
            current_itt    += next_char32.value().second;
            auto character  = next_char32.value().first;
            chars_written  += add_char_to_unicode_string(character, output_arg);
        }
        else
        {
            return make_optional(unicode_conversion_error(
                std::distance(begin_str, current_itt),
                next_char32.error(),
                chars_written
            ));
        }
    }
    return std::nullopt;
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::optional<std::basic_string<OutputChar>>
    unicode_conversion_no_error(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return to_optional(unicode_conversion<OutputChar>(str_arg));
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::optional<std::size_t>
    unicode_conversion_append_no_error(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept
{
    using namespace std;
    auto result = unicode_conversion_append(str_arg, output_arg);
    return result.has_value()
               ? make_optional(result.value().partial_output_size())
               : nullopt;
}

template <typename OutputChar, typename InputChar>
requires char_type_is_unicode_c<OutputChar> && char_type_is_unicode_c<InputChar>
constexpr unicode_conversion_result<std::basic_string<OutputChar>>
    unicode_conversion(
        const InputChar char_arg
    ) noexcept
{
    using namespace std;
    return unicode_conversion<OutputChar>(
        basic_string_view<InputChar>(&char_arg, 1)
    );
}

template <typename OutputChar, typename InputChar>
requires char_type_is_unicode_c<OutputChar> && char_type_is_unicode_c<InputChar>
constexpr std::optional<unicode_conversion_error>
    unicode_conversion_append(
        const InputChar                char_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept
{
    using namespace std;
    return unicode_conversion_append(
        basic_string_view<InputChar>(&char_arg, 1), output_arg
    );
}

template <typename OutputChar, typename InputChar>
requires char_type_is_unicode_c<OutputChar> && char_type_is_unicode_c<InputChar>
constexpr std::optional<std::basic_string<OutputChar>>
    unicode_conversion_no_error(
        const InputChar char_arg
    ) noexcept
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return to_optional(unicode_conversion<OutputChar>(char_arg));
}

template <typename OutputChar, typename InputChar>
requires char_type_is_unicode_c<OutputChar> && char_type_is_unicode_c<InputChar>
constexpr std::optional<std::size_t>
    unicode_conversion_append_no_error(
        const InputChar                char_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept
{
    using namespace std;
    auto result = unicode_conversion_append(char_arg, output_arg);
    return result.has_value()
               ? make_optional(result.value().partial_output_size())
               : nullopt;
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::basic_string<OutputChar>
    unicode_conversion_with_exception(
        ArgType str_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_if_error<basic_string<OutputChar>, unicode_conversion_error>(
        unicode_conversion<OutputChar>(str_arg)
    );
}

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr void
    unicode_conversion_append_with_exception(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    throw_no_return_value<unicode_conversion_error>(
        unicode_conversion_append(str_arg, output_arg)
    );
}

template <typename OutputChar, typename InputChar>
requires char_type_is_unicode_c<OutputChar> && char_type_is_unicode_c<InputChar>
constexpr std::basic_string<OutputChar>
    unicode_conversion_with_exception(
        const InputChar char_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_if_error<basic_string<OutputChar>, unicode_conversion_error>(
        unicode_conversion<OutputChar>(char_arg)
    );
}

template <typename OutputChar, typename InputChar>
requires char_type_is_unicode_c<OutputChar> && char_type_is_unicode_c<InputChar>
constexpr void
    unicode_conversion_append_with_exception(
        const InputChar                char_arg,
        std::basic_string<OutputChar>& output_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    throw_no_return_value<unicode_conversion_error>(
        unicode_conversion_append(char_arg, output_arg)
    );
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr bool
    is_valid_unicode(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using InputChar = char_type_of_t<ArgType>;
    auto str_as_sv  = basic_string_view<InputChar>(str_arg);
    return validate_unicode(str_arg) == str_as_sv.size();
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::size_t
    validate_unicode(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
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
            if (leading_byte <= internal::ascii_limit<InputChar>())
            {
                length = 1;
            }
            else
            {
                length = internal::utf8_sequence_length(leading_byte);
                // A length of 0 means its unrecognised leading byte.
                // A lone continuation byte, C0 (1100'0000) or C1 (both only
                // ever overlong), or beyond F4 (1111'0100) (would create
                // something beyond U+10FFFF).
                if (length == 0 || leading_byte == 0b1100'0000
                    || leading_byte == 0b1100'0001
                    || leading_byte > 0b1111'0100)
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
                        = byte_idx == 1
                              ? (byte_var >= low && byte_var <= high)
                              : internal::is_utf8_continuation_byte(byte_var);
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
    else if constexpr (same_as<InputChar, char16_t>
                       || internal::is_wchar_and_16_bit_c<InputChar>)
    {
        while (idx < size)
        {
            // Convert wchar_t into char16_t.
            const char16_t unit   = static_cast<char16_t>(str_as_sv[idx]);
            size_t         length = 1;
            if (internal::is_surrogate(unit))
            {
                if (not internal::is_high_surrogate(unit))
                {
                    // Low surrogate should not be on own
                    return idx;
                }
                if (idx + 1 >= size)
                {
                    // No high surrogate following low surrogate.
                    return idx;
                }
                const char16_t next_char
                    = static_cast<char16_t>(str_as_sv[idx + 1]);
                if (not internal::is_low_surrogate(next_char))
                {
                    // Must be high surrogate following low surrogate.
                    return idx;
                }
                length = 2;
            }
            idx += length;
        }
        return size;
    }
    else if constexpr (same_as<InputChar, char32_t>
                       || internal::is_wchar_and_32_bit_c<InputChar>)
    {
        while (idx < size)
        {
            const char32_t char_var = static_cast<char32_t>(str_as_sv[idx]);
            if (internal::is_invalid_char32(char_var))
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
            InputChar, "validate_unicode invalid for this character type"
        );
    }
}

template <typename ArgType>
requires char_type_is_unicode_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::size_t
    count_chars(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using InputChar  = char_type_of_t<ArgType>;
    auto   str_as_sv = basic_string_view<InputChar>(str_arg);
    if constexpr (same_as<InputChar, char8_t>)
    {
        size_t count = 0;
        for (const char8_t byte : str_as_sv)
        {
            count += internal::is_utf8_continuation_byte(byte) ? 0 : 1;
        }
        return count;
    }
    else if constexpr (same_as<InputChar, char16_t>
                       || internal::is_wchar_and_16_bit_c<InputChar>)
    {
        size_t count = 0;
        for (const auto& char_var : str_as_sv)
        {
            const char16_t var_as_u16  = static_cast<char16_t>(char_var);
            count += internal::is_low_surrogate(var_as_u16) ? 0 : 1;
        }
        return count;
    }
    else if constexpr (same_as<InputChar, char32_t>
                       || internal::is_wchar_and_32_bit_c<InputChar>)
    {
        return str_as_sv.size();
    }
    else
    {
        UNICODE_BRIDGE_STATIC_ASSERT(
            InputChar, "validate_unicode invalid for this character type"
        );
    }
}

template <typename InputChar>
requires char_type_is_unicode_c<InputChar>
constexpr bool
    is_valid_unicode(
        const InputChar char_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    if constexpr (same_as<InputChar, char8_t>)
    {
        return is_valid_ascii(char_arg);
    }
    else if constexpr (same_as<InputChar, char16_t>
                       || is_wchar_and_16_bit_c<InputChar>)
    {
        return not (is_surrogate(char_arg));
    }
    else if constexpr (same_as<InputChar, char32_t>
                       || is_wchar_and_32_bit_c<InputChar>)
    {
        return not is_invalid_char32(char_arg);
    }
    else
    {
        UNICODE_BRIDGE_STATIC_ASSERT(
            InputChar, "is_valid_unicode invalid for this character type"
        );
    }
}

template <typename ArgType>
requires is_char_type_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr bool
    is_valid_ascii(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using InputChar = char_type_of_t<ArgType>;
    const auto sv   = basic_string_view<InputChar>(str_arg);
    for (const auto& character : sv)
    {
        if (not is_valid_ascii(character))
        {
            return false;
        }
    }
    return true;
}

template <typename InputChar>
requires is_char_type_c<InputChar>
constexpr bool
    is_valid_ascii(
        const InputChar char_arg
    ) noexcept
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    if constexpr (std::signed_integral<InputChar>)
    {
        return char_arg >= 0 && char_arg <= ascii_limit<InputChar>();
    }
    else
    {
        return char_arg <= ascii_limit<InputChar>();
    }
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr next_char32_result<std::pair<char32_t, std::size_t>>
    next_char32(
        const ItteratorType iterator_arg,
        const ItteratorType itt_end_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using CharT = std::iter_value_t<ItteratorType>;
    return next_char32_internal_with_iterator_checking<
        true,
        ItteratorType,
        CharT>(iterator_arg, itt_end_arg);
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::optional<std::pair<char32_t, std::size_t>>
    next_char32_no_error(
        const ItteratorType iterator_arg,
        const ItteratorType itt_end_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using CharT = std::iter_value_t<ItteratorType>;
    return next_char32_internal_with_iterator_checking<
        false,
        ItteratorType,
        CharT>(iterator_arg, itt_end_arg);
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr next_char32_result<char32_t>
    next_char32_and_increment_iterator(
        ItteratorType&      iterator_arg,
        const ItteratorType itt_end_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using CharT = std::iterator_traits<ItteratorType>::value_type;
    return next_char32_and_increment_iterator<true, ItteratorType, CharT>(
        iterator_arg, itt_end_arg
    );
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::optional<char32_t>
    next_char32_and_increment_iterator_no_error(
        ItteratorType&      iterator_arg,
        const ItteratorType itt_end_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using CharT = std::iterator_traits<ItteratorType>::value_type;
    return next_char32_and_increment_iterator<false, ItteratorType, CharT>(
        iterator_arg, itt_end_arg
    );
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::pair<char32_t, std::size_t>
    next_char32_with_exception(
        const ItteratorType iterator_arg,
        const ItteratorType itt_end_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_if_error<pair<char32_t, size_t>, next_char32_error>(
        next_char32(iterator_arg, itt_end_arg)
    );
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr char32_t
    next_char32_and_increment_iterator_with_exception(
        ItteratorType&      iterator_arg,
        const ItteratorType itt_end_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_if_error<char32_t, next_char32_error>(
        next_char32_and_increment_iterator(iterator_arg, itt_end_arg)
    );
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr prev_char32_result<std::pair<char32_t, std::size_t>>
    prev_char32(
        const ItteratorType iterator_arg,
        const ItteratorType itt_start_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using CharT = std::iter_value_t<ItteratorType>;
    return prev_char32_internal_with_iterator_checking<
        true,
        ItteratorType,
        CharT>(iterator_arg, itt_start_arg);
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::optional<std::pair<char32_t, std::size_t>>
    prev_char32_no_error(
        const ItteratorType iterator_arg,
        const ItteratorType itt_start_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using CharT = std::iter_value_t<ItteratorType>;
    return prev_char32_internal_with_iterator_checking<
        false,
        ItteratorType,
        CharT>(iterator_arg, itt_start_arg);
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr prev_char32_result<char32_t>
    prev_char32_and_decrement_iterator(
        ItteratorType&      iterator_arg,
        const ItteratorType itt_start_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using CharT = std::iterator_traits<ItteratorType>::value_type;
    return prev_char32_and_decrement_iterator<true, ItteratorType, CharT>(
        iterator_arg, itt_start_arg
    );
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::optional<char32_t>
    prev_char32_and_decrement_iterator_no_error(
        ItteratorType&      iterator_arg,
        const ItteratorType itt_start_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using CharT = std::iterator_traits<ItteratorType>::value_type;
    return prev_char32_and_decrement_iterator<false, ItteratorType, CharT>(
        iterator_arg, itt_start_arg
    );
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr std::pair<char32_t, std::size_t>
    prev_char32_with_exception(
        const ItteratorType iterator_arg,
        const ItteratorType itt_start_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_if_error<pair<char32_t, size_t>, prev_char32_error>(
        prev_char32(iterator_arg, itt_start_arg)
    );
}

template <typename ItteratorType>
requires char_type_is_unicode_c<
    typename std::iterator_traits<ItteratorType>::value_type>
constexpr char32_t
    prev_char32_and_decrement_iterator_with_exception(
        ItteratorType&      iterator_arg,
        const ItteratorType itt_start_arg
    )
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return throw_if_error<char32_t, prev_char32_error>(
        prev_char32_and_decrement_iterator<ItteratorType>(
            iterator_arg, itt_start_arg
        )
    );
}

template <typename OutputChar, typename ArgType>
requires is_char_type_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
         && is_char_type_c<OutputChar>
constexpr std::basic_string<OutputChar>
    to_formatted_unicode_string(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using InputChar                            = char_type_of_t<ArgType>;
    constexpr auto                     padding = same_as<char, InputChar>
                                                     ? hex_padding::exactly_two
                                                     : hex_padding::value_based;
    constexpr auto                     prefix  = same_as<char, InputChar>
                                                     ? str_prefix::slash_x
                                                     : str_prefix::arg_dependant;
    const basic_string_view<InputChar> sv(str_arg);
    basic_string<OutputChar>           return_value{};

    auto                               append_escaped = [&](const auto char_arg)
    {
        append_ascii(
            return_value, make_hex_from_char<true, padding, prefix>(char_arg)
        );
    };
    auto append_char = [&](const char32_t char_arg)
    {
        if (auto special_char
            = special_char_as_string<InputChar, padding, prefix>(char_arg))
        {
            append_ascii(return_value, special_char.value());
            return;
        }
        if constexpr (same_as<OutputChar, char>)
        {
            if (char_arg > ascii_limit<char32_t>())
            {
                append_escaped(char_arg);
            }
            else
            {
                append_ascii(return_value, char_arg);
            }
        }
        else
        {
            add_char_to_unicode_string(char_arg, return_value);
        }
    };
    for (auto itt_var = sv.begin(), end_const = sv.end(); itt_var != end_const;)
    {
        if constexpr (same_as<InputChar, char>)
        {
            append_char(static_cast<unsigned char>(*itt_var));
            ++itt_var;
        }
        else if (auto next_char_opt
                 = next_char32_and_increment_iterator_no_error(
                     itt_var, end_const
                 );
                 next_char_opt.has_value())
        {
            append_char(next_char_opt.value());
        }
        else
        {
            append_escaped(*itt_var); // invalid unit, emitted raw
            ++itt_var;
        }
    }
    return return_value;
}

template <typename OutputChar, typename InputChar>
requires is_char_type_c<OutputChar> && is_char_type_c<InputChar>
constexpr std::basic_string<OutputChar>
    to_formatted_unicode_string(
        const InputChar char_arg
    ) noexcept
{
    using namespace std;
    return to_formatted_unicode_string<OutputChar>(
        basic_string_view<InputChar>(&char_arg, 1)
    );
}

template <typename OutputChar, typename ArgType>
requires is_char_type_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
         && is_char_type_c<OutputChar>
constexpr std::optional<std::basic_string<OutputChar>>
    from_formatted_unicode_string_no_error(
        ArgType str_arg
    ) noexcept
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return from_formatted_unicode_string_internal<false, OutputChar>(str_arg);
}

template <typename OutputChar, typename ArgType>
requires is_char_type_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
         && is_char_type_c<OutputChar>
constexpr std::
    expected<std::basic_string<OutputChar>, from_formatted_string_error>
    from_formatted_unicode_string(
        ArgType str_arg
    ) noexcept
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return from_formatted_unicode_string_internal<true, OutputChar>(str_arg);
}

template <typename OutputChar, typename ItteratorType>
requires char_type_is_unicode_c<
             typename std::iterator_traits<ItteratorType>::value_type>
         && is_char_type_c<OutputChar>
constexpr std::expected<
    std::pair<std::basic_string<OutputChar>, ItteratorType>,
    from_formatted_string_error>
    next_formatted_unicode_char(
        const ItteratorType iterator_arg,
        const ItteratorType itt_end_arg
    ) noexcept
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return next_formatted_unicode_char_internal<true, OutputChar>(
        0, iterator_arg, itt_end_arg
    );
}

template <typename OutputChar, typename ItteratorType>
requires char_type_is_unicode_c<
             typename std::iterator_traits<ItteratorType>::value_type>
         && is_char_type_c<OutputChar>
constexpr std::optional<std::pair<std::basic_string<OutputChar>, ItteratorType>>
    next_formatted_unicode_char_no_error(
        const ItteratorType iterator_arg,
        const ItteratorType itt_end_arg
    ) noexcept
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    return next_formatted_unicode_char_internal<false, OutputChar>(
        0, iterator_arg, itt_end_arg
    );
}

template <typename OutputChar, typename InputChar>
requires is_char_type_c<OutputChar> && is_char_type_c<InputChar>
constexpr std::
    expected<std::basic_string<OutputChar>, from_formatted_string_error>
    from_formatted_unicode_string(
        const InputChar char_arg
    ) noexcept
{
    using namespace std;
    return from_formatted_unicode_string<OutputChar>(
        basic_string_view<InputChar>(&char_arg, 1)
    );
}

template <typename OutputChar, typename InputChar>
requires is_char_type_c<OutputChar> && is_char_type_c<InputChar>
constexpr std::optional<std::basic_string<OutputChar>>
    from_formatted_unicode_string_no_error(
        const InputChar char_arg
    ) noexcept
{
    using namespace std;
    return from_formatted_unicode_string_no_error<OutputChar>(
        basic_string_view<InputChar>(&char_arg, 1)
    );
}

template <typename OutputChar, typename InputChar>
requires is_char_type_c<OutputChar> && is_char_type_c<InputChar>
constexpr OutputChar
    cast_ascii(
        const InputChar char_arg
    ) noexcept
{
    return static_cast<OutputChar>(char_arg);
}

template <typename OutputChar, typename InputChar>
requires is_char_type_c<OutputChar> && is_char_type_c<InputChar>
constexpr void
    append_ascii(
        std::basic_string<OutputChar>& str_arg,
        const InputChar                char_arg
    )
{
    str_arg.push_back(cast_ascii<OutputChar>(char_arg));
}

template <typename OutputChar, typename ArgType>
requires is_char_type_c<OutputChar> && is_char_type_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr void
    append_ascii(
        std::basic_string<OutputChar>& output_arg,
        ArgType                        str_arg
    )
{
    using namespace std;
    using InputChar = char_type_of_t<ArgType>;
    const basic_string_view<InputChar> str_view{str_arg};
    output_arg.reserve(output_arg.size() + str_view.size());
    for (const InputChar char_var : str_view)
    {
        append_ascii(output_arg, char_var);
    }
}

template <typename OutputChar, typename ArgType>
requires is_char_type_c<OutputChar> && is_char_type_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
constexpr std::basic_string<OutputChar>
    cast_ascii(
        ArgType str_arg
    )
{
    std::basic_string<OutputChar> result;
    append_ascii(result, str_arg);
    return result;
}

template <typename CharT>
requires is_char_type_c<CharT>
constexpr bool
    is_whitespace(
        const CharT char_arg
    ) noexcept
{
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;

    auto is_ascii_whitespace
        = [](const char char_arg) constexpr noexcept -> bool
    {
        switch (char_arg)
        {
        case ' ':
        case '\t':
        case '\n':
        case '\r':
        case '\v':
        case '\f':
            return true;
        default:
            return false;
        }
    };

    auto is_whitespace_char32
        = [](const char32_t char_arg) constexpr noexcept -> bool
    {
        switch (char_arg)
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
    };

    if constexpr (std::same_as<CharT, char>)
    {
        return is_ascii_whitespace(char_arg);
    }
    else if constexpr (std::same_as<CharT, char32_t>
                       || is_wchar_and_32_bit_c<CharT>)
    {
        return is_whitespace_char32(static_cast<char32_t>(char_arg));
    }
    else if constexpr (std::same_as<CharT, char16_t>
                       || is_wchar_and_16_bit_c<CharT>)
    {
        return is_surrogate(char_arg)
                   ? false
                   : is_whitespace_char32(static_cast<char32_t>(char_arg));
    }
    else if constexpr (std::same_as<CharT, char8_t>)
    {
        return (char_arg > ascii_limit<CharT>())
                   ? false
                   : is_ascii_whitespace(static_cast<char>(char_arg));
    }
}

template <typename Char>
constexpr std::tuple<bool, bool, std::basic_string_view<Char>>
    focused_string_info::make_focused_string(
        const std::basic_string_view<Char> str_arg
    )
{
    return std::make_tuple(
        left_had_more_input,
        right_had_more_input,
        str_arg.substr(
            left_begin_str, left_str_size + central_str_size + right_str_size
        )
    );
}

template <typename T>
constexpr focused_string_info
    make_focused_string_info(
        const std::basic_string_view<T> string_view_arg,
        const std::size_t               idx_to_focus_on_arg,
        const std::size_t               focus_size_arg,
        const std::size_t               maximum_left_chars_arg,
        const std::size_t               maximum_right_chars_arg
    ) noexcept
{
    using namespace std;
    const size_t size  = string_view_arg.size();
    const size_t index = min(idx_to_focus_on_arg, size);

    // The length, in code units, of up to max_chars_arg characters starting at
    // begin_arg.
    auto forward_length
        = [&](const size_t begin_arg, const size_t max_chars_arg) -> size_t
    {
        if constexpr (char_type_is_unicode_c<T>)
        {
            auto pos
                = string_view_arg.begin() + static_cast<ptrdiff_t>(begin_arg);
            for (size_t chars = 0;
                 chars < max_chars_arg && pos != string_view_arg.end();
                 ++chars)
            {
                // Anything that doesn't decode counts as one code unit.
                const auto next
                    = next_char32_no_error(pos, string_view_arg.end());
                const auto step  = next.has_value()
                                       ? static_cast<ptrdiff_t>(next->second)
                                       : ptrdiff_t{1};
                pos             += min(step, string_view_arg.end() - pos);
            }
            return static_cast<size_t>(
                pos
                - (string_view_arg.begin() + static_cast<ptrdiff_t>(begin_arg))
            );
        }
        else
        {
            return min(max_chars_arg, size - begin_arg);
        }
    };

    const size_t central_size = min(focus_size_arg, size - index);
    const size_t right_begin  = index + central_size;
    const size_t right_size
        = forward_length(right_begin, maximum_right_chars_arg);

    // The left: back up to maximum_left_chars_arg characters from the index.
    size_t left_begin = index;
    if constexpr (char_type_is_unicode_c<T>)
    {
        auto pos = string_view_arg.begin() + static_cast<ptrdiff_t>(index);
        for (size_t chars = 0;
             chars < maximum_left_chars_arg && pos != string_view_arg.begin();
             ++chars)
        {
            // Anything that doesn't decode counts as one code unit.
            const auto previous
                = prev_char32_no_error(pos, string_view_arg.begin());
            const auto step  = previous.has_value()
                                   ? static_cast<ptrdiff_t>(previous->second)
                                   : ptrdiff_t{1};
            pos             -= min(step, pos - string_view_arg.begin());
        }
        left_begin = static_cast<size_t>(pos - string_view_arg.begin());
    }
    else
    {
        left_begin = index - min(maximum_left_chars_arg, index);
    }

    return focused_string_info{
        .left_had_more_input  = left_begin > 0,
        .left_begin_str       = left_begin,
        .left_str_size        = index - left_begin,
        .central_begin_str    = index,
        .central_str_size     = central_size,
        .right_begin_str      = right_begin,
        .right_str_size       = right_size,
        .right_had_more_input = right_begin + right_size < size,
    };
}

template <typename To, typename FromChar>
requires is_char_type_c<To> && is_char_type_c<FromChar>
         && char_convertible_to_c<FromChar, To>
constexpr const To*
    cast_char_ptr(
        const FromChar* ptr_arg
    ) noexcept
{
    return reinterpret_cast<const To*>(ptr_arg);
}

template <typename To, typename StringLike>
requires is_char_type_c<To> && is_char_type_c<char_type_of_t<StringLike>>
         && char_convertible_to_c<char_type_of_t<StringLike>, To>
         && std::convertible_to<
             StringLike,
             std::basic_string_view<char_type_of_t<StringLike>>>
constexpr std::basic_string_view<To>
    cast_string_view(
        const StringLike& str_arg
    ) noexcept
{
    using namespace std;
    using From = char_type_of_t<StringLike>;
    auto sv    = basic_string_view<From>(str_arg);
    return basic_string_view<To>(cast_char_ptr<To>(sv.data()), sv.size());
}

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

/*constexpr basic_unicode_error
    basic_unicode_error_factory::overlong_encoding(
        const std::array<char8_t, 4>& u8_code_points_arg,
        const std::uint8_t            code_points_encountered_arg,
        const char32_t                char32_character_arg
    ) noexcept
{
    return basic_unicode_error(
        basic_unicode_error::basic_unicode_error_code::overlong_encoding,
        u8_code_points_arg,
        char32_character_arg,
        code_points_encountered_arg,
        {u'\0', u'\0'},
        character_type_enum::utf8
    );
}*/

constexpr basic_unicode_error
    basic_unicode_error_factory::invalid_utf32_code_point_after_utf8_conversion(
        const std::array<char8_t, 4>& u8_code_points_arg,
        const std::uint8_t            code_points_encountered_arg,
        const char32_t                char32_character_arg
    ) noexcept
{
    return basic_unicode_error(
        basic_unicode_error::basic_unicode_error_code::
            invalid_utf32_code_point_after_utf8_conversion,
        u8_code_points_arg,
        char32_character_arg,
        code_points_encountered_arg,
        {u'\0', u'\0'},
        character_type_enum::utf8
    );
}

constexpr basic_unicode_error
    basic_unicode_error_factory::invalid_utf32_code_point(
        const char32_t char32_character_arg,
        const bool     is_wchar_arg
    ) noexcept
{
    return basic_unicode_error(
        basic_unicode_error::basic_unicode_error_code::invalid_utf32_code_point,
        {u8'\0', u8'\0', u8'\0', u8'\0'},
        char32_character_arg,
        0,
        {u'\0', u'\0'},
        is_wchar_arg ? character_type_enum::utf32_wchar
                     : character_type_enum::utf32
    );
}

constexpr forward_scan_unicode_error
    forward_scan_unicode_error_factory::invalid_leading_byte(
        const char8_t code_points_arg
    ) noexcept
{
    return forward_scan_unicode_error(
        forward_scan_unicode_error::forward_scan_unicode_error_code::
            invalid_leading_byte,
        basic_unicode_error(
            basic_unicode_error::basic_unicode_error_code::generic_error,
            {code_points_arg, u8'\0', u8'\0', u8'\0'},
            U'\0',
            0,
            {u'\0', u'\0'},
            character_type_enum::utf8
        )
    );
}

constexpr forward_scan_unicode_error
    forward_scan_unicode_error_factory::truncated_sequence(
        const std::array<char8_t, 4>& code_points_arg,
        const forward_scan_unicode_error::truncated_sequence_sub_error
            truncated_sequence_error_enum_arg
    ) noexcept
{
    return forward_scan_unicode_error(
        forward_scan_unicode_error::forward_scan_unicode_error_code::
            truncated_sequence,
        basic_unicode_error(
            basic_unicode_error::basic_unicode_error_code::generic_error,
            code_points_arg,
            U'\0',
            std::to_underlying(truncated_sequence_error_enum_arg),
            {u'\0', u'\0'},
            character_type_enum::utf8
        )
    );
}

constexpr forward_scan_unicode_error
    forward_scan_unicode_error_factory::invalid_continuation_byte(
        const std::array<char8_t, 4>& u8_code_points_arg,
        const forward_scan_unicode_error::invalid_continuation_byte_sub_error
            sub_error_enum_arg
    ) noexcept
{
    return forward_scan_unicode_error(
        forward_scan_unicode_error::forward_scan_unicode_error_code::
            invalid_continuation_byte,
        basic_unicode_error(
            basic_unicode_error::basic_unicode_error_code::generic_error,
            u8_code_points_arg,
            U'\0',
            std::to_underlying(sub_error_enum_arg),
            {u'\0', u'\0'},
            character_type_enum::utf8
        )
    );
}

constexpr forward_scan_unicode_error
    forward_scan_unicode_error_factory::overlong_encoding(
        const std::array<char8_t, 4>& u8_code_points_arg,
        const std::uint8_t            code_points_encountered_arg,
        const char32_t                char32_character_arg
    ) noexcept
{
    return forward_scan_unicode_error(
        forward_scan_unicode_error::forward_scan_unicode_error_code::
            basic_unicode_error,
        basic_unicode_error(
            basic_unicode_error::basic_unicode_error_code::overlong_encoding,
            u8_code_points_arg,
            char32_character_arg,
            code_points_encountered_arg,
            { u'\0', u'\0' },
            character_type_enum::utf8
        )
    );
}

constexpr forward_scan_unicode_error
    forward_scan_unicode_error_factory::
        invalid_utf32_code_point_after_utf8_conversion(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const std::uint8_t            code_points_encountered_arg,
            const char32_t                char32_character_arg
        ) noexcept
{
    return forward_scan_unicode_error(
        forward_scan_unicode_error::forward_scan_unicode_error_code::
            basic_unicode_error,
        basic_unicode_error_factory::
            invalid_utf32_code_point_after_utf8_conversion(
                u8_code_points_arg,
                code_points_encountered_arg,
                char32_character_arg
            )
    );
}

constexpr forward_scan_unicode_error
    forward_scan_unicode_error_factory::high_surrogate_then_end_of_stream(
        const char16_t char16_character_arg,
        const bool     is_wchar_arg
    ) noexcept
{
    return forward_scan_unicode_error(
        forward_scan_unicode_error::forward_scan_unicode_error_code::
            high_surrogate_then_end_of_stream,
        basic_unicode_error(
            basic_unicode_error::basic_unicode_error_code::generic_error,
            {u8'\0', u8'\0', u8'\0', u8'\0'},
            U'\0',
            0,
            {char16_character_arg, u'\0'},
            is_wchar_arg ? character_type_enum::utf16_wchar
                         : character_type_enum::utf16
        )
    );
}

constexpr forward_scan_unicode_error
    forward_scan_unicode_error_factory::
        high_surrogate_not_followed_by_low_surrogate(
            const char16_t char16_first_char_arg,
            const char16_t char16_second_char_arg,
            const bool     is_wchar_arg
        ) noexcept
{
    return forward_scan_unicode_error(
        forward_scan_unicode_error::forward_scan_unicode_error_code::
            high_surrogate_not_followed_by_low_surrogate,
        basic_unicode_error(
            basic_unicode_error::basic_unicode_error_code::generic_error,
            {u8'\0', u8'\0', u8'\0', u8'\0'},
            U'\0',
            0,
            {char16_first_char_arg, char16_second_char_arg},
            is_wchar_arg ? character_type_enum::utf16_wchar
                         : character_type_enum::utf16
        )
    );
}

constexpr forward_scan_unicode_error
    forward_scan_unicode_error_factory::unexpected_low_surrogate(
        const char16_t char16_character_arg,
        const bool     is_wchar_arg
    ) noexcept
{
    return forward_scan_unicode_error(
        forward_scan_unicode_error::forward_scan_unicode_error_code::
            unexpected_low_surrogate,
        basic_unicode_error(
            basic_unicode_error::basic_unicode_error_code::generic_error,
            {u8'\0', u8'\0', u8'\0', u8'\0'},
            U'\0',
            0,
            {char16_character_arg, u'\0'},
            is_wchar_arg ? character_type_enum::utf16_wchar
                         : character_type_enum::utf16
        )
    );
}

constexpr forward_scan_unicode_error
    forward_scan_unicode_error_factory::invalid_utf32_code_point(
        const char32_t char32_character_arg,
        const bool     is_wchar_arg
    ) noexcept
{
    return forward_scan_unicode_error(
        forward_scan_unicode_error::forward_scan_unicode_error_code::
            basic_unicode_error,
        basic_unicode_error_factory::invalid_utf32_code_point(
            char32_character_arg, is_wchar_arg
        )
    );
}

constexpr unicode_to_ascii_error
    unicode_to_ascii_error_factory::non_ascii_character_found_from_utf8(
        const char32_t                character_arg,
        const std::array<char8_t, 4>& utf8_chars_arg,
        const std::size_t             index_arg,
        const std::uint8_t            length_of_chars,
        const std::size_t             partial_output_size_arg
    ) noexcept
{
    return unicode_to_ascii_error(
        unicode_to_ascii_error::unicode_to_ascii_error_code::
            non_ascii_character_found_from_utf8,
        unicode_conversion_error(
            index_arg,
            forward_scan_unicode_error(
                forward_scan_unicode_error::forward_scan_unicode_error_code::
                    generic_error,
                basic_unicode_error(
                    basic_unicode_error::basic_unicode_error_code::
                        generic_error,
                    utf8_chars_arg,
                    character_arg,
                    length_of_chars,
                    {u'\0', u'\0'},
                    character_type_enum::utf8
                )
            ),
            partial_output_size_arg
        )
    );
}

constexpr unicode_to_ascii_error
    unicode_to_ascii_error_factory::non_ascii_character_found_from_utf16(
        const char32_t                 character_arg,
        const std::array<char16_t, 2>& utf16_chars_arg,
        const std::size_t              index_arg,
        const std::uint8_t             length_of_chars,
        const bool                     is_wchar_arg,
        const std::size_t              partial_output_size_arg
    ) noexcept
{
    return unicode_to_ascii_error(
        unicode_to_ascii_error::unicode_to_ascii_error_code::
            non_ascii_character_found_from_utf16,
        unicode_conversion_error(
            index_arg,
            forward_scan_unicode_error(
                forward_scan_unicode_error::forward_scan_unicode_error_code::
                    generic_error,
                basic_unicode_error(
                    basic_unicode_error::basic_unicode_error_code::
                        generic_error,
                    {u8'\0', u8'\0', u8'\0', u8'\0'},
                    character_arg,
                    length_of_chars,
                    utf16_chars_arg,
                    is_wchar_arg ? character_type_enum::utf16_wchar
                                 : character_type_enum::utf16
                )
            ),
            partial_output_size_arg
        )
    );
}

constexpr unicode_to_ascii_error
    unicode_to_ascii_error_factory::non_ascii_character_found_from_utf32(
        const char32_t    character_arg,
        const std::size_t index_arg,
        const bool        is_wchar_arg,
        const std::size_t partial_output_size_arg
    ) noexcept
{
    return unicode_to_ascii_error(
        unicode_to_ascii_error::unicode_to_ascii_error_code::
            non_ascii_character_found_from_utf32,
        unicode_conversion_error(
            index_arg,
            forward_scan_unicode_error(
                forward_scan_unicode_error::forward_scan_unicode_error_code::
                    generic_error,
                basic_unicode_error(
                    basic_unicode_error::basic_unicode_error_code::
                        generic_error,
                    {u8'\0', u8'\0', u8'\0', u8'\0'},
                    character_arg,
                    1,
                    {u'\0', u'\0'},
                    is_wchar_arg ? character_type_enum::utf32_wchar
                                 : character_type_enum::utf32
                )
            ),
            partial_output_size_arg
        )
    );
}

constexpr unicode_to_ascii_error
    unicode_to_ascii_error_factory::invalid_unicode_character(
        const std::size_t                 index_arg,
        const forward_scan_unicode_error& unicode_error_arg,
        const std::size_t                 partial_output_size_arg
    ) noexcept
{
    return unicode_to_ascii_error(
        unicode_to_ascii_error::unicode_to_ascii_error_code::
            invalid_unicode_character,
        unicode_conversion_error(
            index_arg, unicode_error_arg, partial_output_size_arg
        )
    );
}

constexpr next_char32_error
    next_char32_error_factory::mk_forward_error(
        const forward_scan_unicode_error& error_arg
    ) noexcept
{
    return next_char32_error(
        next_char32_error::next_char32_error_code::unicode_error, error_arg
    );
}

constexpr next_char32_error
    next_char32_error_factory::iterator_exhausted() noexcept
{
    return next_char32_error(
        next_char32_error::next_char32_error_code::iterator_end,
        forward_scan_unicode_error(
            forward_scan_unicode_error::forward_scan_unicode_error_code::
                generic_error,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                U'\0',
                std::numeric_limits<std::uint8_t>::max(),
                {u'\0', u'\0'},
                character_type_enum::ascii
            )
        )
    );
}

constexpr from_formatted_string_error
    from_formatted_string_error_factory::invalid_unicode_char(
        const std::size_t                 current_pos_arg,
        const forward_scan_unicode_error& forward_scan_error_arg,
        const character_type_enum         character_output_type_arg
    ) noexcept
{
    return from_formatted_string_error(
        from_formatted_string_error::error_code::invalid_unicode_char,
        forward_scan_error_arg,
        std::string_view(),
        {0, 0, current_pos_arg},
        U'\0',
        character_output_type_arg
    );
}

constexpr from_formatted_string_error
    from_formatted_string_error_factory::ascii_out_of_range(
        const std::size_t         current_pos_arg,
        const char32_t            next_char32_arg,
        const character_type_enum character_type_arg
    ) noexcept
{
    return from_formatted_string_error(
        from_formatted_string_error::error_code::ascii_out_of_range,
        forward_scan_unicode_error(
            forward_scan_unicode_error::forward_scan_unicode_error_code::
                generic_error,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                next_char32_arg,
                0,
                {u'\0', u'\0'},
                character_type_arg
            )
        ),
        std::string_view(),
        {0, 0, current_pos_arg},
        next_char32_arg,
        character_type_enum::ascii
    );
}

constexpr from_formatted_string_error
    from_formatted_string_error_factory::
        escape_char_then_unable_to_extract_unicode(
            const std::size_t                 current_pos_arg,
            const forward_scan_unicode_error& forward_scan_error_arg,
            const character_type_enum         character_output_type_arg
        ) noexcept
{
    return from_formatted_string_error(
        from_formatted_string_error::error_code::
            escape_char_then_unable_to_extract_unicode,
        forward_scan_error_arg,
        std::string_view(),
        {0, 0, current_pos_arg},
        U'\0',
        character_output_type_arg
    );
}

constexpr from_formatted_string_error
    from_formatted_string_error_factory::escape_char_then_end_of_input(
        const std::size_t         current_pos_arg,
        const character_type_enum character_input_type_arg,
        const character_type_enum character_output_type_arg
    ) noexcept
{
    return from_formatted_string_error(
        from_formatted_string_error::error_code::escape_char_then_end_of_input,
        forward_scan_unicode_error(
            forward_scan_unicode_error::forward_scan_unicode_error_code::
                generic_error,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                U'\0',
                0,
                {u'\0', u'\0'},
                character_input_type_arg
            )
        ),
        std::string_view(),
        {0, 0, current_pos_arg},
        U'\0',
        character_output_type_arg
    );
}

constexpr from_formatted_string_error
    from_formatted_string_error_factory::unrecognised_escape_char(
        const std::size_t         current_pos_arg,
        const char32_t            next_char32_arg,
        const character_type_enum character_input_type_arg,
        const character_type_enum character_output_type_arg
    ) noexcept
{
    return from_formatted_string_error(
        from_formatted_string_error::error_code::unrecognised_escape_char,
        forward_scan_unicode_error(
            forward_scan_unicode_error::forward_scan_unicode_error_code::
                generic_error,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                next_char32_arg,
                0,
                {u'\0', u'\0'},
                character_input_type_arg
            )
        ),
        std::string_view(),
        {0, 0, current_pos_arg},
        next_char32_arg,
        character_output_type_arg
    );
}

constexpr from_formatted_string_error
    from_formatted_string_error_factory::reading_hex_unable_to_extract_unicode(
        const std::size_t                 current_pos_arg,
        const forward_scan_unicode_error& forward_scan_error_arg,
        const std::string_view            hex_digits_arg,
        const std::size_t                 idx_arg,
        const std::size_t                 n_chars_to_read_arg,
        const character_type_enum         character_output_type_arg
    ) noexcept
{
    return from_formatted_string_error(
        from_formatted_string_error::error_code::
            reading_hex_unable_to_extract_unicode,
        forward_scan_error_arg,
        hex_digits_arg,
        {idx_arg, n_chars_to_read_arg, current_pos_arg},
        U'\0',
        character_output_type_arg
    );
}

constexpr from_formatted_string_error
    from_formatted_string_error_factory::reading_hex_end_of_input_found(
        const std::size_t         current_pos_arg,
        const std::size_t         idx_arg,
        const std::size_t         n_chars_to_read_arg,
        const std::string_view    hex_digits_arg,
        const character_type_enum character_input_type_arg,
        const character_type_enum character_output_type_arg
    ) noexcept
{
    return from_formatted_string_error(
        from_formatted_string_error::error_code::reading_hex_end_of_input_found,
        forward_scan_unicode_error(
            forward_scan_unicode_error::forward_scan_unicode_error_code::
                generic_error,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                U'\0',
                0,
                {u'\0', u'\0'},
                character_input_type_arg
            )
        ),
        hex_digits_arg,
        {idx_arg, n_chars_to_read_arg, current_pos_arg},
        U'\0',
        character_output_type_arg
    );
}

constexpr from_formatted_string_error
    from_formatted_string_error_factory::invalid_hex_digit(
        const std::size_t         current_pos_arg,
        const char32_t            chars_to_read_arg,
        const std::size_t         idx_arg,
        const std::size_t         n_chars_to_read_arg,
        const std::string_view    hex_digits_arg,
        const character_type_enum character_input_type_arg,
        const character_type_enum character_output_type_arg
    ) noexcept
{
    return from_formatted_string_error(
        from_formatted_string_error::error_code::invalid_hex_digit,
        forward_scan_unicode_error(
            forward_scan_unicode_error::forward_scan_unicode_error_code::
                generic_error,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                chars_to_read_arg,
                0,
                {u'\0', u'\0'},
                character_input_type_arg
            )
        ),
        hex_digits_arg,
        {idx_arg, n_chars_to_read_arg, current_pos_arg},
        chars_to_read_arg,
        character_output_type_arg
    );
}

constexpr from_formatted_string_error
    from_formatted_string_error_factory::invalid_unicode_after_conversion(
        const std::size_t         current_pos_arg,
        const std::size_t         n_digits_read,
        const char32_t            encoded_char_arg,
        const std::string_view    hex_digits_arg,
        const character_type_enum character_input_type_arg,
        const character_type_enum character_output_type_arg
    ) noexcept
{
    return from_formatted_string_error(
        from_formatted_string_error::error_code::
            invalid_unicode_after_conversion,
        forward_scan_unicode_error(
            forward_scan_unicode_error::forward_scan_unicode_error_code::
                generic_error,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                encoded_char_arg,
                0,
                {u'\0', u'\0'},
                character_input_type_arg
            )
        ),
        hex_digits_arg,
        {0, n_digits_read, current_pos_arg},
        encoded_char_arg,
        character_output_type_arg
    );
}

constexpr from_formatted_string_error
    from_formatted_string_error_factory::end_of_input(
        const character_type_enum input_type_arg,
        const character_type_enum output_type_arg
    ) noexcept
{
    return from_formatted_string_error(
        from_formatted_string_error::error_code::end_of_input,
        forward_scan_unicode_error(
            forward_scan_unicode_error::forward_scan_unicode_error_code::
                generic_error,
            basic_unicode_error(
                basic_unicode_error::basic_unicode_error_code::generic_error,
                {u8'\0', u8'\0', u8'\0', u8'\0'},
                U'\0',
                0,
                {u'\0', u'\0'},
                input_type_arg
            )
        ),
        std::string_view(),
        {0, 0, 0},
        U'\0',
        output_type_arg
    );
}

template <typename ResultT, typename ErrorT>
requires unicode_bridge_error_c<ErrorT>
ResultT
    throw_if_error(
        std::expected<ResultT, ErrorT> result
    )
{
    if (result.has_value())
    {
        return std::move(result.value());
    }
    else
    {
        throw unicode_bridge_exception(result.error());
    }
}

template <typename ErrorT>
requires unicode_bridge_error_c<ErrorT>
void
    throw_no_return_value(
        const std::optional<ErrorT>& result
    )
{
    if (result.has_value())
    {
        throw unicode_bridge_exception(result.value());
    }
}

template <typename T>
requires is_char_type_c<T>
         && (
             sizeof(T) >= 1
         )
constexpr T ascii_limit() noexcept
{
    return T{0x7F};
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 2
         )
constexpr T single_char16_limit_and_three_char8_limit() noexcept
{
    return 0xFFFF;
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 2
         )
constexpr T two_char8_limit() noexcept
{
    return 0x7FF;
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 4
         )
constexpr T char32_limit() noexcept
{
    return T{0x10'FFFF};
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 2
         )
constexpr T high_surrogate_lower_value() noexcept
{
    return T{0xD800};
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 2
         )
constexpr T low_surrogate_upper_value() noexcept
{
    return T{0xDFFF};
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
    u8string msg;
    msg.append(cast_string_view<char8_t>(std::to_string(number_arg)));
    msg.append(suffix_function());
    return msg;
}

template <typename T>
requires is_wchar_and_32_bit_c<T> || std::same_as<T, char32_t>
constexpr bool
    is_invalid_char32(
        const T char_arg
    ) noexcept
{
    // On some systems, wchar_t can be signed. So a code unit like 0xFFFF'FFFF
    // would be -1. Static cast ensures compliance.
    return is_surrogate<T>(char_arg)
           || static_cast<char32_t>(char_arg) > char32_limit<char32_t>();
}

template <typename CharU>
constexpr std::size_t
    add_char_to_unicode_string(
        const char32_t            char_arg,
        std::basic_string<CharU>& str_arg
    ) noexcept
{
    const std::size_t size_before{str_arg.size()};
    encode_char32<CharU>(char_arg, std::back_inserter(str_arg));
    return str_arg.size() - size_before;
}

template <typename OutputChar, typename Out>
requires is_char_type_c<OutputChar> && std::output_iterator<Out, OutputChar>
constexpr Out
    encode_char32(
        const char32_t char_arg,
        Out            out_arg
    ) noexcept
{
    using namespace std;
    auto put = [&](const char32_t unit_arg)
    {
        *out_arg = static_cast<OutputChar>(unit_arg);
        ++out_arg;
    };
    if constexpr (sizeof(OutputChar) == sizeof(char32_t))
    {
        put(char_arg);
    }
    else if constexpr (sizeof(OutputChar) == sizeof(char16_t))
    {
        if (char_arg <= single_char16_limit_and_three_char8_limit<char32_t>())
        {
            put(char_arg);
        }
        else if (char_arg <= char32_limit<char32_t>())
        {
            const char32_t offset{
                char_arg - char16_offset_for_char32_conversion<char32_t>()
            };
            put((offset >> 10) + high_surrogate_lower_value<char32_t>());
            put((offset & 0b0011'1111'1111)
                + low_surrogate_lower_value<char32_t>());
        }
        else
        {
            // Cannot be encoded into a UTF16 character.
            std::unreachable();
        }
    }
    else if constexpr (sizeof(OutputChar) == sizeof(char8_t))
    {
        constexpr char32_t continuation{0b1000'0000};
        constexpr char32_t six_bits{0b0011'1111};
        if (char_arg <= ascii_limit<char32_t>())
        {
            put(char_arg);
        }
        else if (char_arg <= two_char8_limit<char32_t>())
        {
            put(0b1100'0000 | (char_arg >> 6));
            put(continuation | (char_arg & six_bits));
        }
        else if (char_arg
                 <= single_char16_limit_and_three_char8_limit<char32_t>())
        {
            put(0b1110'0000 | (char_arg >> 12));
            put(continuation | ((char_arg >> 6) & six_bits));
            put(continuation | (char_arg & six_bits));
        }
        else if (char_arg <= char32_limit<char32_t>())
        {
            put(0b1111'0000 | (char_arg >> 18));
            put(continuation | ((char_arg >> 12) & six_bits));
            put(continuation | ((char_arg >> 6) & six_bits));
            put(continuation | (char_arg & six_bits));
        }
        else
        {
            // Cannot be encoded into UTF8.
            std::unreachable();
        }
    }
    else
    {
        UNICODE_BRIDGE_STATIC_ASSERT(
            OutputChar, "encode_char32: unsupported output character type"
        );
    }
    return out_arg;
}

template <bool Return_Reason, typename T, typename Original_Value_Type>
requires char_type_is_unicode_c<typename std::iterator_traits<T>::value_type>
         && char_type_is_unicode_c<Original_Value_Type>
constexpr std::conditional_t<
    Return_Reason,
    next_char32_result<std::pair<char32_t, std::size_t>>,
    std::optional<std::pair<char32_t, std::size_t>>>
    next_char32_internal_with_iterator_checking(
        const T iterator_arg,
        const T itt_end_arg
    ) noexcept
{
    using namespace std;
    if (iterator_arg == itt_end_arg)
    {
        if constexpr (Return_Reason)
        {
            return unexpected(next_char32_error_factory::iterator_exhausted());
        }
        else
        {
            return nullopt;
        }
    }
    else
    {
        auto res{
            forward_scan_for_next_char32<Return_Reason, Original_Value_Type>(
                iterator_arg, itt_end_arg
            )
        };
        if (res.has_value())
        {
            return res.value();
        }
        else
        {
            if constexpr (Return_Reason)
            {
                return unexpected(
                    next_char32_error_factory::mk_forward_error(res.error())
                );
            }
            else
            {
                return nullopt;
            }
        }
    }
}

template <bool Return_Reason, typename T, typename Original_Value_Type>
requires char_type_is_unicode_c<typename std::iterator_traits<T>::value_type>
         && char_type_is_unicode_c<Original_Value_Type>
constexpr std::conditional_t<
    Return_Reason,
    prev_char32_result<std::pair<char32_t, std::size_t>>,
    std::optional<std::pair<char32_t, std::size_t>>>
    prev_char32_internal_with_iterator_checking(
        const T iterator_arg,
        const T iterator_begin_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using CharT = std::iterator_traits<T>::value_type;
    if (iterator_arg == iterator_begin_arg)
    {
        if constexpr (Return_Reason)
        {
            return unexpected(prev_char32_error_factory::iterator_exhausted());
        }
        else
        {
            return nullopt;
        }
    }
    auto local_iterator = iterator_arg - 1;
    if constexpr (same_as<CharT, char32_t> || is_wchar_and_32_bit_c<CharT>)
    {
        return process_utf32<
            Return_Reason,
            Original_Value_Type,
            prev_char32_error_factory,
            prev_char32_error>(local_iterator);
    }
    else if constexpr (same_as<CharT, char16_t> || is_wchar_and_16_bit_c<CharT>)
    {
        const T        prev{iterator_arg - 1};
        const char16_t last{static_cast<char16_t>(*prev)};

        if (is_low_surrogate(last))
        {
            if (prev == iterator_begin_arg)
            {
                if constexpr (Return_Reason)
                {
                    return unexpected(
                        prev_char32_error_factory::
                            low_surrogate_then_start_of_stream(last, same_as<Original_Value_Type, wchar_t>)
                    );
                }
                else
                {
                    return nullopt;
                }
            }
            const T        prev2{prev - 1};
            const char16_t first{static_cast<char16_t>(*prev2)};
            if (not is_high_surrogate(first))
            {
                if constexpr (Return_Reason)
                {
                    return unexpected(
                        prev_char32_error_factory::
                            low_surrogate_not_preceded_by_high_surrogate(first, last, same_as<Original_Value_Type, wchar_t>)
                    );
                }
                else
                {
                    return nullopt;
                }
            }
            return make_pair(decode_surrogate_pair(first, last), 2);
        }
        else if (is_high_surrogate(last))
        {
            if constexpr (Return_Reason)
            {
                return unexpected(
                    prev_char32_error_factory::
                        unexpected_high_surrogate(last, same_as<Original_Value_Type, wchar_t>)
                );
            }
            else
            {
                return nullopt;
            }
        }
        else
        {
            return make_pair(static_cast<char32_t>(last), 1);
        }
    }
    else if constexpr (same_as<CharT, char8_t>)
    {
        T      scan{iterator_arg};
        size_t n_continuation{0};

        while (scan != iterator_begin_arg)
        {
            --scan;
            const char8_t byte{*scan};

            if (is_utf8_continuation_byte(byte))
            {
                ++n_continuation;
                if (n_continuation > 3)
                {
                    // Scanned 4 continuation bytes with no leading byte
                    // found
                    if constexpr (Return_Reason)
                    {
                        return unexpected(
                            prev_char32_error_factory::
                                no_valid_leading_byte_found(
                                    u8_units_to_arr(iterator_arg - 4, 4)
                                )
                        );
                    }
                    else
                    {
                        return nullopt;
                    }
                }
            }
            else
            {
                const size_t sequence_length = utf8_sequence_length(byte);
                if (sequence_length != 0)
                {
                    if (sequence_length - 1 != n_continuation)
                    {
                        if constexpr (Return_Reason)
                        {
                            return unexpected(
                                prev_char32_error_factory::
                                    leading_byte_sequence_length_mismatch(
                                        u8_units_to_arr(
                                            scan, n_continuation + 1
                                        ),
                                        static_cast<uint8_t>(n_continuation)
                                    )
                            );
                        }
                        else
                        {
                            return nullopt;
                        }
                    }
                    char32_t code_point
                        = leading_byte_data_bits(*scan, sequence_length);
                    // Accumulate continuation bytes - validity already
                    // checked by caller
                    T local{scan};
                    for (size_t idx{0}; idx < sequence_length - 1; ++idx)
                    {
                        ++local;
                        accumulate_continuation_byte(
                            code_point, static_cast<char8_t>(*local)
                        );
                    }
                    return check_decoded_utf8_codepoint<
                        Return_Reason,
                        Original_Value_Type,
                        prev_char32_error_factory,
                        prev_char32_error>(scan, sequence_length, code_point);
                }
                else
                {
                    // Non-continuation, non-leading byte encountered
                    // mid-scan
                    if constexpr (Return_Reason)
                    {
                        return unexpected(
                            prev_char32_error_factory::invalid_utf8_byte(
                                u8_units_to_arr(scan, n_continuation + 1),
                                static_cast<uint8_t>(n_continuation)
                            )
                        );
                    }
                    else
                    {
                        return nullopt;
                    }
                }
            }
        }

        // Reached iterator_begin_arg without finding a leading byte
        if constexpr (Return_Reason)
        {
            return unexpected(prev_char32_error_factory::
                                  iterator_begin_reached_before_leading_byte(
                                      u8_units_to_arr(scan, n_continuation),
                                      static_cast<std::uint8_t>(n_continuation)
                                  ));
        }
        else
        {
            return nullopt;
        }
    }
    else
    {
        UNICODE_BRIDGE_STATIC_ASSERT(
            CharT,
            "prev_char32_internal_with_iterator_checking invalid for "
            "this "
            "character type"
        );
    }
}

template <bool Return_Reason, typename OutputChar, typename ArgType>
requires is_char_type_c<char_type_of_t<ArgType>>
         && std::convertible_to<
             ArgType,
             std::basic_string_view<char_type_of_t<ArgType>>>
         && is_char_type_c<OutputChar>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::basic_string<OutputChar>, from_formatted_string_error>,
    std::optional<std::basic_string<OutputChar>>>
    from_formatted_unicode_string_internal(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    basic_string<OutputChar> return_value;
    using InputChar = char_type_of_t<ArgType>;
    basic_string_view<InputChar> str_as_sv(str_arg);
    const auto                   start_itt       = std::begin(str_as_sv);
    auto                         string_iterator = start_itt;
    auto                         string_iterator_end{std::end(str_as_sv)};
    // Move through input.
    for (; string_iterator != string_iterator_end;)
    {
        auto res = next_formatted_unicode_char_internal<true, OutputChar>(
            std::distance(start_itt, string_iterator),
            string_iterator,
            string_iterator_end
        );
        if (res.has_value())
        {
            string_iterator = res.value().second;
            return_value.append(res.value().first);
        }
        else
        {
            if constexpr (Return_Reason)
            {
                return unexpected(res.error());
            }
            else
            {
                return nullopt;
            }
        }
    }
    return return_value;
}

template <bool Return_Reason, typename OutputChar, typename ItteratorType>
requires char_type_is_unicode_c<
             typename std::iterator_traits<ItteratorType>::value_type>
         && is_char_type_c<OutputChar>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<
        std::pair<std::basic_string<OutputChar>, ItteratorType>,
        from_formatted_string_error>,
    std::optional<std::pair<std::basic_string<OutputChar>, ItteratorType>>>
    next_formatted_unicode_char_internal(
        const std::size_t   current_pos_arg,
        const ItteratorType iterator_arg,
        const ItteratorType itt_end_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    using InputChar = typename iterator_traits<ItteratorType>::value_type;
    // Grab next char32_t.
    if (iterator_arg == itt_end_arg)
    {
        if constexpr (Return_Reason)
        {
            return unexpected(from_formatted_string_error_factory::end_of_input(
                to_enum<InputChar>(), to_enum<OutputChar>()
            ));
        }
        else
        {
            return nullopt;
        }
    }
    pair<basic_string<OutputChar>, ItteratorType> return_value
        = make_pair(basic_string<OutputChar>(), iterator_arg);
    auto& [rv_str, local_itt]{return_value};
    const auto next_char_1_opt
        = forward_scan_for_next_char32<Return_Reason, InputChar>(
            local_itt, itt_end_arg
        );
    if (not next_char_1_opt.has_value())
    {
        if constexpr (Return_Reason)
        {
            return unexpected(
                from_formatted_string_error_factory::invalid_unicode_char(
                    current_pos_arg,
                    next_char_1_opt.error(),
                    to_enum<OutputChar>()
                )
            );
        }
        else
        {
            return nullopt;
        }
    }
    std::advance(local_itt, next_char_1_opt.value().second);
    auto& next_char_1 = next_char_1_opt.value().first;
    if (next_char_1 != U'\\')
    {
        if constexpr (same_as<OutputChar, char>)
        {
            if (next_char_1 > ascii_limit<char32_t>())
            {
                if constexpr (Return_Reason)
                {
                    return unexpected(
                        from_formatted_string_error_factory::ascii_out_of_range(
                            current_pos_arg, next_char_1, to_enum<InputChar>()
                        )
                    );
                }
                else
                {
                    return nullopt;
                }
            }
            append_ascii(rv_str, next_char_1);
        }
        else
        {
            add_char_to_unicode_string(next_char_1, rv_str);
        }
    }
    else
    {
        if (local_itt == itt_end_arg)
        {
            if constexpr (Return_Reason)
            {
                return unexpected(from_formatted_string_error_factory::
                                      escape_char_then_end_of_input(
                                          current_pos_arg,
                                          to_enum<InputChar>(),
                                          to_enum<OutputChar>()
                                      ));
            }
            else
            {
                return nullopt;
            }
        }

        const auto next_char_2_opt
            = forward_scan_for_next_char32<Return_Reason, InputChar>(
                local_itt, itt_end_arg
            );
        if (not next_char_2_opt.has_value())
        {
            if constexpr (Return_Reason)
            {
                return unexpected(
                    from_formatted_string_error_factory::
                        escape_char_then_unable_to_extract_unicode(
                            current_pos_arg,
                            next_char_2_opt.error(),
                            to_enum<OutputChar>()
                        )
                );
            }
            else
            {
                return nullopt;
            }
        }
        std::advance(local_itt, next_char_2_opt.value().second);
        auto& next_char_2            = next_char_2_opt.value().first;
        using arr_contents           = pair<char8_t, char8_t>;
        static constexpr auto values = escape_sequences();
        // If it matches any of the special characters, that's what
        // is outputted.
        const auto it = ranges::find(values, next_char_2, &arr_contents::first);
        if (it != ranges::end(values))
        {
            // All special chars are ASCII.
            append_ascii(rv_str, it->second);
        }
        else
        {
            // Getting ready to read some hex. First check that the
            // letter is correct for the character type, and set how
            // many hex chars to read.
            size_t n_chars_to_read;
            if constexpr (same_as<OutputChar, char>)
            {
                if (next_char_2 != U'x')
                {
                    if constexpr (Return_Reason)
                    {
                        return unexpected(from_formatted_string_error_factory::
                                              unrecognised_escape_char(
                                                  current_pos_arg,
                                                  next_char_2,
                                                  to_enum<InputChar>(),
                                                  to_enum<OutputChar>()
                                              ));
                    }
                    else
                    {
                        return nullopt;
                    }
                }
                n_chars_to_read = 2;
            }
            else
            {
                switch (next_char_2)
                {
                case U'x':
                    n_chars_to_read = 2;
                    break;
                case U'u':
                    n_chars_to_read = 4;
                    break;
                case U'U':
                    n_chars_to_read = 8;
                    break;
                default:
                    if constexpr (Return_Reason)
                    {
                        return unexpected(from_formatted_string_error_factory::
                                              unrecognised_escape_char(
                                                  current_pos_arg,
                                                  next_char_2,
                                                  to_enum<InputChar>(),
                                                  to_enum<OutputChar>()
                                              ));
                    }
                    else
                    {
                        return nullopt;
                    }
                }
            }
            string chars_to_read(n_chars_to_read, '\0');
            for (size_t idx{0}; idx < n_chars_to_read; ++idx)
            {
                // Read the nest n_chars_to_read chars.
                if (local_itt == itt_end_arg)
                {
                    if constexpr (Return_Reason)
                    {
                        return unexpected(from_formatted_string_error_factory::
                                              reading_hex_end_of_input_found(
                                                  current_pos_arg,
                                                  idx,
                                                  n_chars_to_read,
                                                  chars_to_read,
                                                  to_enum<InputChar>(),
                                                  to_enum<OutputChar>()
                                              ));
                    }
                    else
                    {
                        return nullopt;
                    }
                }
                const auto next_char_n_opt
                    = forward_scan_for_next_char32<Return_Reason, InputChar>(
                        local_itt, itt_end_arg
                    );
                if (not next_char_n_opt.has_value())
                {
                    if constexpr (Return_Reason)
                    {
                        return unexpected(
                            from_formatted_string_error_factory::
                                reading_hex_unable_to_extract_unicode(
                                    current_pos_arg,
                                    next_char_n_opt.error(),
                                    chars_to_read,
                                    idx,
                                    n_chars_to_read,
                                    to_enum<OutputChar>()
                                )
                        );
                    }
                    else
                    {
                        return nullopt;
                    }
                }
                std::advance(local_itt, next_char_n_opt.value().second);
                auto& next_char_n = next_char_n_opt.value().first;
                if ((next_char_n >= U'0' && next_char_n <= U'9')
                    || (next_char_n >= U'a' && next_char_n <= 'f')
                    || (next_char_n >= U'A' && next_char_n <= U'F'))
                {
                    chars_to_read[idx] = cast_ascii<char>(next_char_n);
                }
                else
                {
                    if constexpr (Return_Reason)
                    {
                        return unexpected(from_formatted_string_error_factory::
                                              invalid_hex_digit(
                                                  current_pos_arg,
                                                  next_char_n,
                                                  idx,
                                                  n_chars_to_read,
                                                  chars_to_read,
                                                  to_enum<InputChar>(),
                                                  to_enum<OutputChar>()
                                              ));
                    }
                    else
                    {
                        return nullopt;
                    }
                }
            }
            // Read and convert the chars to hex.
            uint32_t underlying_uint = 0;
            auto [ptr, ec]           = std::from_chars(
                chars_to_read.data(),
                chars_to_read.data() + n_chars_to_read,
                underlying_uint,
                16
            );
            if (ec != std::errc()
                || ptr != chars_to_read.data() + n_chars_to_read)
            {
                // Should be impossible for this to happen.
                std::unreachable();
            }
            char32_t encoded_char = static_cast<char32_t>(underlying_uint);
            if (next_char_2 == U'x')
            {
                rv_str.push_back(static_cast<OutputChar>(encoded_char));
                return return_value;
            }
            if constexpr (sizeof(OutputChar) < sizeof(char32_t))
            {
                // UTF-8 and UTF-16 can't encode anything beyond the Unicode
                // limit.
                if (encoded_char > char32_limit<char32_t>())
                {
                    if constexpr (Return_Reason)
                    {
                        return unexpected(from_formatted_string_error_factory::
                                              invalid_unicode_after_conversion(
                                                  current_pos_arg,
                                                  n_chars_to_read,
                                                  encoded_char,
                                                  chars_to_read,
                                                  to_enum<InputChar>(),
                                                  to_enum<OutputChar>()
                                              ));
                    }
                    else
                    {
                        return nullopt;
                    }
                }
            }
            add_char_to_unicode_string(encoded_char, rv_str);
        }
    }
    return return_value;
}

template <bool Return_Reason, typename Original_Value_Type, typename T>
requires char_type_is_unicode_c<typename std::iterator_traits<T>::value_type>
         && char_type_is_unicode_c<Original_Value_Type>
constexpr std::conditional_t<
    Return_Reason,
    forward_scan_result_t<std::pair<char32_t, std::size_t>>,
    std::optional<std::pair<char32_t, std::size_t>>>
    forward_scan_for_next_char32(
        const T iterator_arg,
        const T itt_end_arg
    ) noexcept
{
    using namespace std;
    using CharT = std::iterator_traits<T>::value_type;
    using rv_t  = conditional_t<
         Return_Reason,
         forward_scan_result_t<pair<char32_t, size_t>>,
         optional<pair<char32_t, size_t>>>;
    auto next_from_u8string_function
        = [&](const auto iterator_arg, const auto itt_end_arg) -> rv_t
    {
        auto       local_iterator{iterator_arg};
        const auto byte_1{*local_iterator};
        if (not (is_valid_ascii(byte_1)))
        {
            size_t code_point_size = utf8_sequence_length(byte_1);
            if (code_point_size == 0)
            {
                if constexpr (Return_Reason)
                {
                    return unexpected(forward_scan_unicode_error_factory::
                                          invalid_leading_byte(byte_1));
                }
                else
                {
                    return nullopt;
                }
            }
            char32_t code_point
                = leading_byte_data_bits(byte_1, code_point_size);
            const size_t code_units_processed_remaining{
                static_cast<size_t>(std::distance(local_iterator, itt_end_arg))
            };
            if (code_units_processed_remaining <= code_point_size - 1)
            {
                if constexpr (Return_Reason)
                {
                    static constexpr uint8_t sub_error_offsets[] = {0, 1, 3};
                    const auto               sub_error
                        = static_cast<forward_scan_unicode_error::
                                          truncated_sequence_sub_error>(
                            sub_error_offsets[code_point_size - 2]
                            + (code_units_processed_remaining - 1)
                        );
                    return unexpected(
                        forward_scan_unicode_error_factory::truncated_sequence(
                            u8_units_to_arr(
                                local_iterator, code_units_processed_remaining
                            ),
                            sub_error
                        )
                    );
                }
                else
                {
                    return nullopt;
                }
            }
            for (size_t idx{0}; idx < code_point_size - 1; ++idx)
            {
                ++local_iterator;
                const auto byte_n{*local_iterator};
                if (not is_utf8_continuation_byte(byte_n))
                {
                    if constexpr (Return_Reason)
                    {
                        using enum forward_scan_unicode_error::
                            invalid_continuation_byte_sub_error;
                        forward_scan_unicode_error::
                            invalid_continuation_byte_sub_error sub_error
                            = size_2_invalid_indexes_1;
                        switch (code_point_size)
                        {
                        case 2:
                            sub_error = size_2_invalid_indexes_1;
                            break;
                        case 3:
                            sub_error = (idx == 0)
                                            ? (not is_utf8_continuation_byte(
                                                   *(local_iterator + 1)
                                               )
                                                   ? size_3_invalid_indexes_1_2
                                                   : size_3_invalid_indexes_1)
                                            : size_3_invalid_indexes_2;
                            break;
                        case 4:
                            switch (idx)
                            {
                            case 0:
                            {
                                const bool third_invalid
                                    = not is_utf8_continuation_byte(
                                        *(local_iterator + 1)
                                    );
                                const bool fourth_invalid
                                    = not is_utf8_continuation_byte(
                                        *(local_iterator + 2)
                                    );
                                if (third_invalid && fourth_invalid)
                                {
                                    sub_error = size_4_invalid_indexes_1_2_3;
                                }
                                else if (third_invalid)
                                {
                                    sub_error = size_4_invalid_indexes_1_2;
                                }
                                else if (fourth_invalid)
                                {
                                    sub_error = size_4_invalid_indexes_1_3;
                                }
                                else
                                {
                                    sub_error = size_4_invalid_indexes_1;
                                }
                            }
                            break;
                            case 1:
                                sub_error = not is_utf8_continuation_byte(
                                                *(local_iterator + 1)
                                            )
                                                ? size_4_invalid_indexes_2_3
                                                : size_4_invalid_indexes_2;
                                break;
                            default:
                                sub_error = size_4_invalid_indexes_3;
                            }
                            break;
                        }
                        return unexpected(forward_scan_unicode_error_factory::
                                              invalid_continuation_byte(
                                                  u8_units_to_arr(
                                                      iterator_arg,
                                                      code_point_size
                                                  ),
                                                  sub_error
                                              ));
                    }
                    else
                    {
                        return nullopt;
                    }
                }
                accumulate_continuation_byte(code_point, byte_n);
            }
            return check_decoded_utf8_codepoint<
                Return_Reason,
                Original_Value_Type,
                forward_scan_unicode_error_factory,
                forward_scan_unicode_error>(
                iterator_arg, code_point_size, code_point
            );
        }
        else
        {
            return rv_t(make_pair(static_cast<char32_t>(byte_1), 1));
        }
    };
    auto next_from_u16_string
        = [&](const T iterator_arg, const T itt_end_arg) -> rv_t
    {
        auto           local_iterator{iterator_arg};
        const char16_t first_element{static_cast<char16_t>(*local_iterator)};
        if (is_high_surrogate(first_element))
        {
            if (std::distance(local_iterator, itt_end_arg) <= 1)
            {
                if constexpr (Return_Reason)
                {
                    return unexpected(
                        forward_scan_unicode_error_factory::
                            high_surrogate_then_end_of_stream(first_element, same_as<Original_Value_Type, wchar_t>)
                    );
                }
                else
                {
                    return nullopt;
                }
            }
            ++local_iterator;
            const char16_t second_element{static_cast<char16_t>(*local_iterator)
            };
            if (not is_low_surrogate(second_element))
            {
                if constexpr (Return_Reason)
                {
                    return unexpected(
                        forward_scan_unicode_error_factory::
                            high_surrogate_not_followed_by_low_surrogate(first_element, second_element, std::same_as<Original_Value_Type, wchar_t>)
                    );
                }
                else
                {
                    return nullopt;
                }
            }
            return rv_t(make_pair(
                decode_surrogate_pair(first_element, second_element), 2
            ));
        }
        else if (is_low_surrogate(first_element))
        {
            // Unpaired low surrogate
            if constexpr (Return_Reason)
            {
                return unexpected(
                    forward_scan_unicode_error_factory::
                        unexpected_low_surrogate(first_element, same_as<Original_Value_Type, wchar_t>)
                );
            }
            else
            {
                return nullopt;
            }
        }
        else
        {
            return rv_t(make_pair(static_cast<char32_t>(first_element), 1));
        }
    };
    if constexpr (same_as<CharT, char8_t>)
    {
        return next_from_u8string_function(iterator_arg, itt_end_arg);
    }
    else if constexpr (same_as<CharT, char16_t> || is_wchar_and_16_bit_c<CharT>)
    {
        return next_from_u16_string(iterator_arg, itt_end_arg);
    }
    else if constexpr (same_as<CharT, char32_t> || is_wchar_and_32_bit_c<CharT>)
    {
        return process_utf32<
            Return_Reason,
            Original_Value_Type,
            forward_scan_unicode_error_factory,
            forward_scan_unicode_error>(iterator_arg);
    }
    else
    {
        UNICODE_BRIDGE_STATIC_ASSERT(
            T, "next_char32_t invalid for this character type"
        );
    }
}

template <bool Return_Reason, typename T, typename Original_Type>
requires char_type_is_unicode_c<typename std::iterator_traits<T>::value_type>
         && char_type_is_unicode_c<Original_Type>
constexpr std::conditional_t<
    Return_Reason,
    next_char32_result<char32_t>,
    std::optional<char32_t>>
    next_char32_and_increment_iterator(
        T&      iterator_arg,
        const T itt_end_arg
    ) noexcept
{
    using namespace std;
    auto next_char32_t_result{next_char32_internal_with_iterator_checking<
        Return_Reason,
        T,
        Original_Type>(iterator_arg, itt_end_arg)};
    // If its a valid unicode character.
    if (next_char32_t_result.has_value())
    {
        const auto& [character, char_size]{next_char32_t_result.value()};
        std::advance(iterator_arg, char_size);
        return conditional_t<
            Return_Reason,
            next_char32_result<char32_t>,
            std::optional<char32_t>>(character);
    }
    else
    {
        if constexpr (Return_Reason)
        {
            return unexpected(next_char32_t_result.error());
        }
        else
        {
            return nullopt;
        }
    }
}

template <bool Return_Reason, typename T, typename Original_Type>
requires char_type_is_unicode_c<typename std::iterator_traits<T>::value_type>
         && char_type_is_unicode_c<Original_Type>
constexpr std::conditional_t<
    Return_Reason,
    prev_char32_result<char32_t>,
    std::optional<char32_t>>
    prev_char32_and_decrement_iterator(
        T&      iterator_arg,
        const T iterator_begin_arg
    ) noexcept
{
    using namespace std;
    auto prev_char32_t_result{prev_char32_internal_with_iterator_checking<
        Return_Reason,
        T,
        Original_Type>(iterator_arg, iterator_begin_arg)};
    // If its a valid unicode character.
    if (prev_char32_t_result.has_value())
    {
        const auto& [character, char_size]{prev_char32_t_result.value()};
        iterator_arg = std::prev(iterator_arg, char_size);
        return conditional_t<
            Return_Reason,
            prev_char32_result<char32_t>,
            std::optional<char32_t>>(character);
    }
    else
    {
        if constexpr (Return_Reason)
        {
            return unexpected(prev_char32_t_result.error());
        }
        else
        {
            return nullopt;
        }
    }
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 4
         )
constexpr T char16_offset_for_char32_conversion() noexcept
{
    return T{0x1'0000};
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 2
         )
constexpr T high_surrogate_upper_value() noexcept
{
    return T{0xDBFF};
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 2
         )
constexpr T low_surrogate_lower_value() noexcept
{
    return T{0xDC00};
}

template <typename T>
requires is_char_type_c<T>
constexpr T
    zero() noexcept
{
    return T(0x0);
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 2
         )
constexpr bool is_surrogate(
    const T char_arg
) noexcept
{
    return char_arg >= high_surrogate_lower_value<T>()
           && char_arg <= low_surrogate_upper_value<T>();
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 2
         )
constexpr bool is_high_surrogate(
    const T char_arg
) noexcept
{
    return char_arg >= high_surrogate_lower_value<T>()
           && char_arg <= high_surrogate_upper_value<T>();
}

template <typename T>
requires char_type_is_unicode_c<T>
         && (
             sizeof(T) >= 2
         )
constexpr bool is_low_surrogate(
    const T char_arg
) noexcept
{
    return char_arg >= low_surrogate_lower_value<T>()
           && char_arg <= low_surrogate_upper_value<T>();
}

template <typename InputChar, hex_padding Hex_Padding, str_prefix Str_Prefix>
requires is_char_type_c<InputChar>
constexpr std::optional<std::u8string>
    special_char_as_string(
        const char32_t char_arg
    ) noexcept
{
    using namespace std;
    // These characters have a set return value, which we conver to the
    // correct type.
    for (auto&& escape_sequence : escape_sequences())
    {
        if (char_arg == get<1>(escape_sequence))
        {
            return make_optional(u8string{u8'\\', get<0>(escape_sequence)});
        }
    }
    constexpr auto get_arr_to_search = [&]()
    {
        if constexpr (same_as<InputChar, char>)
        {
            return array{
                pair<char32_t, char32_t>{0x0000, 0x001F},
                pair<char32_t, char32_t>{0x007F, 0x00FF}
            };
        }
        else
        {
            return array{
                pair<char32_t, char32_t>{0x0000, 0x001F},
                pair<char32_t, char32_t>{0x007F, 0x00A0},
                pair<char32_t, char32_t>{0x00AD, 0x00AD},
                pair<char32_t, char32_t>{0x061C, 0x061C}, // arabic letter mark
                pair<char32_t, char32_t>{0x1680, 0x1680}, // ogham space mark
                pair<char32_t, char32_t>{
                                         0x180E, 0x180E
                }, // mongolian vowel separator
                pair<char32_t, char32_t>{
                                         0x2000, 0x200F
                }, // en quad .. right-to-left mark
                pair<char32_t, char32_t>{
                                         0x2028, 0x202F
                }, // line separator .. narrow no-break space
                pair<char32_t, char32_t>{
                                         0x205F, 0x205F
                }, // medium mathematical space
                pair<char32_t, char32_t>{
                                         0x2060, 0x2069
                }, // word joiner .. pop directional isolate
                pair<char32_t, char32_t>{0x3000, 0x3000}, // ideographic space
                pair<char32_t, char32_t>{0xFEFF, 0xFEFF}, // byte order mark
                pair<char32_t, char32_t>{
                                         0xFFF9, 0xFFFB
                }, // interlinear annota anchor to terminator
                pair<char32_t, char32_t>{0xFFFD, 0xFFFD}
                // replacement character
            };
        }
    };
    // The array contains ranges of characters that should be printed as
    // hex.
    auto       arr_to_search = get_arr_to_search();
    const auto it            = ranges::lower_bound(
        arr_to_search, char_arg, {}, &pair<char32_t, char32_t>::second
    );
    // If the character is not within any of the ranges given, return
    // nullopt.
    return (it != ranges::end(arr_to_search) && char_arg >= it->first)
               ? make_optional(
                     make_hex_from_char<true, Hex_Padding, Str_Prefix>(char_arg)
                 )
               : nullopt;
}

template <typename T>
constexpr char32_t
    decode_surrogate_pair(
        const T first_char_arg,
        const T second_char_arg
    ) noexcept
{
    char32_t character = char16_offset_for_char32_conversion<char32_t>();
    character
        += ((static_cast<char32_t>(first_char_arg)
             - high_surrogate_lower_value<char32_t>())
            << 10);
    character
        += (static_cast<char32_t>(second_char_arg)
            - low_surrogate_lower_value<char32_t>());
    return character;
}

template <typename Arg_Type, typename String_Type>
requires UNICODE_BRIDGE_NAMESPACE_INTERNAL::
             is_complete_unicode_string_arg_type_c<String_Type>
         && UNICODE_BRIDGE_NAMESPACE_INTERNAL::is_arg_type_c<Arg_Type>
std::u8string
    generic_begin_str(
        const std::size_t         character_index_arg,
        const std::u8string&      chars_as_hex_arg,
        const size_t              n_code_units_arg,
        const character_type_enum character_type_arg,
        const String_Type&        string_type_arg
    ) noexcept
{
    using namespace std;
    using namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL;
    u8string msg;
    auto     is_wchar = [](const character_type_enum character_type_arg)
    {
        using enum character_type_enum;
        switch (character_type_arg)
        {
        case utf16_wchar:
        case utf32_wchar:
            return true;
        default:
            return false;
        }
    };
    msg.append(u8"The ");
    if constexpr (same_as<Arg_Type, string_arg>)
    {
        msg.append(integer_list(character_index_arg + 1, n_code_units_arg));
        msg.append(u8"(");
        msg.append(chars_as_hex_arg);
        msg.append(u8") in ");
    }
    else if constexpr (same_as<Arg_Type, forward_iterator_arg>)
    {
        msg.append(
            n_code_units_arg == 1
                ? u8"code unit "
                : small_number_as_string(n_code_units_arg) + u8" code units "
        );
        msg.append(u8"at the current iterator position (");
        msg.append(chars_as_hex_arg);
        msg.append(u8") of ");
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
        basic_string_view<CharT> sv;
        size_t                   start_idx = character_index_arg;
        if constexpr (requires { typename String_Type::first_type; })
        {
            if constexpr (same_as<Arg_Type, backward_iterator_arg>)
            {
                sv = basic_string_view<CharT>(
                    string_type_arg.second, string_type_arg.first
                );
                start_idx = sv.size() - n_code_units_arg;
            }
            else
            {
                sv = basic_string_view<CharT>(
                    string_type_arg.first, string_type_arg.second
                );
            }
        }
        else
        {
            sv = string_type_arg;
        }
        brackets_open = true;
        msg.append(u8"(\"");
        auto [cutoff_left, cutoff_right, focused_str_view]
            = make_focused_string_info(sv, start_idx, n_code_units_arg)
                  .make_focused_string(sv);
        msg.append(cutoff_left ? u8"..." : u8"");
        msg.append(to_formatted_unicode_string<char8_t>(focused_str_view));
        msg.append(cutoff_right ? u8"..." : u8"");
        msg.append(u8"\"");
    }
    if (is_wchar(character_type_arg))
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
    if constexpr (same_as<Arg_Type, backward_iterator_arg>)
    {
        msg.append(u8",");
    }
    return msg;
}

constexpr std::u8string
    small_number_as_string(
        std::size_t number_arg
    ) noexcept
{
    switch (number_arg)
    {
    case 1:
        return u8"one";
    case 2:
        return u8"two";
    case 3:
        return u8"three";
    case 4:
        return u8"four";
    case 5:
        return u8"five";
    case 6:
        return u8"six";
    case 7:
        return u8"seven";
    case 8:
        return u8"eight";
    default:
        return u8"zero";
    }
}

constexpr std::u8string
    integer_list(
        std::size_t begin_int_arg,
        std::size_t n_ints_arg
    ) noexcept
{
    using namespace std;
    u8string str;
    if (n_ints_arg == 1)
    {
        str.append(positive_integer_to_placement(begin_int_arg));
        str.append(u8" code unit ");
    }
    else if (n_ints_arg == 2)
    {
        str.append(positive_integer_to_placement(begin_int_arg));
        str.append(u8" and ");
        str.append(positive_integer_to_placement(begin_int_arg + n_ints_arg - 1)
        );
        str.append(u8" code units ");
    }
    else
    {
        str.append(positive_integer_to_placement(begin_int_arg));
        str.append(u8" to ");
        str.append(positive_integer_to_placement(begin_int_arg + n_ints_arg - 1)
        );
        str.append(u8" code units ");
    }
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
        return make_hex_from_char<
            true,
            hex_padding::full_width,
            str_prefix::zero_x>(char_array_arg[0]);
    }
    else
    {
        u8string chars_as_hex = u8"[";
        for (size_t idx{0}; idx < chars_size_arg; ++idx)
        {
            if (idx > 0)
            {
                chars_as_hex.append(u8", ");
            }
            chars_as_hex.append(make_hex_from_char<
                                true,
                                hex_padding::full_width,
                                str_prefix::zero_x>(char_array_arg[idx]));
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

UNICODE_BRIDGE_INTERNAL_NS_END
UNICODE_BRIDGE_NS_END

#undef UNICODE_BRIDGE_NAMESPACE_INTERNAL
#undef UNICODE_BRIDGE_NS_BEGIN
#undef UNICODE_BRIDGE_NS_END
#undef UNICODE_BRIDGE_INTERNAL_NS_BEGIN
#undef UNICODE_BRIDGE_INTERNAL_NS_END