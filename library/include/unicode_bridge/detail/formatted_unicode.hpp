#pragma once
/**
 * @file
 * @brief Internal: to/from formatted strings and focused_string. Include
 * unicode_bridge/formatted_unicode.hpp instead.
 */
#include <algorithm>
#include <optional>
#include <span>
#include "unicode_bridge/detail/codec.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

// ---- to_formatted_unicode_string and related functions ----
/** @addtogroup formatting
 *  @{
 */

/*!
 * @brief Converts a string or character to a printable form, escaping control
 * and hard-to-see characters.
 *
 * See @ref formatting for exactly which characters are escaped and how. A
 * single character is formatted as a one-character string.
 *
 * @tparam OutputChar The character type of the output string. Can be any
 * character type.
 * @tparam ArgType The type of the argument: a string-like type, or a single
 * character. Its character type can be any character type.
 * @param arg The string or character to format.
 * @return The formatted string.
 */
template <typename OutputChar, typename ArgType>
requires is_char_type_c<OutputChar> && string_or_char_c<ArgType>
[[nodiscard]]
constexpr std::basic_string<OutputChar>
    to_formatted_unicode_string(ArgType arg) noexcept;
/*!
 * @brief Converts a string or character to a printable form, appending the
 * result to output_arg.
 *
 * The same as to_formatted_unicode_string(), except that the result is
 * appended to an existing string, rather than returned as a new one. See
 * @ref formatting for exactly which characters are escaped and how.
 *
 * @tparam OutputChar The character type of output_arg. Can be any character
 * type.
 * @tparam ArgType The type of the argument: a string-like type, or a single
 * character. Its character type can be any character type.
 * @param arg The string or character to format.
 * @param output_arg The string to append the result to.
 */
template <typename OutputChar, typename ArgType>
requires is_char_type_c<OutputChar> && string_or_char_c<ArgType>
constexpr void
    to_formatted_unicode_string_append(
        ArgType                        arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept;
/** @} */ // end of group formatting
/** @addtogroup formatting
 *  @{
 */

/*!
 * @brief Parses a formatted string or character, replacing its escape
 * sequences with the characters they describe.
 *
 * See @ref formatting for the escape sequences recognised and when parsing
 * fails.
 *
 * @tparam OutputChar The character type of the output string.
 * @tparam ArgType The type of the argument: a Unicode string-like type, or a
 * single Unicode character.
 * @param arg The formatted string or character to parse.
 * @return The parsed string, or the error describing why parsing failed.
 */
template <typename OutputChar, typename Policy = with_error, typename ArgType>
requires is_char_type_c<OutputChar> && unicode_string_or_char_c<ArgType>
         && result_policy_c<Policy>
[[nodiscard]]
constexpr result_t<
    Policy,
    std::basic_string<OutputChar>,
    from_formatted_string_error>
    from_formatted_unicode_string(ArgType arg) noexcept;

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
 * @tparam IteratorType The iterator type. Its value type must be a Unicode
 * character type.
 * @param iterator_arg The position to parse from.
 * @param itt_end_arg The end of the range.
 * @return The parsed output and an iterator just past the input consumed, or
 * the error describing why parsing failed.
 */
template <
    typename OutputChar,
    typename Policy = with_error,
    typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::forward_iterator<IteratorType> && result_policy_c<Policy>
         && is_char_type_c<OutputChar>
[[nodiscard]]
constexpr result_t<
    Policy,
    std::pair<std::basic_string<OutputChar>, IteratorType>,
    from_formatted_string_error>
    next_formatted_unicode_char(
        const IteratorType iterator_arg,
        const IteratorType itt_end_arg
    ) noexcept;

/** @} */ // end of group formatting
/** @addtogroup utilities
 *  @{
 */

/*!
 * @brief A window into a string, as returned by
 * focused_string_info::make_focused_string().
 *
 * @code
 * auto [more_on_left, more_on_right, window] = info.make_focused_string(str);
 * @endcode
 *
 * @tparam Char The character type of the string.
 */
template <typename Char>
struct focused_string
{
    //! `true` if the original string has more characters before the window.
    bool left_had_more_input;
    //! `true` if the original string has more characters after the window.
    bool right_had_more_input;
    //! The left context, focus and right context together, as a view into the
    //! original string.
    std::basic_string_view<Char> view;
};

/*!
 * @brief Describes a window into a string: a "focus", plus some context on
 * either side of it.
 *
 * Used to show where something is in a long string, such as the position of
 * an error, without printing the whole string. The window has three parts:
 * the left context, the focus, and the right context. All positions and sizes
 * are in code units, as indices into the original string. The three parts are
 * contiguous, so the focus starts at `left_begin_str + left_str_size`, and the
 * right context at that plus central_str_size.
 *
 * Create one with make_focused_string_info(). Get the window as a view with
 * make_focused_string(), or as printable text, with escape sequences and "..."
 * where the window was cut short, with to_formatted_string() or
 * to_formatted_string_append().
 *
 * Example:
 * @code
 * std::u8string_view str = u8"The quick brown fox";
 * // Focus on the 'b' at index 10 (1 code unit), with up to 4 characters
 * // either side.
 * auto info = make_focused_string_info(str, 10, 1, 4, 4);
 * // info.left_begin_str == 6, info.left_str_size == 4 ("ick ")
 * // info.central_str_size == 1 ("b", starting at index 10)
 * // info.right_str_size == 4 ("rown", starting at index 11)
 * auto [more_on_left, more_on_right, window] = info.make_focused_string(str);
 * // more_on_left == true, more_on_right == true, window == u8"ick brown"
 * // So it could be shown to the user as "...ick brown...", which is what
 * // to_formatted_string() produces:
 * std::u8string text = info.to_formatted_string<char8_t>(str);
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
    //! Size of the focus, in code units.
    std::size_t central_str_size;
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
     * @return left_had_more_input, right_had_more_input, and a view of the
     * left context, focus and right context together.
     */
    template <typename Char>
    [[nodiscard]]
    constexpr focused_string<Char>
        make_focused_string(const std::basic_string_view<Char> str_arg) const;
    /*!
     * @brief Gets the window this object describes as printable text.
     *
     * The window is formatted with to_formatted_unicode_string(), and
     * ellipsis_arg is added on each side where the original string has more
     * characters.
     *
     * @pre str_arg is the string this object was made from.
     * @pre ellipsis_arg is ASCII.
     *
     * @tparam OutputChar The character type of the returned string.
     * @tparam Char The character type of str_arg.
     * @param str_arg The string this object was made from.
     * @param ellipsis_arg The text added where the window was cut short.
     * @return The formatted window.
     */
    template <typename OutputChar, typename Char>
    requires is_char_type_c<OutputChar> && is_char_type_c<Char>
    [[nodiscard]]
    constexpr std::basic_string<OutputChar>
        to_formatted_string(
            const std::basic_string_view<Char> str_arg,
            const std::string_view             ellipsis_arg = "..."
        ) const;
    /*!
     * @brief Appends the window this object describes, as printable text, to
     * output_arg.
     *
     * The same as to_formatted_string(), except that the result is appended
     * to an existing string, rather than returned as a new one.
     *
     * @pre str_arg is the string this object was made from.
     * @pre ellipsis_arg is ASCII.
     *
     * @tparam OutputChar The character type of output_arg.
     * @tparam Char The character type of str_arg.
     * @param str_arg The string this object was made from.
     * @param output_arg The string to append the formatted window to.
     * @param ellipsis_arg The text added where the window was cut short.
     */
    template <typename OutputChar, typename Char>
    requires is_char_type_c<OutputChar> && is_char_type_c<Char>
    constexpr void
        to_formatted_string_append(
            const std::basic_string_view<Char> str_arg,
            std::basic_string<OutputChar>&     output_arg,
            const std::string_view             ellipsis_arg = "..."
        ) const;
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
        const std::size_t               maximum_left_chars_arg  = 8,
        const std::size_t               maximum_right_chars_arg = 8
    ) noexcept;

/** @} */ // end of group utilities

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

template <bool Return_Reason, typename OutputChar, typename ArgType>
requires string_like_c<ArgType>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::basic_string<OutputChar>, from_formatted_string_error>,
    std::optional<std::basic_string<OutputChar>>>
    from_formatted_unicode_string_internal(ArgType str_arg) noexcept;
template <bool Return_Reason, typename OutputChar, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && is_char_type_c<OutputChar>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<
        std::pair<std::basic_string<OutputChar>, IteratorType>,
        from_formatted_string_error>,
    std::optional<std::pair<std::basic_string<OutputChar>, IteratorType>>>
    next_formatted_unicode_char_internal(
        const std::size_t  current_pos_arg,
        const IteratorType iterator_arg,
        const IteratorType itt_end_arg
    ) noexcept;
template <typename OutputChar, typename InputChar>
requires is_char_type_c<OutputChar> && is_char_type_c<InputChar>
constexpr void
    to_formatted_unicode_string_append_impl(
        const std::basic_string_view<InputChar> sv,
        std::basic_string<OutputChar>&          return_value
    ) noexcept;
template <
    typename InputChar,
    hex_padding Hex_Padding = hex_padding::value_based,
    str_prefix  Str_Prefix  = str_prefix::arg_dependant>
requires is_char_type_c<InputChar>
constexpr std::optional<std::u8string>
    special_char_as_string(const char32_t char_arg) noexcept;
inline constexpr std::array<std::pair<char8_t, char8_t>, 11> escape_sequences{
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

inline constexpr std::array<std::pair<char8_t, std::size_t>, 3>
    all_hex_escape_sequences{
        {{u8'x', 2}, {u8'u', 4}, {u8'U', 8}}
};

constexpr std::span<const std::pair<char8_t, std::size_t>>
    get_hex_escape_sequences(
        const bool ascii_output_arg
    ) noexcept
{
    return std::span(all_hex_escape_sequences).first(ascii_output_arg ? 1 : 3);
}

UNICODE_BRIDGE_INTERNAL_NS_END

template <typename OutputChar, typename ArgType>
requires is_char_type_c<OutputChar> && string_or_char_c<ArgType>
constexpr std::basic_string<OutputChar>
    to_formatted_unicode_string(
        ArgType arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    std::basic_string<OutputChar> result;
    to_formatted_unicode_string_append_impl(as_string_view(arg), result);
    return result;
}

template <typename OutputChar, typename ArgType>
requires is_char_type_c<OutputChar> && string_or_char_c<ArgType>
constexpr void
    to_formatted_unicode_string_append(
        ArgType                        arg,
        std::basic_string<OutputChar>& output_arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    to_formatted_unicode_string_append_impl(as_string_view(arg), output_arg);
}

template <typename OutputChar, typename Policy, typename ArgType>
requires is_char_type_c<OutputChar> && unicode_string_or_char_c<ArgType>
         && result_policy_c<Policy>
constexpr result_t<
    Policy,
    std::basic_string<OutputChar>,
    from_formatted_string_error>
    from_formatted_unicode_string(
        ArgType arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    return from_formatted_unicode_string_internal<
        return_reason_v<Policy>,
        OutputChar>(as_string_view(arg));
}

template <typename OutputChar, typename Policy, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::forward_iterator<IteratorType> && result_policy_c<Policy>
         && is_char_type_c<OutputChar>
constexpr result_t<
    Policy,
    std::pair<std::basic_string<OutputChar>, IteratorType>,
    from_formatted_string_error>
    next_formatted_unicode_char(
        const IteratorType iterator_arg,
        const IteratorType itt_end_arg
    ) noexcept
{
    using namespace UB_NS_INTERNAL;
    return next_formatted_unicode_char_internal<
        return_reason_v<Policy>,
        OutputChar>(0, iterator_arg, itt_end_arg);
}
template <typename Char>
constexpr focused_string<Char>
    focused_string_info::make_focused_string(
        const std::basic_string_view<Char> str_arg
    ) const
{
    return focused_string<Char>{
        .left_had_more_input  = left_had_more_input,
        .right_had_more_input = right_had_more_input,
        .view                 = str_arg.substr(
            left_begin_str, left_str_size + central_str_size + right_str_size
        )
    };
}

template <typename OutputChar, typename Char>
requires is_char_type_c<OutputChar> && is_char_type_c<Char>
constexpr std::basic_string<OutputChar>
    focused_string_info::to_formatted_string(
        const std::basic_string_view<Char> str_arg,
        const std::string_view             ellipsis_arg
    ) const
{
    std::basic_string<OutputChar> result;
    to_formatted_string_append(str_arg, result, ellipsis_arg);
    return result;
}

template <typename OutputChar, typename Char>
requires is_char_type_c<OutputChar> && is_char_type_c<Char>
constexpr void
    focused_string_info::to_formatted_string_append(
        const std::basic_string_view<Char> str_arg,
        std::basic_string<OutputChar>&     output_arg,
        const std::string_view             ellipsis_arg
    ) const
{
    const auto [more_on_left, more_on_right, window]
        = make_focused_string(str_arg);
    if (more_on_left)
    {
        unchecked_ascii_append(output_arg, ellipsis_arg);
    }
    to_formatted_unicode_string_append(window, output_arg);
    if (more_on_right)
    {
        unchecked_ascii_append(output_arg, ellipsis_arg);
    }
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
                const auto next = UB_NS_INTERNAL::
                    next_char32_internal_with_iterator_checking<
                        false,
                        decltype(pos)>(pos, string_view_arg.end());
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
                = UB_NS_INTERNAL::prev_char32_internal_with_iterator_checking<
                    false>(pos, string_view_arg.begin());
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
        .central_str_size     = central_size,
        .right_str_size       = right_size,
        .right_had_more_input = right_begin + right_size < size,
    };
}

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

template <bool Return_Reason, typename OutputChar, typename ArgType>
requires string_like_c<ArgType>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::basic_string<OutputChar>, from_formatted_string_error>,
    std::optional<std::basic_string<OutputChar>>>
    from_formatted_unicode_string_internal(
        ArgType str_arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    basic_string<OutputChar> return_value;
    using InputChar = char_type_of_t<ArgType>;
    basic_string_view<InputChar> str_as_sv(str_arg);
    const auto                   start_itt       = std::begin(str_as_sv);
    auto                         string_iterator = start_itt;
    auto                         string_iterator_end{std::end(str_as_sv)};
    // Move through input.
    while (string_iterator != string_iterator_end)
    {
        auto res
            = next_formatted_unicode_char_internal<Return_Reason, OutputChar>(
                static_cast<std::size_t>(
                    std::distance(start_itt, string_iterator)
                ),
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
            return fail_from<Return_Reason>(res, std::identity{});
        }
    }
    return return_value;
}

/*!
 * @brief Gets the value of a hexadecimal digit.
 * @param char_arg The character to check.
 * @return The digit's value (0 to 15), or `std::nullopt` if char_arg is not
 * a hexadecimal digit.
 */
constexpr std::optional<std::uint32_t>
    hex_digit_value(
        const char32_t char_arg
    ) noexcept
{
    if (char_arg >= U'0' && char_arg <= U'9')
        return char_arg - U'0';
    if (char_arg >= U'a' && char_arg <= U'f')
        return char_arg - U'a' + 10;
    if (char_arg >= U'A' && char_arg <= U'F')
        return char_arg - U'A' + 10;
    return std::nullopt;
}

template <bool Return_Reason, typename OutputChar, typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && is_char_type_c<OutputChar>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<
        std::pair<std::basic_string<OutputChar>, IteratorType>,
        from_formatted_string_error>,
    std::optional<std::pair<std::basic_string<OutputChar>, IteratorType>>>
    next_formatted_unicode_char_internal(
        const std::size_t  current_pos_arg,
        const IteratorType iterator_arg,
        const IteratorType itt_end_arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    using namespace UB_NS_CONST;
    using InputChar = iter_value_t<IteratorType>;
    using enum from_formatted_string_error::error_code_enum;
    auto wrap_scan_error
        = [&](const from_formatted_string_error::error_code_enum code_arg,
              const forward_scan_unicode_error&                  scan_error_arg,
              const std::size_t          n_hex_digits_read_arg     = 0,
              const std::size_t          n_hex_digits_required_arg = 0,
              const std::array<char, 8>& hex_digits_arg            = {})
    {
        return from_formatted_string_error{
            .error_code            = code_arg,
            .detail                = scan_error_arg,
            .n_hex_digits_read     = n_hex_digits_read_arg,
            .n_hex_digits_required = n_hex_digits_required_arg,
            .character_index       = current_pos_arg,
            .hex_digits            = hex_digits_arg,
            .character_output_type = to_enum<OutputChar>()
        };
    };
    auto make_error
        = [&](const from_formatted_string_error::error_code_enum code_arg,
              const char32_t             char32_arg                = U'\0',
              const std::size_t          n_hex_digits_read_arg     = 0,
              const std::size_t          n_hex_digits_required_arg = 0,
              const std::array<char, 8>& hex_digits_arg            = {})
    {
        return wrap_scan_error(
            code_arg,
            forward_scan_unicode_error{
                .detail
                = basic_unicode_error{.char32_character = char32_arg, .character_type = to_enum<InputChar>()}
        },
            n_hex_digits_read_arg,
            n_hex_digits_required_arg,
            hex_digits_arg
        );
    };
    if (iterator_arg == itt_end_arg)
    {
        return fail<Return_Reason>(
            [&]
            {
                return make_error(end_of_input);
            }
        );
    }
    pair<basic_string<OutputChar>, IteratorType> return_value
        = make_pair(basic_string<OutputChar>(), iterator_arg);
    auto& [rv_str, local_itt]{return_value};
    // Grab next char32_t
    const auto next_char_1_opt
        = forward_scan_for_next_char32<Return_Reason>(local_itt, itt_end_arg);
    if (not next_char_1_opt.has_value())
    {
        return fail_from<Return_Reason>(
            next_char_1_opt,
            [&](const forward_scan_unicode_error& e)
            {
                return wrap_scan_error(invalid_unicode_char, e);
            }
        );
    }
    std::advance(local_itt, next_char_1_opt.value().second);
    auto& next_char_1 = next_char_1_opt.value().first;
    if (next_char_1 != U'\\')
    {
        if constexpr (same_as<OutputChar, char>)
        {
            if (next_char_1 > ascii_limit<char32_t>)
            {
                return fail<Return_Reason>(
                    [&]
                    {
                        return make_error(ascii_out_of_range, next_char_1);
                    }
                );
            }
            unchecked_ascii_append(rv_str, next_char_1);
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
            return fail<Return_Reason>(
                [&]
                {
                    return make_error(escape_char_then_end_of_input);
                }
            );
        }

        const auto next_char_2_opt
            = forward_scan_for_next_char32<Return_Reason>(
                local_itt, itt_end_arg
            );
        if (not next_char_2_opt.has_value())
        {
            return fail_from<Return_Reason>(
                next_char_2_opt,
                [&](const forward_scan_unicode_error& e)
                {
                    return wrap_scan_error(
                        escape_char_then_unable_to_extract_unicode, e
                    );
                }
            );
        }
        std::advance(local_itt, next_char_2_opt.value().second);
        auto& next_char_2 = next_char_2_opt.value().first;
        // If it matches any of the special characters, that's what
        // is outputted.
        const auto it     = ranges::find(
            escape_sequences, next_char_2, &pair<char8_t, char8_t>::first
        );
        if (it != ranges::end(escape_sequences))
        {
            // All special chars are ASCII.
            unchecked_ascii_append(rv_str, it->second);
        }
        else
        {
            // Getting ready to read some hex. First check that the
            // letter is correct for the output type, and get how many hex
            // digits to read.
            const auto hex_escapes
                = get_hex_escape_sequences(same_as<OutputChar, char>);
            const auto hex_escape_it = ranges::find(
                hex_escapes, next_char_2, &pair<char8_t, size_t>::first
            );
            if (hex_escape_it == hex_escapes.end())
            {
                return fail<Return_Reason>(
                    [&]
                    {
                        return make_error(
                            unrecognised_escape_char, next_char_2
                        );
                    }
                );
            }
            const size_t        n_chars_to_read{hex_escape_it->second};
            std::array<char, 8> hex_digits{};
            std::uint32_t       hex_value{0};
            for (size_t idx{0}; idx < n_chars_to_read; ++idx)
            {
                if (local_itt == itt_end_arg)
                {
                    return fail<Return_Reason>(
                        [&]
                        {
                            return make_error(
                                reading_hex_end_of_input_found,
                                U'\0',
                                idx,
                                n_chars_to_read,
                                hex_digits
                            );
                        }
                    );
                }
                // Hex digits are always a single ASCII code unit, so check
                // the unit directly. The full scan is only needed to work
                // out what went wrong.
                const char32_t unit{static_cast<char32_t>(
                    static_cast<char_underlying_type_t<InputChar>>(*local_itt)
                )};
                if (const auto digit = hex_digit_value(unit))
                {
                    hex_digits[idx] = static_cast<char>(unit);
                    hex_value       = (hex_value << 4) | *digit;
                    ++local_itt;
                    continue;
                }
                const auto next_char_n_opt
                    = forward_scan_for_next_char32<Return_Reason>(
                        local_itt, itt_end_arg
                    );
                if (not next_char_n_opt.has_value())
                {
                    return fail_from<Return_Reason>(
                        next_char_n_opt,
                        [&](const forward_scan_unicode_error& e)
                        {
                            return wrap_scan_error(
                                reading_hex_unable_to_extract_unicode,
                                e,
                                idx,
                                n_chars_to_read,
                                hex_digits
                            );
                        }
                    );
                }
                return fail<Return_Reason>(
                    [&]
                    {
                        return make_error(
                            invalid_hex_digit,
                            next_char_n_opt->first,
                            idx,
                            n_chars_to_read,
                            hex_digits
                        );
                    }
                );
            }
            const char32_t encoded_char{hex_value};
            if (next_char_2 == U'x')
            {
                rv_str.push_back(static_cast<OutputChar>(encoded_char));
                return return_value;
            }
            if constexpr (sizeof(OutputChar) < sizeof(char32_t))
            {
                // UTF-8 and UTF-16 can't encode anything beyond the Unicode
                // limit.
                if (encoded_char > char32_limit<char32_t>)
                {
                    return fail<Return_Reason>(
                        [&]
                        {
                            return make_error(
                                invalid_unicode_after_conversion,
                                encoded_char,
                                0,
                                n_chars_to_read,
                                hex_digits
                            );
                        }
                    );
                }
            }
            add_char_to_unicode_string(encoded_char, rv_str);
        }
    }
    return return_value;
}
template <typename OutputChar, typename InputChar>
requires is_char_type_c<OutputChar> && is_char_type_c<InputChar>
constexpr void
    to_formatted_unicode_string_append_impl(
        const std::basic_string_view<InputChar> sv,
        std::basic_string<OutputChar>&          return_value
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    using namespace UB_NS_CONST;
    constexpr auto padding        = same_as<char, InputChar>
                                        ? hex_padding::exactly_two
                                        : hex_padding::value_based;
    constexpr auto prefix         = same_as<char, InputChar>
                                        ? str_prefix::slash_x
                                        : str_prefix::arg_dependant;

    auto           append_escaped = [&](const auto char_arg)
    {
        unchecked_ascii_append(
            return_value, make_hex_from_char<padding, prefix>(char_arg)
        );
    };
    auto append_char = [&](const char32_t char_arg)
    {
        if (auto special_char
            = special_char_as_string<InputChar, padding, prefix>(char_arg))
        {
            unchecked_ascii_append(return_value, special_char.value());
            return;
        }
        if constexpr (same_as<OutputChar, char>)
        {
            if (char_arg > ascii_limit<char32_t>)
            {
                append_escaped(char_arg);
            }
            else
            {
                unchecked_ascii_append(return_value, char_arg);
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
                 = UB_NS_INTERNAL::next_char32_and_increment_iterator<
                     false,
                     decltype(itt_var)>(itt_var, end_const);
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
}
template <typename InputChar, hex_padding Hex_Padding, str_prefix Str_Prefix>
requires is_char_type_c<InputChar>
constexpr std::optional<std::u8string>
    special_char_as_string(
        const char32_t char_arg
    ) noexcept
{
    using namespace std;
    // These characters have a set return value, which we convert to the
    // correct type.
    const auto escape_it = ranges::find(
        escape_sequences, char_arg, &pair<char8_t, char8_t>::second
    );
    if (escape_it != ranges::end(escape_sequences))
    {
        return u8string{u8'\\', escape_it->first};
    }
    using range                  = pair<char32_t, char32_t>;
    // The array contains ranges of characters that should be printed as
    // hex.
    constexpr auto arr_to_search = []
    {
        if constexpr (same_as<InputChar, char>)
        {
            return array{
                range{0x0000, 0x001F},
                range{0x007F, 0x00FF}
            };
        }
        else
        {
            return array{
                range{0x0000, 0x001F},
                range{0x007F, 0x00A0},
                range{0x00AD, 0x00AD},
                range{0x061C, 0x061C}, // arabic letter mark
                range{0x1680, 0x1680}, // ogham space mark
                range{0x180E, 0x180E}, // mongolian vowel separator
                range{0x2000, 0x200F}, // en quad .. right-to-left mark
                range{
                      0x2028, 0x202F
                }, // line separator .. narrow no-break space
                range{0x205F, 0x205F}, // medium mathematical space
                range{0x2060, 0x2069}, // word joiner .. pop directional isolate
                range{0x3000, 0x3000}, // ideographic space
                range{0xFEFF, 0xFEFF}, // byte order mark
                range{0xFFF9, 0xFFFB}, // interlinear annotation anchor ..
                                       // terminator
                range{0xFFFD, 0xFFFD}  // replacement character
            };
        }
    }();
    const auto it
        = ranges::lower_bound(arr_to_search, char_arg, {}, &range::second);
    // If the character is not within any of the ranges given, return
    // nullopt.
    return (it != ranges::end(arr_to_search) && char_arg >= it->first)
               ? make_optional(
                     make_hex_from_char<Hex_Padding, Str_Prefix>(char_arg)
                 )
               : nullopt;
}

UNICODE_BRIDGE_INTERNAL_NS_END

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
