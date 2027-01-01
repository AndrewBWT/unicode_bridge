#pragma once
/**
 * @file
 * @brief Internal: the error types, with message() declared only. Include
 * unicode_bridge/errors.hpp instead, which also defines the messages.
 */
#include <array>
#include <cstdint>
#include <exception>
#include <expected>
#include <optional>
#include <string>
#include "unicode_bridge/concepts.hpp"
#include "unicode_bridge/cast.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

// ---- Type Synonyms ----
/*!
 * @brief The result of an `_append` function.
 *
 * The `_append` functions append their output to an existing string. If they
 * fail part way through, the output converted before the failure has already
 * been appended; code_units_written says how much that was.
 */
struct append_result
{
    //! `true` if the whole input was converted, `false` otherwise.
    bool succeeded                 = false;
    //! The number of code units appended to the output string.
    std::size_t code_units_written = 0;
    /*!
     * @brief Compares all members.
     * @return `true` if both members are equal.
     */
    constexpr bool
        operator==(const append_result&) const noexcept
        = default;
};

/*!
 * @brief The result of an `_append` function called with with_error.
 *
 * As append_result, but on failure it also holds the error.
 *
 * @tparam Error The error type.
 */
template <typename Error>
struct append_error_result
{
    //! The number of code units appended to the output string.
    std::size_t code_units_written = 0;
    //! The error, if conversion failed; empty if it succeeded.
    std::optional<Error> error;

    /*!
     * @brief Whether the whole input was converted.
     * @return `true` if there is no error.
     */
    [[nodiscard]]
    constexpr bool
        succeeded() const noexcept
    {
        return not error.has_value();
    }

    //! Compares all members.
    constexpr bool
        operator==(const append_error_result&) const
        = default;
};

//! Policy: on failure, return a `std::expected` holding the error. The
//! default.
struct with_error
{};

//! Policy: on failure, return an empty `std::optional`, without building the
//! error.
struct no_error
{};

/*!
 * @brief Satisfied by with_error or no_error.
 *
 * @tparam Policy The type to check.
 */
template <typename Policy>
concept result_policy_c
    = std::same_as<Policy, with_error> || std::same_as<Policy, no_error>;
/*!
 * @brief The type an `_append` function returns under Policy: append_result
 * for no_error, append_error_result<Error> for with_error.
 */
template <result_policy_c Policy, typename Error>
using append_result_t = std::conditional_t<
    std::same_as<Policy, with_error>,
    append_error_result<Error>,
    append_result>;
/*!
 * @brief The type a function returns under Policy: `std::expected<T, Error>`
 * for with_error, `std::optional<T>` for no_error.
 *
 * @tparam Policy with_error or no_error.
 * @tparam T The value type.
 * @tparam Error The error type.
 */
template <result_policy_c Policy, typename T, typename Error>
using result_t = std::conditional_t<
    std::same_as<Policy, with_error>,
    std::expected<T, Error>,
    std::optional<T>>;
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
         * - u8_code_points. Contains the original bytes encountered.
         * - auxiliary_data. The number of u8_code_points used.
         * - char32_character. The value encoded by u8_code_points.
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
         * - u8_code_points. Contains the original bytes encountered.
         * - auxiliary_data. The number of u8_code_points used.
         * - char32_character. The invalid value encoded by
         * u8_code_points.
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
         * - char32_character. The invalid code unit.
         */
        invalid_utf32_code_point,
        /*!
         * @brief Used when the error is fully described by the error type
         * containing this basic_unicode_error, rather than by this code.
         */
        generic_error
    };
public:
    //! The object's enum code
    basic_unicode_error_code error_code
        = basic_unicode_error_code::generic_error;
    //! Stores UTF-8 bytes.
    std::array<char8_t, 4> u8_code_points   = {};
    //! Stores a single UTF-32 character.
    char32_t char32_character               = U'\0';
    //! Auxiliary data. Used for storing limits on arrays and enum values.
    std::uint8_t auxiliary_data             = 0;
    //! Stores two UTF-16 characters.
    std::array<char16_t, 2> u16_code_points = {};
    //! The character type of the original input.
    character_type_enum character_type      = character_type_enum::ascii;
private:
    /*!
     * @brief Given a character index and a string object, creates the error
     * message for the object.
     *
     * This function specifically creates the messages for the enums in
     * basic_unicode_error_code.
     *
     * The string object can either be a std::monostate (no string) or a single
     * string_view.
     *
     * Note that this will only work correctly on error enums explicitly defined
     * by the basic_unicode_error_code, except generic_error.
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @tparam Position The argument type. Tells the function what order the
     * iterator is in (if the string argument is an iterator).
     * @param character_index_arg The first index of the byte of interest.
     * @param string_arg The string of interest.
     * @return The error message representing the object.
     */
    template <UB_NS_INTERNAL::position_style Position, typename String_Type>
    requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
    [[nodiscard]]
    constexpr std::u8string
        internal_message(
            const std::size_t  character_index_arg,
            const String_Type& string_arg
        ) const noexcept;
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
    friend struct unicode_to_ascii_error;
    friend struct next_char32_error;
    friend struct unicode_conversion_error;
    friend struct from_formatted_string_error;
    /*!
     * @brief Error codes for the encoding errors that can be found when
     * reading a Unicode string forwards (left to right).
     *
     * The comments show which parts of detail (the contained
     * basic_unicode_error) are meaningful for each error.
     */
    enum class forward_scan_unicode_error_code : uint8_t
    {
        /*!
         * @brief The error is described by the contained basic_unicode_error's
         * own code; see detail.error_code.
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
         * - detail.u8_code_points (only index 0).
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
         * - detail.u8_code_points (index 0, indexes {0,1}, or indexes
         * {0,1,2}).
         * - detail.auxiliary_data. The number of bytes found (1 to 3). The
         * number expected comes from the leading byte.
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
         * - detail.u8_code_points (from indexes {0,1} up to {0,1,2,3}).
         * - detail.auxiliary_data. The sequence's length (2 to 4), as given by
         * the leading byte. The invalid bytes are the ones after the leading
         * byte that are not continuation bytes.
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
         * - detail.u16_code_points (only the first element).
         * - detail.character_type. Whether the input was char16_t or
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
         * - detail.u16_code_points (both elements).
         * - detail.character_type. Whether the input was char16_t or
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
         * - detail.u16_code_points (only the first element).
         * - detail.character_type. Whether the input was char16_t or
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
public:
    //! Internal enum which represents the type of error.
    forward_scan_unicode_error_code error_code
        = forward_scan_unicode_error_code::generic_error;
    //! Internal basic_unicode_error, which holds all the data about the error.
    basic_unicode_error detail = {};
private:
    /*!
     * @brief Given a character index and a string object, creates the error
     * message for the object.
     *
     * This function specifically creates the messages for the enums in
     * forward_scan_unicode_error_code.
     *
     * The string object can either be a std::monostate (no string) or a
     * single string_view.
     *
     * Note that this produces no message for generic_error, which is described
     * by the containing error type.
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @tparam Position The argument type. Tells the function what order the
     * iterator is in (if the string argument is an iterator).
     * @param character_index_arg The first index of the byte of interest.
     * @param string_arg The string of interest.
     * @return The error message representing the object.
     */
    template <UB_NS_INTERNAL::position_style Position, typename String_Type>
    requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
    [[nodiscard]]
    constexpr std::u8string
        message(
            const std::size_t  character_index_arg,
            const String_Type& string_arg
        ) const noexcept;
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
    friend struct unicode_to_ascii_error;
public:
    //! Internal forward_scan_unicode_error object containing error data.
    forward_scan_unicode_error detail;
    //! The position in the input where the error occurred.
    std::size_t character_index;
private:
    /*!
     * @brief Given a string object, creates the error
     * message for the object.
     *
     * The string object can either be a std::monostate (no string) or a
     * single string_view.
     *
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @tparam Position The argument type. Tells the function what order the
     * iterator is in (if the string argument is an iterator).
     * @param str_arg The string of interest.
     * @return The error message representing the object.
     */
    template <UB_NS_INTERNAL::position_style Position, typename String_Type>
    requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
    [[nodiscard]]
    constexpr std::u8string
        message(const String_Type& str_arg) const noexcept;
public:
    /*!
     * @brief Creates error message.
     *
     * This variant is used when the original input string is not known.
     *
     * @return A std::u8string representing the error.
     */
    [[nodiscard]]
    constexpr std::u8string
        message() const noexcept;
    /*!
     * @brief Creates error message.
     *
     * This variant is used when the original input (a string or a single
     * character) is known.
     *
     * @tparam ArgType The type of the original input.
     * @param str_arg The original input.
     * @return A std::u8string representing the error.
     */
    template <typename ArgType>
    requires unicode_string_or_char_c<ArgType>
    [[nodiscard]]
    constexpr std::u8string
        message(ArgType str_arg) const noexcept;
};

/*!
 * @brief Error for when converting ASCII to Unicode fails (see
 * convert_ascii_to_unicode).
 */
struct ascii_to_unicode_error
{
public:
    //! Character found that is invalid.
    char character;
    //! The index of the character where the error occurred.
    //! Note that this is the same as the number of characters written to the
    //! output string, as each ASCII character will only take up a single
    //! Unicode scalar value.
    std::size_t index;
private:
    /*!
     * @brief Given an ASCII string object, creates the error
     * message for the object.
     *
     * The string object can either be a std::monostate (no string) or a
     * single string_view.
     *
     * @tparam String_Type The string type. Must adhere to
     * is_complete_ascii_string_arg_type_c.
     * @tparam Position The argument type. Tells the function what order the
     * iterator is in (if the string argument is an iterator).
     * @param str_arg The string of interest.
     * @return The error message representing the object.
     */
    template <UB_NS_INTERNAL::position_style Position, typename String_Type>
    requires UB_NS_INTERNAL::is_complete_ascii_string_arg_type_c<String_Type>
    [[nodiscard]]
    constexpr std::u8string
        message(const String_Type& str_arg) const;
public:
    /*!
     * @brief Creates error message.
     *
     * This variant is used when the original input (a string or a single
     * character) is known.
     *
     * @tparam ArgType The type of the original input.
     * @param str_arg The original input.
     * @return A std::u8string representing the error.
     */
    template <typename ArgType>
    requires ascii_string_or_char_c<ArgType>
    [[nodiscard]]
    constexpr std::u8string
        message(ArgType str_arg) const noexcept;
    /*!
     * @brief Creates and returns the error message for this error.
     *
     * @return A string representing the error.
     */
    [[nodiscard]]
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

    /*!
     * @brief Enum representing the different types of error this class can
     * represent.
     */
    enum class unicode_to_ascii_error_code
    {
        /*!
         * @brief The input is valid Unicode, but contains a character outside
         * ASCII. detail.detail.detail.character_type records which encoding
         * the input was in.
         */
        non_ascii_character_found,
        /*!
         * @brief The input is not valid Unicode; detail describes the
         * problem.
         */
        invalid_unicode_character
    };
public:
    //! Local enum representing the error.
    unicode_to_ascii_error_code error_code;
    //! Local variable containing all the error data.
    unicode_conversion_error detail;
private:
    /*!
     * @brief Given a Unicode string object, creates the error
     * message for the object.
     *
     * The string object can either be a std::monostate (no string) or a
     * single string_view.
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
    requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
    [[nodiscard]]
    constexpr std::u8string
        internal_message(String_Type str_arg) const;
public:
    /*!
     * @brief Creates error message for the object.
     *
     * This variant is used when the original input string is not known.
     *
     * @return A std::u8string representing the error.
     */
    [[nodiscard]]
    constexpr std::u8string
        message() const;
    /*!
     * @brief Creates error message.
     *
     * This variant is used when the original input (a string or a single
     * character) is known.
     *
     * @tparam ArgType The type of the original input.
     * @param str_arg The original input.
     * @return A std::u8string representing the error.
     */
    template <typename ArgType>
    requires unicode_string_or_char_c<ArgType>
    [[nodiscard]]
    constexpr std::u8string
        message(ArgType str_arg) const noexcept;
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
    /*!
     * @brief Enum describing the different types of error next_char32_error can
     * hold.
     */
    enum class next_char32_error_code
    {
        /*!
         * @brief The error is fully described by detail.
         */
        unicode_error,
        /*!
         * @brief Signifies that the error corresponds to the iterator being
         * exhausted - no more values can be extracted from it.
         */
        iterator_end
    };
public:
    //! Local enum representing the type of error.
    next_char32_error_code error_code;
    //! Local variable encoding certain types of error.
    forward_scan_unicode_error detail = {};
private:
    /*!
     * @brief Given a Unicode string object, creates the error
     * message for the object.
     *
     * The string object can either be a std::monostate (no string) or a
     * single string_view.
     *
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @tparam Position The argument type. Tells the function what order the
     * iterator is in (if the string argument is an iterator).
     * @param str_arg The string of interest.
     * @return The error message representing the object.
     */
    template <UB_NS_INTERNAL::position_style Position, typename String_Type>
    requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
    [[nodiscard]]
    constexpr std::u8string
        message(const String_Type& str_arg) const;
public:
    /*!
     * @brief Creates error message for the object.
     *
     * This variant is used when the original input string is known.
     *
     * @tparam IteratorType The type of the string iterator passed to the
     * function.
     * @param itt_begin_arg The beginning iterator.
     * @param itt_end_arg The end iterator.
     * @return A string representative of the error.
     */
    template <typename IteratorType>
    requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
             && std::contiguous_iterator<IteratorType>
    [[nodiscard]]
    constexpr std::u8string
        message(IteratorType itt_begin_arg, IteratorType itt_end_arg) const;
    /*!
     * @brief Creates error message for the object.
     *
     * This variant is used when the original input string is not known.
     *
     * @return A string representative of the error.
     */
    [[nodiscard]]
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
    //! Encodes all the error data.
    basic_unicode_error detail = {};
    //! Encodes the error itself.
    prev_char32_error_code error_code;
private:
    /*!
     * @brief Given a Unicode string object, creates the error
     * message for the object.
     *
     * The string object can either be a std::monostate (no string) or a
     * single string_view.
     *
     * @tparam String_Type The string type. Must adhere to
     * is_complete_unicode_string_arg_type_c.
     * @param iterator_args The string of interest.
     * @return The error message representing the object.
     */
    template <typename String_Type>
    requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
    [[nodiscard]]
    constexpr std::u8string
        message(const String_Type& iterator_args) const;
public:
    /*!
     * @brief Given two iterators representing the current position and the
     * beginning of a string, creates the error message representative of the
     * object.
     * @tparam IteratorType The iterator type. Must contain a Unicode
     * character.
     * @param itt_end_arg The end iterator. This is the current position of the
     * iterator.
     * @param itt_begin_arg The beginning of the iterator. Moving backwards,
     * itt_end_arg should be moving towards this.
     * @return The error message representative of this object.
     */
    template <typename IteratorType>
    requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
             && std::contiguous_iterator<IteratorType>
    [[nodiscard]]
    constexpr std::u8string
        message(IteratorType itt_end_arg, IteratorType itt_begin_arg) const;
    /*!
     * @brief Creates the error message representative of the object.
     * @return The error message representative of this object.
     */
    [[nodiscard]]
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
    /*!
     * @brief Enum representing the different errors in
     * from_formatted_string_error.
     */
    enum class error_code_enum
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
    //! The enum representing the error.
    error_code_enum error_code;
    //! A structure representing the error's values.
    forward_scan_unicode_error detail;
    //! For errors where hex digits are expected, this is how many digits were
    //! read.
    std::size_t n_hex_digits_read     = 0;
    //! For errors where hex digits are expected, this is the number that was
    //! expected.
    std::size_t n_hex_digits_required = 0;
    //! The position in the input, in code units, where the character or hex
    //! sequence being parsed begins.
    std::size_t character_index       = 0;
    //! The hexadecimal digits read before the error (hex escapes only). Only
    //! the first n_hex_digits_read are meaningful.
    std::array<char, 8> hex_digits    = {};
    //! The output character type.
    character_type_enum character_output_type;
private:
    /*!
     * @brief Internal message creation function.
     *
     * Uses generics to have one source where the error is built.
     *
     * @tparam Position How the message describes the position of the error.
     * @tparam String_Type The string type used to build the error message.
     * @param string_type_arg The string used to build the error message.
     * @return A string representing this object.
     */
    template <UB_NS_INTERNAL::position_style Position, typename String_Type>
    requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
    [[nodiscard]]
    constexpr std::u8string
        message_internal(const String_Type& string_type_arg) const;
public:
    /*!
     * @brief Builds and returns a string representing this error.
     *
     * The pair of iterators is assumed to span the original string that
     * created the error.
     *
     * @tparam IteratorType The type of the iterator arguments.
     * @param itt_begin_arg The iterator representing the beginning of the
     * string.
     * @param itt_end_arg The iterator representing the end of the string.
     * @return A string representing the error.
     */
    template <typename IteratorType>
    requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
             && std::contiguous_iterator<IteratorType>
    [[nodiscard]]
    constexpr std::u8string
        message(IteratorType itt_begin_arg, IteratorType itt_end_arg) const;
    /*!
     * @brief Builds and returns a string representing this error.
     *
     * @return A string representing the error.
     */
    [[nodiscard]]
    constexpr std::u8string
        message() const;
    /*!
     * @brief Creates error message.
     *
     * This variant is used when the original input (a string or a single
     * character) is known.
     *
     * @tparam ArgType The type of the original input.
     * @param str_arg The original input.
     * @return A std::u8string representing the error.
     */
    template <typename ArgType>
    requires unicode_string_or_char_c<ArgType>
    [[nodiscard]]
    constexpr std::u8string
        message(ArgType str_arg) const noexcept;
};
/*!
 * @brief Concept that recognises the Error argument as one of the error types
 * exposed by unicode_bridge.
 *
 * These are unicode_conversion_error, ascii_to_unicode_error,
 * prev_char32_error, unicode_to_ascii_error, next_char32_error and
 * from_formatted_string_error.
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
                          || std::same_as<Error, next_char32_error>
                          || std::same_as<Error, from_formatted_string_error>;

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
    [[nodiscard]]
    const char*
        what() const noexcept override;
    /*!
     * @brief Gets the error this exception holds.
     * @return A const reference to the error.
     */
    [[nodiscard]]
    constexpr const Error_Type&
        error() const noexcept;
};

/*!
 * @brief Exception thrown by value_or_throw() for the result of an `_append`
 * function.
 *
 * As unicode_bridge_exception, but it also records how many code units were
 * appended before the failure. Catching unicode_bridge_exception<Error_Type>
 * by reference also catches this exception.
 *
 * @tparam Error_Type The internal type of the exception.
 */
template <typename Error_Type>
requires is_error_type_c<Error_Type>
class unicode_bridge_append_exception
    : public unicode_bridge_exception<Error_Type>
{
private:
    //! The number of code units appended before the failure.
    std::size_t _code_units_written;
public:
    /*!
     * @brief Constructor.
     * @param error_arg The error this exception holds.
     * @param code_units_written_arg The number of code units appended before
     * the failure.
     */
    constexpr unicode_bridge_append_exception(
        const Error_Type& error_arg,
        std::size_t       code_units_written_arg
    ) noexcept;
    /*!
     * @brief Gets the number of code units appended before the failure.
     * @return The number of code units appended.
     */
    [[nodiscard]]
    constexpr std::size_t
        code_units_written() const noexcept;
};

/*!
 * @brief Returns the value held by result_arg, or throws its error.
 *
 * Use it to turn a function returning `std::expected` into one that throws.
 * For example, `value_or_throw(unicode_conversion<char16_t>(str))`.
 *
 * @tparam T The value type.
 * @tparam E The error type.
 * @param result_arg The result to unwrap.
 * @return The value held by result_arg.
 * @throws unicode_bridge_exception<E> If result_arg holds an error.
 */
template <typename T, typename E>
requires is_error_type_c<E>
[[nodiscard]]
constexpr T
    value_or_throw(
        std::expected<T, E> result_arg
    )
{
    if (result_arg.has_value())
    {
        return std::move(result_arg.value());
    }
    throw unicode_bridge_exception<E>(result_arg.error());
}

/*!
 * @brief Returns the number of code units appended, or throws the error.
 *
 * For example,
 * `value_or_throw(unicode_conversion_append<with_error>(str, out))`. If it
 * throws, the output converted before the failure has already been appended.
 *
 * @tparam E The error type.
 * @param result_arg The result of an `_append` function called with
 * with_error.
 * @return result_arg.code_units_written.
 * @throws unicode_bridge_append_exception<E> If result_arg holds an error.
 */
template <typename E>
requires is_error_type_c<E>
constexpr std::size_t
    value_or_throw(
        append_error_result<E> result_arg
    )
{
    if (result_arg.error.has_value())
    {
        throw unicode_bridge_append_exception<E>(
            *result_arg.error, result_arg.code_units_written
        );
    }
    return result_arg.code_units_written;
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
        _what_cache          = cast_string_view(u8msg);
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

template <typename Error_Type>
requires is_error_type_c<Error_Type>
constexpr unicode_bridge_append_exception<Error_Type>::
    unicode_bridge_append_exception(
        const Error_Type& error_arg,
        std::size_t       code_units_written_arg
    ) noexcept
    : unicode_bridge_exception<Error_Type>(error_arg)
    , _code_units_written(code_units_written_arg)
{}

template <typename Error_Type>
requires is_error_type_c<Error_Type>
constexpr std::size_t
    unicode_bridge_append_exception<Error_Type>::code_units_written(
    ) const noexcept
{
    return _code_units_written;
}

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
