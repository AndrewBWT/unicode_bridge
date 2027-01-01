#pragma once
/**
 * @file
 * @brief Unicode conversion, ASCII conversion, and next_char32/prev_char32.
 */
#include <iterator>
#include <string>
#include "unicode_bridge/errors.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

// ---- Exported functions ----
// ---- convert_unicode_to_ascii and related functions
/** @addtogroup to_ascii
 *  @{
 */

/*!
 * @brief Converts a Unicode string or character to an ASCII string.
 *
 * See @ref to_ascii for the accepted inputs and when conversion fails.
 *
 * @tparam ArgType The type of the argument: a Unicode string-like type, or a
 * single Unicode character.
 * @param arg The Unicode string or character to convert.
 * @return The ASCII string, or the error describing why conversion failed.
 */
template <typename Policy = with_error, typename ArgType>
requires unicode_string_or_char_c<ArgType> && result_policy_c<Policy>
[[nodiscard]]
constexpr result_t<Policy, std::string, unicode_to_ascii_error>
    convert_unicode_to_ascii(ArgType arg) noexcept;
/*!
 * @brief Converts a Unicode string or character to ASCII, appending the result
 * to str_to_append_to_arg.
 *
 * See @ref to_ascii for the accepted inputs and when conversion fails. If
 * conversion fails part way through, the characters converted before the
 * failure have already been appended.
 *
 * @tparam ArgType The type of the argument: a Unicode string-like type, or a
 * single Unicode character.
 * @param arg The Unicode string or character to convert.
 * @param str_to_append_to_arg The string to append the result to.
 * @return Whether conversion succeeded, and how many code units were appended
 * to str_to_append_to_arg.
 */
template <typename Policy = no_error, typename ArgType>
requires unicode_string_or_char_c<ArgType> && result_policy_c<Policy>
constexpr append_result_t<Policy, unicode_to_ascii_error>
    convert_unicode_to_ascii_append(
        ArgType      arg,
        std::string& str_to_append_to_arg
    ) noexcept;

/** @} */ // end of group to_ascii
// ---- convert_ascii_to_unicode and related functions
/** @addtogroup from_ascii
 *  @{
 */

/*!
 * @brief Converts an ASCII string or character to a Unicode string.
 *
 * See @ref from_ascii for the accepted inputs and when conversion fails.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @tparam ArgType The type of the argument: anything convertible to
 * `std::string_view`, or a single `char`.
 * @param arg The ASCII string or character to convert.
 * @return The Unicode string, or the error describing why conversion failed.
 */
template <typename OutputChar, typename Policy = with_error, typename ArgType>
requires char_type_is_unicode_c<OutputChar> && ascii_string_or_char_c<ArgType>
         && result_policy_c<Policy>
[[nodiscard]]
constexpr result_t<
    Policy,
    std::basic_string<OutputChar>,
    ascii_to_unicode_error>
    convert_ascii_to_unicode(ArgType arg) noexcept;
/*!
 * @brief Converts an ASCII string or character to Unicode, appending the result
 * to output_arg.
 *
 * See @ref from_ascii for the accepted inputs and when conversion fails. If
 * conversion fails part way through, the characters converted before the
 * failure have already been appended.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam ArgType The type of the argument: anything convertible to
 * `std::string_view`, or a single `char`.
 * @param arg The ASCII string or character to convert.
 * @param str_to_append_to_arg The string to append the result to.
 * @return Whether conversion succeeded, and how many code units were appended
 * to output_arg.
 */
template <typename Policy = no_error, typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar> && ascii_string_or_char_c<ArgType>
         && result_policy_c<Policy>
constexpr append_result_t<Policy, ascii_to_unicode_error>
    convert_ascii_to_unicode_append(
        ArgType                        arg,
        std::basic_string<OutputChar>& str_to_append_to_arg
    ) noexcept;

/** @} */ // end of group from_ascii
// ---- unicode_conversion and related functions
/** @addtogroup conversion
 *  @{
 */

/*!
 * @brief Converts a Unicode string or character to another Unicode encoding.
 *
 * See @ref conversion for the accepted inputs and when conversion fails.
 *
 * @tparam OutputChar The Unicode character type of the output string.
 * @tparam ArgType The type of the argument: a Unicode string-like type, or a
 * single Unicode character.
 * @param arg The Unicode string or character to convert.
 * @return The converted string, or the error describing why conversion failed.
 */
template <typename OutputChar, typename Policy = with_error, typename ArgType>
requires char_type_is_unicode_c<OutputChar> && unicode_string_or_char_c<ArgType>
         && result_policy_c<Policy>
[[nodiscard]]
constexpr result_t<
    Policy,
    std::basic_string<OutputChar>,
    unicode_conversion_error>
    unicode_conversion(ArgType arg) noexcept;
/*!
 * @brief Converts a Unicode string or character to another Unicode encoding,
 * appending the result to output_arg.
 *
 * See @ref conversion for the accepted inputs and when conversion fails. If
 * conversion fails part way through, the characters converted before the
 * failure have already been appended.
 *
 * @tparam OutputChar The Unicode character type of output_arg.
 * @tparam ArgType The type of the argument: a Unicode string-like type, or a
 * single Unicode character.
 * @param arg The Unicode string or character to convert.
 * @param str_to_append_to_arg The string to append the result to.
 * @return Whether conversion succeeded, and how many code units were appended
 * to output_arg.
 */
template <typename Policy = no_error, typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar> && unicode_string_or_char_c<ArgType>
         && result_policy_c<Policy>
constexpr append_result_t<Policy, unicode_conversion_error>
    unicode_conversion_append(
        ArgType                        arg,
        std::basic_string<OutputChar>& str_to_append_to_arg
    ) noexcept;

/** @} */ // end of group conversion
// ---- next_char32 and related functions ----

/** @addtogroup next_char32
 *  @{
 */

/*!
 * @brief Decodes the code point starting at iterator_arg.
 *
 * See @ref next_char32 for how decoding works.
 *
 * @tparam IteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position to decode from.
 * @param itt_end_arg The end of the range.
 * @return The code point and the number of code units it took, or the error
 * describing why decoding failed.
 */
template <typename Policy = with_error, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::forward_iterator<IteratorType> && result_policy_c<Policy>
[[nodiscard]]
constexpr result_t<Policy, std::pair<char32_t, std::size_t>, next_char32_error>
    next_char32(const IteratorType iterator_arg, const IteratorType itt_end_arg)
        noexcept;
/*!
 * @brief Decodes the code point starting at iterator_arg, and advances
 * iterator_arg past it.
 *
 * See @ref next_char32 for how decoding works.
 *
 * @tparam IteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position to decode from. Moved past the code point on
 * success; unchanged on failure.
 * @param itt_end_arg The end of the range.
 * @return The code point, or the error describing why decoding failed.
 */
template <typename Policy = with_error, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::forward_iterator<IteratorType> && result_policy_c<Policy>
[[nodiscard]]
constexpr result_t<Policy, char32_t, next_char32_error>
    next_char32_and_increment_iterator(
        IteratorType&      iterator_arg,
        const IteratorType itt_end_arg
    ) noexcept;

/** @} */ // end of group next_char32
// ---- prev_char32 and related functions ----
/** @addtogroup prev_char32
 *  @{
 */

/*!
 * @brief Decodes the code point ending just before iterator_arg.
 *
 * See @ref prev_char32 for how decoding works.
 *
 * @tparam IteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position just past the code point to decode.
 * @param itt_start_arg The start of the range.
 * @return The code point and the number of code units it took, or the error
 * describing why decoding failed.
 */
template <typename Policy = with_error, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::bidirectional_iterator<IteratorType> && result_policy_c<Policy>
[[nodiscard]]
constexpr result_t<Policy, std::pair<char32_t, std::size_t>, prev_char32_error>
    prev_char32(
        const IteratorType iterator_arg,
        const IteratorType itt_start_arg
    ) noexcept;
/*!
 * @brief Decodes the code point ending just before iterator_arg, and moves
 * iterator_arg back to its start.
 *
 * See @ref prev_char32 for how decoding works.
 *
 * @tparam IteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position just past the code point to decode. Moved
 * past the code point on success; unchanged on failure.
 * @param itt_start_arg The start of the range.
 * @return The code point, or the error describing why decoding failed.
 */
template <typename Policy = with_error, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::bidirectional_iterator<IteratorType> && result_policy_c<Policy>
[[nodiscard]]
constexpr result_t<Policy, char32_t, prev_char32_error>
    prev_char32_and_decrement_iterator(
        IteratorType&      iterator_arg,
        const IteratorType itt_start_arg
    ) noexcept;

/** @} */ // end of group prev_char32

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

/*!
 * @brief Describes a successfully decoded code point as a basic_unicode_error,
 * for errors about a valid character, such as a non-ASCII one.
 *
 * Records the code point, the number of code units it took, the character
 * type, and (for UTF-8 and UTF-16) the code units themselves.
 *
 * @tparam CharT The character type of the input.
 * @tparam It The iterator type.
 * @param iterator_arg The position of the code point's first code unit.
 * @param char_arg The decoded code point.
 * @param n_units_arg The number of code units it took.
 * @return The basic_unicode_error describing it.
 */
template <typename CharT, typename It>
requires char_type_is_unicode_c<CharT>
constexpr basic_unicode_error
    decoded_char_as_basic_unicode_error(
        const It          iterator_arg,
        const char32_t    char_arg,
        const std::size_t n_units_arg
    ) noexcept
{
    using namespace std;
    basic_unicode_error rv{
        .char32_character = char_arg,
        .auxiliary_data   = static_cast<uint8_t>(n_units_arg),
        .character_type   = to_enum<CharT>()
    };
    if constexpr (same_as<CharT, char8_t>)
    {
        rv.u8_code_points = u8_units_to_arr(iterator_arg, n_units_arg);
    }
    else if constexpr (sizeof(CharT) == 2)
    {
        rv.u16_code_points
            = {static_cast<char16_t>(*iterator_arg),
               n_units_arg > 1 ? static_cast<char16_t>(*next(iterator_arg))
                               : u'\0'};
    }
    return rv;
}

template <bool Return_Reason, typename ArgType>
requires unicode_string_like_c<ArgType>
constexpr std::optional<
    std::conditional_t<Return_Reason, unicode_to_ascii_error, std::monostate>>
    convert_unicode_to_ascii_append_impl(
        ArgType      str_arg,
        std::string& str_to_append_to_arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    using CharT = char_type_of_t<ArgType>;
    const basic_string_view<CharT> sv(str_arg);
    for (size_t idx{0}; idx < sv.size(); ++idx)
    {
        const CharT character{sv[idx]};
        // Do this as quicker than finding error. Error handling runs
        // through slower next_char32_t_and_increment_iterator.
        if (is_ascii_char(character))
        {
            str_to_append_to_arg.push_back(static_cast<char>(character));
            continue;
        }
        if constexpr (not Return_Reason)
        {
            return monostate{};
        }
        else
        {
            using enum unicode_to_ascii_error::unicode_to_ascii_error_code;
            // Gets the char32_t. There is some redundancy in using this
            // function (there are checks for ascii in next_char32_t)
            // however as this is not the "hot path" we don't think it
            // really matters.
            // Only need the iterator when it fails. Which should be rare!
            const auto char_itt{sv.begin() + static_cast<ptrdiff_t>(idx)};
            const auto character_res{
                forward_scan_for_next_char32<true>(char_itt, sv.end())
            };
            if (not character_res.has_value())
            {
                return unicode_to_ascii_error{
                    .error_code = invalid_unicode_character,
                    .detail
                    = unicode_conversion_error{.detail = character_res.error(), .character_index = idx}
                };
            }
            else
            {
                const auto& [char32, n_units]{character_res.value()};
                return unicode_to_ascii_error{
                    .error_code = non_ascii_character_found,
                    .detail
                    = unicode_conversion_error{.detail = forward_scan_unicode_error{.detail = decoded_char_as_basic_unicode_error<CharT>(char_itt, char32, n_units)}, .character_index = idx}
                };
            }
        }
    }
    return std::nullopt;
}

UNICODE_BRIDGE_INTERNAL_NS_END

template <typename Policy, typename ArgType>
requires unicode_string_or_char_c<ArgType> && result_policy_c<Policy>
constexpr result_t<Policy, std::string, unicode_to_ascii_error>
    convert_unicode_to_ascii(
        ArgType arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    return run_append<return_reason_v<Policy>, string>(
        [&](auto& output_arg)
        {
            return convert_unicode_to_ascii_append_impl<
                return_reason_v<Policy>>(as_string_view(arg), output_arg);
        }
    );
}

template <typename Policy, typename ArgType>
requires unicode_string_or_char_c<ArgType> && result_policy_c<Policy>
constexpr append_result_t<Policy, unicode_to_ascii_error>
    convert_unicode_to_ascii_append(
        ArgType      arg,
        std::string& str_to_append_to_arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    return run_append_to<return_reason_v<Policy>>(
        str_to_append_to_arg,
        [&](auto& output_arg)
        {
            return convert_unicode_to_ascii_append_impl<
                return_reason_v<Policy>>(as_string_view(arg), output_arg);
        }
    );
}

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

template <typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar>
         && std::convertible_to<ArgType, std::string_view>
constexpr std::optional<ascii_to_unicode_error>
    convert_ascii_to_unicode_append_impl(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept

{
    using namespace std;
    for (size_t idx{0}; const char character : string_view(str_arg))
    {
        if (not is_ascii_char(character))
        {
            return ascii_to_unicode_error{.character = character, .index = idx};
        }
        else
        {
            output_arg.push_back(static_cast<OutputChar>(character));
            ++idx;
        }
    }
    return nullopt;
}

UNICODE_BRIDGE_INTERNAL_NS_END

template <typename OutputChar, typename Policy, typename ArgType>
requires char_type_is_unicode_c<OutputChar> && ascii_string_or_char_c<ArgType>
         && result_policy_c<Policy>
constexpr result_t<
    Policy,
    std::basic_string<OutputChar>,
    ascii_to_unicode_error>
    convert_ascii_to_unicode(
        ArgType arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    return run_append<return_reason_v<Policy>, basic_string<OutputChar>>(
        [&](auto& output_arg)
        {
            return convert_ascii_to_unicode_append_impl<OutputChar>(
                as_string_view(arg), output_arg
            );
        }
    );
}

template <typename Policy, typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar> && ascii_string_or_char_c<ArgType>
         && result_policy_c<Policy>
constexpr append_result_t<Policy, ascii_to_unicode_error>
    convert_ascii_to_unicode_append(
        ArgType                        arg,
        std::basic_string<OutputChar>& str_to_append_to_arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    return run_append_to<return_reason_v<Policy>>(
        str_to_append_to_arg,
        [&](auto& output_arg)
        {
            return convert_ascii_to_unicode_append_impl(
                as_string_view(arg), output_arg
            );
        }
    );
}

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

template <bool Return_Reason, typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar> && unicode_string_like_c<ArgType>
constexpr std::optional<
    std::conditional_t<Return_Reason, unicode_conversion_error, std::monostate>>
    unicode_conversion_append_impl(
        ArgType                        str_arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    using InputChar = char_type_of_t<ArgType>;
    const basic_string_view<InputChar> sv(str_arg);
    for (auto current_itt = sv.begin(); current_itt != sv.end();)
    {
        const auto next_char32 = forward_scan_for_next_char32<Return_Reason>(
            current_itt, sv.end()
        );
        if (not next_char32.has_value())
        {
            if constexpr (Return_Reason)
            {
                return unicode_conversion_error{
                    .detail          = next_char32.error(),
                    .character_index = static_cast<std::size_t>(
                        std::distance(sv.begin(), current_itt)
                    )
                };
            }
            else
            {
                return monostate{};
            }
        }
        else
        {
            const auto [character, n_units] = next_char32.value();
            add_char_to_unicode_string(character, output_arg);
            current_itt += static_cast<ptrdiff_t>(n_units);
        }
    }
    return std::nullopt;
}

UNICODE_BRIDGE_INTERNAL_NS_END

template <typename OutputChar, typename Policy, typename ArgType>
requires char_type_is_unicode_c<OutputChar> && unicode_string_or_char_c<ArgType>
         && result_policy_c<Policy>
constexpr result_t<
    Policy,
    std::basic_string<OutputChar>,
    unicode_conversion_error>
    unicode_conversion(
        ArgType arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    return run_append<return_reason_v<Policy>, basic_string<OutputChar>>(
        [&](auto& output_arg)
        {
            return unicode_conversion_append_impl<
                return_reason_v<Policy>,
                OutputChar>(as_string_view(arg), output_arg);
        }
    );
}

template <typename Policy, typename OutputChar, typename ArgType>
requires char_type_is_unicode_c<OutputChar> && unicode_string_or_char_c<ArgType>
         && result_policy_c<Policy>
constexpr append_result_t<Policy, unicode_conversion_error>
    unicode_conversion_append(
        ArgType                        arg,
        std::basic_string<OutputChar>& str_to_append_to_arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    return run_append_to<return_reason_v<Policy>>(
        str_to_append_to_arg,
        [&](auto& output_arg)
        {
            return unicode_conversion_append_impl<
                return_reason_v<Policy>,
                OutputChar>(as_string_view(arg), output_arg);
        }
    );
}
template <typename Policy, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::forward_iterator<IteratorType> && result_policy_c<Policy>
constexpr result_t<Policy, std::pair<char32_t, std::size_t>, next_char32_error>
    next_char32(
        const IteratorType iterator_arg,
        const IteratorType itt_end_arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    return next_char32_internal_with_iterator_checking<return_reason_v<Policy>>(
        iterator_arg, itt_end_arg
    );
}

template <typename Policy, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::forward_iterator<IteratorType> && result_policy_c<Policy>
constexpr result_t<Policy, char32_t, next_char32_error>
    next_char32_and_increment_iterator(
        IteratorType&      iterator_arg,
        const IteratorType itt_end_arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    return UB_NS_INTERNAL::next_char32_and_increment_iterator<
        return_reason_v<Policy>>(iterator_arg, itt_end_arg);
}

template <typename Policy, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::bidirectional_iterator<IteratorType> && result_policy_c<Policy>
constexpr result_t<Policy, std::pair<char32_t, std::size_t>, prev_char32_error>
    prev_char32(
        const IteratorType iterator_arg,
        const IteratorType itt_start_arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    return prev_char32_internal_with_iterator_checking<return_reason_v<Policy>>(
        iterator_arg, itt_start_arg
    );
}

template <typename Policy, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::bidirectional_iterator<IteratorType> && result_policy_c<Policy>
constexpr result_t<Policy, char32_t, prev_char32_error>
    prev_char32_and_decrement_iterator(
        IteratorType&      iterator_arg,
        const IteratorType itt_start_arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    return UB_NS_INTERNAL::prev_char32_and_decrement_iterator<
        return_reason_v<Policy>>(iterator_arg, itt_start_arg);
}

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
