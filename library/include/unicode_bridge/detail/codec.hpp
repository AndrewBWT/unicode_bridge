#pragma once
/**
 * @file
 * @brief Internal: encoding and decoding of UTF-8, UTF-16 and UTF-32.
 */
#include <algorithm>
#include <array>
#include <expected>
#include <iterator>
#include <optional>
#include <utility>
#include "unicode_bridge/constants.hpp"
#include "unicode_bridge/detail/error_types.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

UNICODE_BRIDGE_INTERNAL_NS_BEGIN

/*!
 * @brief Concept that recognises Error as any error type in unicode_bridge,
 * including basic_unicode_error and forward_scan_unicode_error, which are
 * only ever found inside the others.
 *
 * @tparam Error The type parameter to check.
 */
template <typename Error>
concept is_any_error_type_c
    = is_error_type_c<Error> || std::same_as<Error, basic_unicode_error>
      || std::same_as<Error, forward_scan_unicode_error>;
/*!
 * @brief Concept that recognises MakeError as something that can be called
 * with no arguments, and returns one of unicode_bridge's error types.
 *
 * @tparam MakeError The type parameter to check.
 */
template <typename MakeError>
concept makes_error_c
    = std::invocable<MakeError&>
      && is_any_error_type_c<
          std::remove_cvref_t<std::invoke_result_t<MakeError&>>>;

template <bool Return_Reason, typename MakeError>
requires makes_error_c<MakeError>
constexpr auto
    fail(
        MakeError make_error_arg
    )
{
    if constexpr (Return_Reason)
    {
        return std::unexpected(make_error_arg());
    }
    else
    {
        return std::nullopt;
    }
}

/*!
 * @brief Converts the error in result_arg to another error type, or returns
 * result_arg unchanged when Return_Reason is false (it holds no error).
 *
 * @tparam Return_Reason Whether result_arg is a std::expected (true) or a
 * std::optional (false).
 * @tparam Result The type of result_arg.
 * @tparam ConvertError Converts one error type into another.
 * @param result_arg The result whose error is converted.
 * @param convert_error_arg The conversion.
 * @return result_arg, with its error converted.
 */
template <bool Return_Reason, typename Result, typename ConvertError>
constexpr auto
    convert_error(
        Result&&     result_arg,
        ConvertError convert_error_arg
    )
{
    if constexpr (Return_Reason)
    {
        return std::forward<Result>(result_arg)
            .transform_error(convert_error_arg);
    }
    else
    {
        return std::forward<Result>(result_arg);
    }
}

/*!
 * @brief `true` for with_error, `false` for no_error: the Return_Reason value
 * a policy maps to.
 *
 * @tparam Policy with_error or no_error.
 */
template <result_policy_c Policy>
inline constexpr bool return_reason_v = std::same_as<Policy, with_error>;

/*!
 * @brief Like fail(), for an error built from a failed scan's error.
 *
 * Only reads scan_result_arg.error() when Return_Reason is true, so it can be
 * used when the scan returned a `std::optional`.
 *
 * @tparam Return_Reason Whether to build the error.
 * @tparam ScanResult The type of scan_result_arg.
 * @tparam WrapError Builds the error from the scan's error.
 * @param scan_result_arg The failed scan's result.
 * @param wrap_error_arg Builds the error from the scan's error.
 * @return The error, or `std::nullopt`.
 */
template <bool Return_Reason, typename ScanResult, typename WrapError>
constexpr auto
    fail_from(
        const ScanResult& scan_result_arg,
        WrapError         wrap_error_arg
    )
{
    if constexpr (Return_Reason)
    {
        return std::unexpected(wrap_error_arg(scan_result_arg.error()));
    }
    else
    {
        return std::nullopt;
    }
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

template <bool Return_Reason, typename Result, typename AppendFn>
requires std::default_initializable<Result> && std::movable<Result>
         && append_function_c<AppendFn, Result>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<Result, append_error_t<AppendFn, Result>>,
    std::optional<Result>>
    run_append(
        AppendFn append_arg
    )
{
    Result result_var;
    if (auto error_opt = append_arg(result_var); error_opt.has_value())
    {
        if constexpr (Return_Reason)
        {
            return std::unexpected(std::move(*error_opt));
        }
        else
        {
            return std::nullopt;
        }
    }
    return result_var;
}

/*!
 * @brief Runs an append function on an existing string, and reports whether
 * it succeeded and how many code units it appended.
 *
 * @tparam Output The type of the string appended to.
 * @tparam AppendFn The append function. Takes an `Output&`, and returns a
 * `std::optional` of an error: empty on success.
 * @param output_arg The string to append to.
 * @param append_arg The append function.
@return An append_result, or with Return_Reason an append_error_result holding
the error.
 */
template <bool Return_Reason, typename Output, typename AppendFn>
requires append_function_c<AppendFn, Output>
constexpr auto
    run_append_to(Output& output_arg, AppendFn append_arg);
/*!
 * @brief Checks whether a single code unit is ASCII.
 *
 * @tparam CharT The character type.
 * @param char_arg The code unit to check.
 * @return `true` if char_arg is between 0x00 and 0x7F.
 */
template <typename CharT>
requires is_char_type_c<CharT>
constexpr bool
    is_ascii_char(
        const CharT char_arg
    ) noexcept
{
    using namespace UB_NS_CONST;
    using Underlying = char_underlying_type_t<CharT>;
    // Viewed as unsigned, a negative (signed) char is above the limit.
    return static_cast<Underlying>(char_arg)
           <= static_cast<Underlying>(ascii_limit<CharT>);
}
enum class hex_padding
{
    full_width,  // 2 * sizeof(T).
    min_four,    // Minimum 4.
    value_based, // Minimum 2/4/8, by whether the value fits in 8/16/32 bits.
    exactly_two, // Exactly 2.
};

enum class str_prefix
{
    unicode_plus,  // U+
    zero_x,        // 0x
    arg_dependant, // If Unicode char fits in 8/16/32 bits -> \x/\u/\U
    slash_x,       // \x
};

template <hex_padding Hex_Mode, str_prefix Prefix_Mode, typename T>
requires is_char_type_c<T>
constexpr std::u8string
    make_hex_from_char(
        const T char_arg
    )
{
    using namespace std;
    using namespace UB_NS_CONST;
    using Underlying = char_underlying_type_t<T>;
    constexpr u8string_view digits_as_chars{u8"0123456789ABCDEF"};
    const Underlying        value_as_uint{static_cast<Underlying>(char_arg)};
    // The number of hex digits the value needs as an escape sequence: 2 if
    // it is ASCII, 4 if it fits in 16 bits, otherwise 8. Never more than T
    // can hold. Used by value_based and arg_dependant.
    const size_t value_width{
        min(static_cast<uint32_t>(value_as_uint) <= ascii_limit<char32_t>
                ? size_t{2}
            : static_cast<uint32_t>(value_as_uint)
                    <= single_char16_limit_and_three_char8_limit<char32_t>
                ? size_t{4}
                : size_t{8},
            sizeof(T) * 2)
    };
    u8string result_value;
    if constexpr (Prefix_Mode == str_prefix::slash_x)
    {
        result_value.append(u8"\\x");
    }
    else if constexpr (Prefix_Mode == str_prefix::unicode_plus)
    {
        result_value.append(u8"U+");
    }
    else if constexpr (Prefix_Mode == str_prefix::zero_x)
    {
        result_value.append(u8"0x");
    }
    else if constexpr (Prefix_Mode == str_prefix::arg_dependant)
    {
        result_value.append(
            value_width == 2   ? u8"\\x"
            : value_width == 4 ? u8"\\u"
                               : u8"\\U"
        );
    }
    // The digits, least significant first.
    array<char8_t, sizeof(Underlying) * 2> digits{};
    size_t                                 n_digits{0};
    Underlying                             remaining{value_as_uint};
    do
    {
        digits[n_digits++] = digits_as_chars[remaining & 0xF];
        remaining          = static_cast<Underlying>(remaining >> 4);
    }
    while (remaining != 0);
    const size_t min_digits{
        Hex_Mode == hex_padding::full_width    ? sizeof(T) * 2
        : Hex_Mode == hex_padding::exactly_two ? size_t{2}
        : Hex_Mode == hex_padding::min_four    ? size_t{4}
                                               : value_width
    };
    if (min_digits > n_digits)
    {
        result_value.append(min_digits - n_digits, u8'0');
    }
    for (size_t idx{n_digits}; idx > 0; --idx)
    {
        result_value.push_back(digits[idx - 1]);
    }
    return result_value;
}

template <typename T>
using forward_scan_result_t = std::expected<T, forward_scan_unicode_error>;
template <typename T>
requires utf32_char_c<T>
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

template <bool Return_Reason, typename T>
requires char_type_is_unicode_c<std::iter_value_t<T>>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::pair<char32_t, std::size_t>, next_char32_error>,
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
    if (is_ascii_char(leading_byte_arg))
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
    return 0; // Invalid leading byte.
}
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

template <bool Return_Reason, typename T>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::pair<char32_t, std::size_t>, basic_unicode_error>,
    std::optional<std::pair<char32_t, std::size_t>>>
    process_utf32(
        const T& current_iterator_arg
    )
{
    using namespace std;
    using CharT = iter_value_t<T>;
    const CharT character{*current_iterator_arg};
    if (is_invalid_char32(character))
    {
        return fail<Return_Reason>(
            [&]()
            {
                return basic_unicode_error{
                    .error_code = basic_unicode_error::
                        basic_unicode_error_code::invalid_utf32_code_point,
                    .char32_character = static_cast<char32_t>(character),
                    .character_type   = to_enum<CharT>()
                };
            }
        );
    }
    return make_pair(static_cast<char32_t>(character), 1);
}

template <bool Return_Reason, typename T>
requires char_type_is_unicode_c<std::iter_value_t<T>>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::pair<char32_t, std::size_t>, prev_char32_error>,
    std::optional<std::pair<char32_t, std::size_t>>>
    prev_char32_internal_with_iterator_checking(
        const T iterator_arg,
        const T iterator_begin_arg
    ) noexcept;
template <bool Return_Reason, typename T>
requires char_type_is_unicode_c<std::iter_value_t<T>>
constexpr std::conditional_t<
    Return_Reason,
    forward_scan_result_t<std::pair<char32_t, std::size_t>>,
    std::optional<std::pair<char32_t, std::size_t>>>
    forward_scan_for_next_char32(const T iterator_arg, const T itt_end_arg)
        noexcept;
template <bool Return_Reason, typename T>
requires char_type_is_unicode_c<std::iter_value_t<T>>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<char32_t, next_char32_error>,
    std::optional<char32_t>>
    next_char32_and_increment_iterator(T& iterator_arg, const T itt_end_arg)
        noexcept;
template <bool Return_Reason, typename T>
requires char_type_is_unicode_c<std::iter_value_t<T>>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<char32_t, prev_char32_error>,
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

template <bool Return_Reason, typename T>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::pair<char32_t, std::size_t>, basic_unicode_error>,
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
    auto mk_error =
        [&](const basic_unicode_error::basic_unicode_error_code error_code_arg)
    {
        return basic_unicode_error{
            .error_code = error_code_arg,
            .u8_code_points
            = u8_units_to_arr(sequence_begin_arg, sequence_length_arg),
            .char32_character = code_point_arg,
            .auxiliary_data   = static_cast<uint8_t>(sequence_length_arg),
            .character_type   = to_enum<std::iter_value_t<T>>()
        };
    };
    if (code_point_arg < code_point_limits[sequence_length_arg])
    {
        return fail<Return_Reason>(
            [&]()
            {
                return mk_error(basic_unicode_error::basic_unicode_error_code::
                                    overlong_encoding);
            }
        );
    }
    if (is_invalid_char32(code_point_arg))
    {
        return fail<Return_Reason>(
            [&]()
            {
                return mk_error(
                    basic_unicode_error::basic_unicode_error_code::
                        invalid_utf32_code_point_after_utf8_conversion
                );
            }
        );
    }
    return make_pair(code_point_arg, sequence_length_arg);
}
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr bool is_surrogate(const T char_arg) noexcept;
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr bool is_high_surrogate(const T char_arg) noexcept;
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
constexpr bool is_low_surrogate(const T char_arg) noexcept;
template <typename T>
constexpr char32_t
    decode_surrogate_pair(const T first_char_arg, const T second_char_arg)
        noexcept;

template <bool Return_Reason, typename Output, typename AppendFn>
requires append_function_c<AppendFn, Output>
constexpr auto
    run_append_to(
        Output&  output_arg,
        AppendFn append_arg
    )
{
    const std::size_t original_size{output_arg.size()};
    auto              error_opt{append_arg(output_arg)};
    const std::size_t written{output_arg.size() - original_size};
    if constexpr (Return_Reason)
    {
        return append_error_result<append_error_t<AppendFn, Output>>{
            .code_units_written = written, .error = std::move(error_opt)
        };
    }
    else
    {
        return append_result{
            .succeeded          = not error_opt.has_value(),
            .code_units_written = written
        };
    }
}
template <typename T>
requires utf32_char_c<T>
constexpr bool
    is_invalid_char32(
        const T char_arg
    ) noexcept
{
    using namespace UB_NS_CONST;
    // On some systems, wchar_t can be signed. So a code unit like 0xFFFF'FFFF
    // would be -1. Static cast ensures compliance.
    return is_surrogate<T>(char_arg)
           || static_cast<char32_t>(char_arg) > char32_limit<char32_t>;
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
    using namespace UB_NS_CONST;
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
        if (char_arg <= single_char16_limit_and_three_char8_limit<char32_t>)
        {
            put(char_arg);
        }
        else if (char_arg <= char32_limit<char32_t>)
        {
            const char32_t
                offset{char_arg - char16_offset_for_char32_conversion<char32_t>};
            put((offset >> 10) + high_surrogate_lower_value<char32_t>);
            put((offset & 0b0011'1111'1111)
                + low_surrogate_lower_value<char32_t>);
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
        if (char_arg <= ascii_limit<char32_t>)
        {
            put(char_arg);
        }
        else if (char_arg <= two_char8_limit<char32_t>)
        {
            put(0b1100'0000 | (char_arg >> 6));
            put(continuation | (char_arg & six_bits));
        }
        else if (char_arg
                 <= single_char16_limit_and_three_char8_limit<char32_t>)
        {
            put(0b1110'0000 | (char_arg >> 12));
            put(continuation | ((char_arg >> 6) & six_bits));
            put(continuation | (char_arg & six_bits));
        }
        else if (char_arg <= char32_limit<char32_t>)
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

template <bool Return_Reason, typename T>
requires char_type_is_unicode_c<std::iter_value_t<T>>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::pair<char32_t, std::size_t>, next_char32_error>,
    std::optional<std::pair<char32_t, std::size_t>>>
    next_char32_internal_with_iterator_checking(
        const T iterator_arg,
        const T itt_end_arg
    ) noexcept
{
    using namespace std;
    if (iterator_arg == itt_end_arg)
    {
        return fail<Return_Reason>(
            []
            {
                return next_char32_error{
                    .error_code
                    = next_char32_error::next_char32_error_code::iterator_end
                };
            }
        );
    }
    return convert_error<Return_Reason>(
        forward_scan_for_next_char32<Return_Reason>(iterator_arg, itt_end_arg),
        [](const forward_scan_unicode_error& e)
        {
            return next_char32_error{
                .error_code
                = next_char32_error::next_char32_error_code::unicode_error,
                .detail = e
            };
        }
    );
}

template <bool Return_Reason, typename T>
requires char_type_is_unicode_c<std::iter_value_t<T>>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<std::pair<char32_t, std::size_t>, prev_char32_error>,
    std::optional<std::pair<char32_t, std::size_t>>>
    prev_char32_internal_with_iterator_checking(
        const T iterator_arg,
        const T iterator_begin_arg
    ) noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    using CharT = std::iter_value_t<T>;
    if (iterator_arg == iterator_begin_arg)
    {
        return fail<Return_Reason>(
            []
            {
                return prev_char32_error{
                    .error_code
                    = prev_char32_error::prev_char32_error_code::iterator_end
                };
            }
        );
    }
    using enum prev_char32_error::prev_char32_error_code;

    const T prev = std::prev(iterator_arg);
    auto    make_error
        = [](const prev_char32_error::prev_char32_error_code code_arg,
             const basic_unicode_error&                      detail_arg)
    {
        return prev_char32_error{.detail = detail_arg, .error_code = code_arg};
    };

    auto wrap_basic_error = [&](const basic_unicode_error& e)
    {
        return make_error(base_unicode_error, e);
    };
    // The UTF-16 code units of an error.
    auto u16_detail = [](const std::array<char16_t, 2> code_units_arg)
    {
        return basic_unicode_error{
            .u16_code_points = code_units_arg,
            .character_type  = to_enum<CharT>()
        };
    };
    if constexpr (utf32_char_c<CharT>)
    {
        return convert_error<Return_Reason>(
            process_utf32<Return_Reason>(prev), wrap_basic_error
        );
    }
    else if constexpr (utf16_char_c<CharT>)
    {
        const char16_t last{static_cast<char16_t>(*prev)};

        if (is_low_surrogate(last))
        {
            if (prev == iterator_begin_arg)
            {
                return fail<Return_Reason>(
                    [&]
                    {
                        return make_error(
                            low_surrogate_then_start_of_stream,
                            u16_detail({last})
                        );
                    }
                );
            }
            const T        prev2 = std::prev(prev);
            const char16_t first{static_cast<char16_t>(*prev2)};
            if (not is_high_surrogate(first))
            {
                return fail<Return_Reason>(
                    [&]
                    {
                        return make_error(
                            low_surrogate_not_preceded_by_high_surrogate,
                            u16_detail({first, last})
                        );
                    }
                );
            }
            return make_pair(decode_surrogate_pair(first, last), 2);
        }
        else if (is_high_surrogate(last))
        {
            return fail<Return_Reason>(
                [&]
                {
                    return make_error(
                        unexpected_high_surrogate, u16_detail({last})
                    );
                }
            );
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
        // The code units scanned so far, from scan onwards.
        auto u8_detail = [&](const std::size_t n_units_arg)
        {
            return basic_unicode_error{
                .u8_code_points = u8_units_to_arr(scan, n_units_arg),
                .auxiliary_data = static_cast<uint8_t>(n_continuation),
                .character_type = to_enum<CharT>()
            };
        };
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
                    return fail<Return_Reason>(
                        [&]
                        {
                            return make_error(
                                no_valid_leading_byte_found,
                                basic_unicode_error{
                                    .u8_code_points = u8_units_to_arr(scan, 4),
                                    .character_type = to_enum<CharT>()
                                }
                            );
                        }
                    );
                }
            }
            else
            {
                const size_t sequence_length = utf8_sequence_length(byte);
                if (sequence_length == 0)
                {
                    // Non-continuation, non-leading byte encountered
                    // mid-scan
                    return fail<Return_Reason>(
                        [&]
                        {
                            return make_error(
                                invalid_utf8_byte, u8_detail(n_continuation + 1)
                            );
                        }
                    );
                }
                if (sequence_length - 1 != n_continuation)
                {
                    return fail<Return_Reason>(
                        [&]
                        {
                            return make_error(
                                leading_byte_sequence_length_mismatch,
                                u8_detail(n_continuation + 1)
                            );
                        }
                    );
                }
                char32_t code_point
                    = leading_byte_data_bits(byte, sequence_length);
                // Accumulate continuation bytes - validity already
                // checked above.
                T local{scan};
                for (size_t idx{0}; idx < sequence_length - 1; ++idx)
                {
                    ++local;
                    accumulate_continuation_byte(
                        code_point, static_cast<char8_t>(*local)
                    );
                }
                return convert_error<Return_Reason>(
                    check_decoded_utf8_codepoint<Return_Reason>(
                        scan, sequence_length, code_point
                    ),
                    wrap_basic_error
                );
            }
        }

        // Reached iterator_begin_arg without finding a leading byte
        return fail<Return_Reason>(
            [&]
            {
                return make_error(
                    iterator_begin_reached_before_leading_byte,
                    u8_detail(n_continuation)
                );
            }
        );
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
template <bool Return_Reason, typename T>
requires char_type_is_unicode_c<std::iter_value_t<T>>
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
    using CharT = std::iter_value_t<T>;
    // Not using enum: its basic_unicode_error would hide the type.
    using code  = forward_scan_unicode_error::forward_scan_unicode_error_code;
    auto make_error
        = [](const code code_arg, const basic_unicode_error& detail_arg)
    {
        return forward_scan_unicode_error{
            .error_code = code_arg, .detail = detail_arg
        };
    };
    auto wrap_basic_error = [&](const basic_unicode_error& e)
    {
        return make_error(code::basic_unicode_error, e);
    };
    // The UTF-16 code units of an error.
    auto u16_detail = [](const std::array<char16_t, 2> code_units_arg)
    {
        return basic_unicode_error{
            .u16_code_points = code_units_arg,
            .character_type  = to_enum<CharT>()
        };
    };
    if constexpr (same_as<CharT, char8_t>)
    {
        const char8_t byte_1{*iterator_arg};
        if (is_ascii_char(byte_1))
        {
            return make_pair(static_cast<char32_t>(byte_1), 1);
        }
        const size_t code_point_size = utf8_sequence_length(byte_1);
        if (code_point_size == 0)
        {
            return fail<Return_Reason>(
                [&]
                {
                    return make_error(
                        code::invalid_leading_byte,
                        basic_unicode_error{
                            .u8_code_points = {byte_1},
                            .character_type = character_type_enum::utf8
                        }
                    );
                }
            );
        }
        // The first n_units_arg code units, as an error's detail.
        auto u8_detail = [&](const std::size_t n_units_arg)
        {
            return basic_unicode_error{
                .u8_code_points = u8_units_to_arr(iterator_arg, n_units_arg),
                .auxiliary_data = static_cast<uint8_t>(n_units_arg),
                .character_type = character_type_enum::utf8
            };
        };
        const size_t n_remaining{
            static_cast<size_t>(std::distance(iterator_arg, itt_end_arg))
        };
        if (n_remaining < code_point_size)
        {
            return fail<Return_Reason>(
                [&]
                {
                    return make_error(
                        code::truncated_sequence, u8_detail(n_remaining)
                    );
                }
            );
        }
        char32_t code_point = leading_byte_data_bits(byte_1, code_point_size);
        auto     local_iterator{iterator_arg};
        for (size_t idx{0}; idx < code_point_size - 1; ++idx)
        {
            ++local_iterator;
            const char8_t byte_n{*local_iterator};
            if (not is_utf8_continuation_byte(byte_n))
            {
                return fail<Return_Reason>(
                    [&]
                    {
                        return make_error(
                            code::invalid_continuation_byte,
                            u8_detail(code_point_size)
                        );
                    }
                );
            }
            accumulate_continuation_byte(code_point, byte_n);
        }
        return convert_error<Return_Reason>(
            check_decoded_utf8_codepoint<Return_Reason>(
                iterator_arg, code_point_size, code_point
            ),
            wrap_basic_error
        );
    }

    else if constexpr (utf16_char_c<CharT>)
    {
        auto           local_iterator{iterator_arg};
        const char16_t first_element{static_cast<char16_t>(*local_iterator)};
        if (is_high_surrogate(first_element))
        {
            if (std::distance(local_iterator, itt_end_arg) <= 1)
            {
                return fail<Return_Reason>(
                    [&]
                    {
                        return make_error(
                            code::high_surrogate_then_end_of_stream,
                            u16_detail({first_element})
                        );
                    }
                );
            }
            ++local_iterator;
            const char16_t second_element{static_cast<char16_t>(*local_iterator)
            };
            if (not is_low_surrogate(second_element))
            {
                return fail<Return_Reason>(
                    [&]
                    {
                        return make_error(
                            code::high_surrogate_not_followed_by_low_surrogate,
                            u16_detail({first_element, second_element})
                        );
                    }
                );
            }
            return make_pair(
                decode_surrogate_pair(first_element, second_element), 2
            );
        }
        else if (is_low_surrogate(first_element))
        {
            // Unpaired low surrogate
            return fail<Return_Reason>(
                [&]
                {
                    return make_error(
                        code::unexpected_low_surrogate,
                        u16_detail({first_element})
                    );
                }
            );
        }
        else
        {
            return make_pair(static_cast<char32_t>(first_element), 1);
        }
    }
    else if constexpr (utf32_char_c<CharT>)
    {
        return convert_error<Return_Reason>(
            process_utf32<Return_Reason>(iterator_arg), wrap_basic_error
        );
    }
    else
    {
        UNICODE_BRIDGE_STATIC_ASSERT(
            T, "forward_scan_for_next_char32 invalid for this character type"
        );
    }
}

template <bool Return_Reason, typename T>
requires char_type_is_unicode_c<std::iter_value_t<T>>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<char32_t, next_char32_error>,
    std::optional<char32_t>>
    next_char32_and_increment_iterator(
        T&      iterator_arg,
        const T itt_end_arg
    ) noexcept
{
    using namespace std;
    // Uses the transform of either std::expected or optional to convert the
    // "good result". Basically fmap (a much better name IMO).
    return next_char32_internal_with_iterator_checking<Return_Reason>(
               iterator_arg, itt_end_arg
    )
        .transform(
            [&](const pair<char32_t, size_t>& pair_arg)
            {
                std::advance(iterator_arg, pair_arg.second);
                return pair_arg.first;
            }
        );
}

template <bool Return_Reason, typename T>
requires char_type_is_unicode_c<std::iter_value_t<T>>
constexpr std::conditional_t<
    Return_Reason,
    std::expected<char32_t, prev_char32_error>,
    std::optional<char32_t>>
    prev_char32_and_decrement_iterator(
        T&      iterator_arg,
        const T iterator_begin_arg
    ) noexcept
{
    using namespace std;
    // fmap on either std::expected or std::optional.
    return prev_char32_internal_with_iterator_checking<Return_Reason>(
               iterator_arg, iterator_begin_arg
    )
        .transform(
            [&](const pair<char32_t, size_t>& pair_arg)
            {
                iterator_arg = std::prev(
                    iterator_arg,
                    static_cast<std::iter_difference_t<T>>(pair_arg.second)
                );
                return pair_arg.first;
            }
        );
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
    using namespace UB_NS_CONST;
    return char_arg >= high_surrogate_lower_value<T>
           && char_arg <= low_surrogate_upper_value<T>;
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
    using namespace UB_NS_CONST;
    return char_arg >= high_surrogate_lower_value<T>
           && char_arg <= high_surrogate_upper_value<T>;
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
    using namespace UB_NS_CONST;
    return char_arg >= low_surrogate_lower_value<T>
           && char_arg <= low_surrogate_upper_value<T>;
}
template <typename T>
constexpr char32_t
    decode_surrogate_pair(
        const T first_char_arg,
        const T second_char_arg
    ) noexcept
{
    using namespace UB_NS_CONST;
    return char16_offset_for_char32_conversion<char32_t>
           + (( static_cast<char32_t>(first_char_arg)
                - high_surrogate_lower_value<char32_t> )
              << 10)
           + (static_cast<char32_t>(second_char_arg)
              - low_surrogate_lower_value<char32_t>);
}

UNICODE_BRIDGE_INTERNAL_NS_END

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
