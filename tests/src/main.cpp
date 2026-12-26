#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>
#include <tuple>
#include <unicode_bridge.hpp>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace unicode_bridge_testing
{
    /*!
     * @brief Helper function to convert a unicode string into a std::string.
     * @tparam CharT The character type of the underlying input string.
     * @param str_arg The unicode string to encode into the return argument.
     * @return A std::string encoded with the bytes of the input argument, after its
     * been converted to a std::u8string.
     */
    template <typename CharT>
    inline std::string
        convert_unicode_to_string(
            const std::basic_string<CharT>& str_arg
        )
    {
        auto str_as_u8
            = unicode_bridge::to_formatted_unicode_string<char8_t>(str_arg);
        return std::string(str_as_u8.begin(), str_as_u8.end());
    }

    template <typename CharT>
    inline std::string
        convert_ascii_to_string(
            const std::basic_string<CharT>& str_arg
        )
    {
        auto str_as_u8 = unicode_bridge::to_formatted_unicode_string<char>(str_arg);
        return std::string(str_as_u8.begin(), str_as_u8.end());
    }

    inline void
        equal_basic_unicode_error(
            const unicode_bridge::basic_unicode_error& error_l_arg,
            const unicode_bridge::basic_unicode_error& error_r_arg
        )
    {
        using namespace std;
        auto arr_to_str = [](const std::array<char8_t, 4>& arr_arg)
            {
                auto& [char1, char2, char3, char4] {arr_arg};
                string rv{ "[" };
                rv.append(convert_unicode_to_string(u8string(1, char1)));
                rv.append(", ");
                rv.append(convert_unicode_to_string(u8string(1, char2)));
                rv.append(", ");
                rv.append(convert_unicode_to_string(u8string(1, char3)));
                rv.append(", ");
                rv.append(convert_unicode_to_string(u8string(1, char4)));
                rv.append("]");
                return rv;
            };
        REQUIRE(error_l_arg.error_code == error_r_arg.error_code);
        INFO(
            "error l arg code points = " << arr_to_str(error_l_arg.u8_code_points)
        );
        INFO(
            "error r arg code points = " << arr_to_str(error_r_arg.u8_code_points)
        );
        REQUIRE(error_l_arg.u8_code_points == error_r_arg.u8_code_points);
        REQUIRE(error_l_arg.char32_character == error_r_arg.char32_character);
        REQUIRE(error_l_arg.auxillary_data == error_r_arg.auxillary_data);
        REQUIRE(error_l_arg.u16_code_points == error_r_arg.u16_code_points);
        REQUIRE(error_l_arg.character_type == error_r_arg.character_type);
    }

    inline void
        equal_forward_unicode_error(
            const unicode_bridge::forward_scan_unicode_error& error_l_arg,
            const unicode_bridge::forward_scan_unicode_error& error_r_arg
        )
    {
        REQUIRE(error_l_arg.error_code == error_l_arg.error_code);
        equal_basic_unicode_error(error_l_arg.detail, error_r_arg.detail);
    }

    /*!
     * @brief Checks unicode errors are exactly the same. Generic function used in
     * many testing files.
     * @param error_l_arg First unicode_error argument.
     * @param error_r_arg Second unicode_error argument.
     */
    inline void
        equal_unicode_error(
            const unicode_bridge::unicode_conversion_error& error_l_arg,
            const unicode_bridge::unicode_conversion_error& error_r_arg
        )
    {
        REQUIRE(error_l_arg.character_index == error_r_arg.character_index);
        equal_forward_unicode_error(error_l_arg.detail, error_r_arg.detail);
    }

    inline void
        equal_next_char32_error(
            const unicode_bridge::next_char32_error& error_l_arg,
            const unicode_bridge::next_char32_error& error_r_arg
        )
    {
        REQUIRE(error_l_arg.error_code == error_r_arg.error_code);
        equal_forward_unicode_error(error_l_arg.detail, error_r_arg.detail);
    }

    inline void
        equal_prev_char32_error(
            const unicode_bridge::prev_char32_error& error_l_arg,
            const unicode_bridge::prev_char32_error& error_r_arg
        )
    {
        REQUIRE(error_l_arg.error_code == error_r_arg.error_code);
        equal_basic_unicode_error(error_l_arg.detail, error_r_arg.detail);
    }

    /*!
     * @brief A helper function that runs a function on all different string types:
     * std::basic_string, std::basic_string_view, and the char* variant of the
     * underlying string.
     *
     * It also calls on a singular char (if the argument given has a size of exactly
     * one).
     *
     * It will only call on a char*-type argument if the string itself does not
     * contain the character literal \0.
     *
     * This is because the string will not be understood properly by the underlying
     * library code - which converts char*-like parameters into basic_string_view's.
     *
     * @tparam T The type of the argument given. It is assumed that it is
     * std::basic_string of some type.
     * @tparam F The function type that is called using all the different string
     * types as its only argument.
     * @param function_to_call The function object called on all the differenst
     * string types.
     * @param string_arg The basic_string argument, used as a basis for all the
     * string conversions.
     */
    template <
        typename F,
        typename T,
        bool Run_Single_Char = true,
        bool Run_Char_Star = true>
    inline void
        run_all_string_types(
            const F function_to_call,
            T       string_arg
        )
    {
        using namespace std;
        using CharT = typename T::value_type;
        if constexpr (Run_Char_Star)
        {
            if (not string_arg.contains(static_cast<CharT>('\0')))
            {
                function_to_call.template operator()(string_arg.c_str());
            }
        }
        function_to_call.template operator()(basic_string_view<CharT>(string_arg));
        function_to_call.template operator()(string_arg);
        if constexpr (Run_Single_Char)
        {
            if (string_arg.size() == 1)
            {
                function_to_call.template operator()(string_arg[0]);
            }
        }
    }

    /*!
     * @brief Helper function to make a unicode string from a list of bytes and an
     * optional suffix string.
     * @tparam CharT The character type.
     * @param bytes_arg The bytes to intialise the string with.
     * @param suffix_arg The optional suffix string.
     * @return A std::basic_string<CharT> constructed from the arguments.
     */
    template <typename CharT>
    inline std::basic_string<CharT>
        mk_unicode(
            const std::initializer_list<CharT>& bytes_arg,
            const std::basic_string<CharT>& suffix_arg = std::basic_string<CharT>{}
        )
    {
        std::basic_string<CharT> result(bytes_arg);
        result.append(suffix_arg);
        return result;
    }

    /*!
     *
     * TODO: Can this be incorperated into mk_unicode, to create a more generalised
     * function?
     *
     * @brief
     * @param bytes_arg
     * @param suffix_arg
     * @return
     */
    inline std::string
        make_str(
            const std::initializer_list<char>& bytes_arg,
            const std::string& suffix_arg = std::string{}
        )
    {
        std::string result; // (bytes_arg);
        for (auto& character : bytes_arg)
        {
            result.push_back(static_cast<char>(character));
        }
        result.append(suffix_arg);
        return result;
    }

    /*!
     * @brief Given an input string and expected result, runs code that tests
     * convert_unicode_to_ascii and is_valid_Ascii return the correct results.
     * @tparam CharT The internal character type of string_arg
     * @param string_arg The input string to test.
     * @param expected_arg The expected result.
     */
    template <typename CharT>
    inline void
        convert_unicode_to_ascii_and_is_valid_ascii_testing_correct_result(
            const std::vector<std::pair<std::basic_string<CharT>, std::string>>&
            list_arg
        )
    {
        using namespace unicode_bridge;
        using namespace std;
        size_t idx{ 0 };
        for (auto&& [input_string, expected_output] : list_arg)
        {
            auto run_func = [&]<typename T>(const T input_arg)
            {
                auto check_func
                    = [&](const std::tuple<
                        // Used to catch non-caught exceptions. False is "major
                        // unknown failure".
                        bool,
                        // Result and optional error.
                        std::expected<std::string, unicode_to_ascii_error>>&
                        result_arg)
                    {
                        if (get<0>(result_arg) == false)
                        {
                            INFO("Unknown functio failure");
                            FAIL();
                        }
                        if (get<1>(result_arg).has_value())
                        {
                            REQUIRE((get<1>(result_arg).value()) == expected_output);
                        }
                        else
                        {
                            string output{ "Unexpected output: \"" };
                            output.append(convert_unicode_to_string(
                                get<1>(result_arg).error().message()
                            ));
                            output.append("\"");
                            FAIL(output);
                        }
                    };
                // Check input_arg is always valid ascii.
                REQUIRE(is_valid_ascii(input_arg) == true);
                auto result{ convert_unicode_to_ascii(input_arg) };
                check_func({ true, result });
                {
                    tuple<bool, expected<string, unicode_to_ascii_error>>
                        exception_args = { true, "" };
                    try
                    {
                        // Checks that with_exception also returns the correct
                        // value.
                        auto converted
                            = value_or_throw(convert_unicode_to_ascii(input_arg));
                        get<1>(exception_args) = converted;
                    }
                    catch (const unicode_bridge_exception<unicode_to_ascii_error>&
                        unexpected_exception)
                    {
                        get<1>(exception_args)
                            = unexpected(unexpected_exception.error());
                    }
                    catch (...)
                    {
                        get<0>(exception_args) = false;
                    }
                    check_func(exception_args);
                }
                {
                    string str{ "prefix" };
                    const auto res = convert_unicode_to_ascii_append(input_arg, str);
                    REQUIRE(res.succeeded);
                    REQUIRE(res.code_units_written == expected_output.size());
                    REQUIRE(str == "prefix" + expected_output);
                }
                {
                    tuple<bool, expected<string, unicode_to_ascii_error>> test_args
                        = { true, "" };
                    auto res = to_optional(convert_unicode_to_ascii(input_arg));
                    if (res.has_value())
                    {
                        get<1>(test_args) = res.value();
                    }
                    else
                    {
                        get<0>(test_args) = false;
                    }
                    check_func(test_args);
                }
            };
            ++idx;
            INFO(
                "The input is \"" << (convert_unicode_to_string(input_string))
                << "\""
            );
            INFO("Idx = " << idx);
            run_all_string_types(run_func, input_string);
        }
    }

    template <typename CharT>
    inline void
        convert_unicode_to_ascii_and_is_valid_ascii_testing_failure(
            const std::vector<std::tuple<
            std::basic_string<CharT>,
            unicode_bridge::unicode_to_ascii_error,
            std::string>>&list_arg
        )
    {
        using namespace unicode_bridge;
        using namespace std;
        size_t idx{ 0 };
        for (auto&& [input_string, output_error, partial_str_res] : list_arg)
        {
            auto run_func = [&]<typename T>(const T input_arg)
            {
                auto check_func
                    = [&](const std::tuple<
                        // Used to catch non-caught exceptions. False is "major
                        // unknown failure".
                        bool,
                        // Catches the half-created output.
                        std::optional<std::pair<std::string, std::size_t>>,
                        // Result and optional error.
                        std::expected<
                        std::string,
                        optional<unicode_to_ascii_error>>>& result_arg)
                    {
                        if (get<0>(result_arg) == false)
                        {
                            INFO("Unknown functio failure");
                            FAIL();
                        }
                        if (get<2>(result_arg).has_value())
                        {
                            string output{
                                "Unexpected successful convert_unicode_to_ascii "
                                "conversion. std::string result is \""
                            };
                            output.append(get<2>(result_arg).value());
                            output.append("\"");
                            FAIL(output);
                        }
                        else
                        {
                            // Otherwise, test that the failure is the one expected.
                            if (get<2>(result_arg).error().has_value())
                            {
                                auto& failure_result{ get<2>(result_arg).error().value()
                                };
                                INFO(unicode_print(failure_result.message(input_string))
                                );
                                REQUIRE(
                                    failure_result.error_code == output_error.error_code
                                );
                                equal_unicode_error(
                                    failure_result.detail, output_error.detail
                                );
                                if (get<1>(result_arg).has_value())
                                {
                                    REQUIRE(
                                        (get<1>(result_arg).value().first)
                                        == partial_str_res
                                    );
                                    REQUIRE(
                                        (get<1>(result_arg).value().second)
                                        == (get<2>(result_arg)
                                            .error()
                                            .value()
                                            .detail
                                            .partial_output_size)
                                    );
                                }
                            }
                            else
                            {
                                SUCCEED();
                            }
                        }
                    };
                // Check input is always invalid ascii.
                REQUIRE(is_valid_ascii(input_arg) == false);
                {
                    auto result{ convert_unicode_to_ascii(input_arg) };
                    check_func({ true, std::nullopt, result });
                }
                {
                    tuple<
                        bool,
                        optional<pair<string, size_t>>,
                        expected<string, optional<unicode_to_ascii_error>>>
                        to_check_arg = { true, std::nullopt, "" };

                    try
                    {
                        // Checks that with_exception also returns the correct
                        // value.
                        auto converted2
                            = value_or_throw(convert_unicode_to_ascii(input_arg));
                        get<2>(to_check_arg) = converted2;
                    }
                    catch (const unicode_bridge_exception<unicode_to_ascii_error>&
                        unexpected_exception)
                    {
                        get<2>(to_check_arg)
                            = unexpected(unexpected_exception.error());
                    }
                    catch (...)
                    {
                        get<0>(to_check_arg) = false;
                    }
                    check_func(to_check_arg);
                }
                {
                    string str_result{ "prefix" };
                    const auto result
                        = convert_unicode_to_ascii_append(input_arg, str_result);
                    REQUIRE(not result.succeeded);
                    REQUIRE(str_result == "prefix" + partial_str_res);
                    REQUIRE(result.code_units_written == partial_str_res.size());
                }
                {
                    auto result = to_optional(convert_unicode_to_ascii(input_arg));
                    check_func(
                        { true,
                         std::nullopt,
                         result.has_value()
                             ? expected<string, optional<unicode_to_ascii_error>>(
                                   result.value()
                               )
                             : unexpected(std::nullopt) }
                    );
                }
            };
            ++idx;
            INFO(
                "The input is \"" << (convert_unicode_to_string(input_string))
                << "\""
            );
            INFO("Idx = " << idx);
            run_all_string_types(run_func, input_string);
        }
    }
} // namespace unicode_bridge_testing

namespace unicode_bridge_test_cases
{
    template <typename CharT, typename CharU>
    inline std::basic_string<CharT>
        spl_convert(
            const std::basic_string<CharU>& str_arg
        )
    {
        using namespace std;
        if constexpr (same_as<CharT, CharU>)
        {
            return str_arg;
        }
        else if constexpr (sizeof(CharT) == sizeof(CharU))
        {
            return basic_string<CharT>(str_arg.begin(), str_arg.end());
        }
        else
        {
            return basic_string<CharT>{};
        }
    }

    template <typename CharT>
    inline std::basic_string<CharT>
        get_unicode(
            const std::tuple<std::u8string, std::u16string, std::u32string>&
            tuple_arg
        )
    {
        using namespace std;
        auto& [u8, u16, u32] {tuple_arg};
        if constexpr (same_as<char8_t, CharT>)
        {
            return u8;
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            return u16;
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            return u32;
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                return spl_convert<wchar_t>(u16);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                return spl_convert<wchar_t>(u32);
            }
            else
            {
                return wstring{};
            }
        }
    }

    template <typename CharT>
    std::vector<std::pair<std::basic_string<CharT>, std::string>>
        get_valid_convert_unicode_to_ascii_and_is_valid_ascii_data()
    {
        using namespace std;
        initializer_list<pair<tuple<u8string, u16string, u32string>, string>>
            valid_data_to_test = {
                { { u8"", u"", U"" },       "" },
                { { u8"hi", u"hi", U"hi" }, "hi" }
        };
        vector<pair<basic_string<CharT>, string>> rv;
        for (auto& [unicode_strs, str] : valid_data_to_test)
        {
            rv.push_back(make_pair(get_unicode<CharT>(unicode_strs), str));
        }
        return rv;
    }

    inline unicode_bridge::forward_scan_unicode_error
        mk_invalid_leading_byte(
            const char8_t invalid_byte_arg
        )
    {
        using namespace unicode_bridge;
        return forward_scan_unicode_error{
            forward_scan_unicode_error::forward_scan_unicode_error_code::
                invalid_leading_byte,
            basic_unicode_error{
                                .u8_code_points = { invalid_byte_arg },
                                .character_type = character_type_enum::utf8
            }
        };
    }

    inline unicode_bridge::forward_scan_unicode_error
        mk_truncated_sequence(
            const std::array<char8_t, 4>& chars_arg,
            const unicode_bridge::forward_scan_unicode_error::
            truncated_sequence_sub_error sub_error_arg
        )
    {
        using namespace unicode_bridge;
        return forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                truncated_sequence, .detail = basic_unicode_error{
                .u8_code_points = chars_arg,
                .auxillary_data = std::to_underlying(sub_error_arg),
                .character_type = character_type_enum::utf8
            } };
    }

    inline unicode_bridge::forward_scan_unicode_error
        mk_invalid_continuation_byte(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const unicode_bridge::forward_scan_unicode_error::
            invalid_continuation_byte_sub_error sub_error_enum_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                invalid_continuation_byte, .detail = basic_unicode_error{
                .u8_code_points = u8_code_points_arg,
                .auxillary_data = std::to_underlying(sub_error_enum_arg),
                .character_type = character_type_enum::utf8
            } };
    }

    inline unicode_bridge::forward_scan_unicode_error
        mk_overlong_encoding(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const std::uint8_t            code_points_encountered_arg,
            const char32_t                char32_character_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                basic_unicode_error, .detail = basic_unicode_error{
                .error_code
                = basic_unicode_error::basic_unicode_error_code::overlong_encoding,
                .u8_code_points = u8_code_points_arg,
                .char32_character = char32_character_arg,
                .auxillary_data = code_points_encountered_arg,
                .character_type = character_type_enum::utf8
            } };
    }

    inline unicode_bridge::forward_scan_unicode_error
        mk_invalid_utf32_code_point_after_utf8_conversion(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const std::uint8_t            code_points_encountered_arg,
            const char32_t                char32_character_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                basic_unicode_error, .detail = basic_unicode_error{
                .error_code = basic_unicode_error::basic_unicode_error_code::
                    invalid_utf32_code_point_after_utf8_conversion,
                .u8_code_points = u8_code_points_arg,
                .char32_character = char32_character_arg,
                .auxillary_data = static_cast<uint8_t>(code_points_encountered_arg),
                .character_type = character_type_enum::utf8
            } };
    }

    inline unicode_bridge::forward_scan_unicode_error
        mk_high_surrogate_then_end_of_stream(
            const char16_t char16_character_arg,
            const bool     is_wchar_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                high_surrogate_then_end_of_stream, .detail = basic_unicode_error{
                .u16_code_points = { char16_character_arg },
                .character_type = is_wchar_arg ? character_type_enum::utf16_wchar
                                                : character_type_enum::utf16
            } };
    }

    inline unicode_bridge::forward_scan_unicode_error
        mk_high_surrogate_not_followed_by_low_surrogate(
            const char16_t char16_first_char_arg,
            const char16_t char16_second_char_arg,
            const bool     is_wchar_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                high_surrogate_not_followed_by_low_surrogate, .detail = basic_unicode_error{
                .u16_code_points = { char16_first_char_arg, char16_second_char_arg },
                .character_type = is_wchar_arg ? character_type_enum::utf16_wchar
                                                : character_type_enum::utf16
            } };
    }

    inline unicode_bridge::forward_scan_unicode_error
        mk_unexpected_low_surrogate(
            const char16_t char16_character_arg,
            const bool     is_wchar_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                unexpected_low_surrogate, .detail = basic_unicode_error{
                .u16_code_points = { char16_character_arg },
                .character_type = is_wchar_arg ? character_type_enum::utf16_wchar
                                                : character_type_enum::utf16
            } };
    }

    inline unicode_bridge::forward_scan_unicode_error
        mk_invalid_utf32_code_point(
            const char32_t char32_character_arg,
            const bool     is_wchar_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                basic_unicode_error, .detail = basic_unicode_error{
                .error_code = basic_unicode_error::basic_unicode_error_code::
                    invalid_utf32_code_point,
                .char32_character = char32_character_arg,
                .character_type = is_wchar_arg ? character_type_enum::utf32_wchar
                                                 : character_type_enum::utf32
            } };
    }

    inline unicode_bridge::prev_char32_error
        mk_prev_invalid_utf32_code_point_after_utf8_conversion(
            const std::array<char8_t, 4>& u8_code_points_arg,
            const std::uint8_t            code_points_encountered_arg,
            const char32_t                char32_character_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return prev_char32_error{ .detail = basic_unicode_error{
                .error_code = basic_unicode_error::basic_unicode_error_code::
                    invalid_utf32_code_point_after_utf8_conversion,
                .u8_code_points = u8_code_points_arg,
                .char32_character = char32_character_arg,
                .auxillary_data = code_points_encountered_arg,
                .character_type = character_type_enum::utf8
            }, .error_code = prev_char32_error::prev_char32_error_code::base_unicode_error };
    }

    inline unicode_bridge::prev_char32_error
        mk_prev_low_surrogate_then_start_of_stream(
            const char16_t last_element_arg,
            const bool     is_wchar_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return prev_char32_error{ .detail = basic_unicode_error{
                .u16_code_points = { last_element_arg },
                .character_type = is_wchar_arg ? character_type_enum::utf16_wchar
                                                : character_type_enum::utf16
            }, .error_code = prev_char32_error::prev_char32_error_code::low_surrogate_then_start_of_stream };
    }

    inline unicode_bridge::prev_char32_error
        mk_prev_low_surrogate_not_preceded_by_high_surrogate(
            const char16_t first_element_arg,
            const char16_t last_element_arg,
            const bool     is_wchar_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return prev_char32_error{ .detail = basic_unicode_error{
                .u16_code_points = { first_element_arg, last_element_arg },
                .character_type = is_wchar_arg ? character_type_enum::utf16_wchar
                                                : character_type_enum::utf16
            }, .error_code = prev_char32_error::prev_char32_error_code::low_surrogate_not_preceded_by_high_surrogate };
    }

    inline unicode_bridge::prev_char32_error
        mk_prev_unexpected_high_surrogate(
            const char16_t last_element_arg,
            const bool     is_wchar_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return prev_char32_error{ .detail = basic_unicode_error{
                .u16_code_points = { last_element_arg },
                .character_type = is_wchar_arg ? character_type_enum::utf16_wchar
                                                : character_type_enum::utf16
            }, .error_code = prev_char32_error::prev_char32_error_code::unexpected_high_surrogate };
    }

    inline unicode_bridge::prev_char32_error
        mk_prev_no_valid_leading_byte_found(
            const std::array<char8_t, 4>& array_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return prev_char32_error{ .detail = basic_unicode_error{
                .u8_code_points = array_arg,
                .character_type = character_type_enum::utf8
            }, .error_code = prev_char32_error::prev_char32_error_code::no_valid_leading_byte_found };
    }

    inline unicode_bridge::prev_char32_error
        mk_prev_leading_byte_sequence_length_mismatch(
            const std::array<char8_t, 4>& char8_arr_arg,
            const std::uint8_t            n_bytes_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return prev_char32_error{ .detail = basic_unicode_error{
                .u8_code_points = char8_arr_arg,
                .auxillary_data = n_bytes_arg,
                .character_type = character_type_enum::utf8
            }, .error_code = prev_char32_error::prev_char32_error_code::leading_byte_sequence_length_mismatch };
    }

    inline unicode_bridge::prev_char32_error
        mk_prev_invalid_utf8_byte(
            const std::array<char8_t, 4>& char8_arr_arg,
            const std::uint8_t            n_bytes_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return prev_char32_error{ .detail = basic_unicode_error{
                .u8_code_points = char8_arr_arg,
                .auxillary_data = n_bytes_arg,
                .character_type = character_type_enum::utf8
            }, .error_code = prev_char32_error::prev_char32_error_code::invalid_utf8_byte };
    }

    inline unicode_bridge::prev_char32_error
        mk_prev_iterator_begin_reached_before_leading_byte(
            const std::array<char8_t, 4>& char8_arr_arg,
            const std::uint8_t            n_bytes_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return prev_char32_error{ .detail = basic_unicode_error{
                .u8_code_points = char8_arr_arg,
                .auxillary_data = n_bytes_arg,
                .character_type = character_type_enum::utf8
            }, .error_code = prev_char32_error::prev_char32_error_code::iterator_begin_reached_before_leading_byte };
    }

    inline unicode_bridge::prev_char32_error
        mk_prev_invalid_utf32_code_point(
            const char32_t char32_character_arg,
            const bool     is_wchar_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return prev_char32_error{ .detail = basic_unicode_error{
                .error_code = basic_unicode_error::basic_unicode_error_code::
                    invalid_utf32_code_point,
                .char32_character = char32_character_arg,
                .character_type = is_wchar_arg ? character_type_enum::utf32_wchar
                                                 : character_type_enum::utf32
            }, .error_code = prev_char32_error::prev_char32_error_code::base_unicode_error };
    }

    inline unicode_bridge::unicode_to_ascii_error
        mk_to_ascii_non_ascii_character_found_from_utf8(
            const char32_t                character_arg,
            const std::array<char8_t, 4>& utf8_chars_arg,
            const std::size_t             index_arg,
            const std::uint8_t            length_of_chars,
            const std::size_t             partial_output_size_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return unicode_to_ascii_error{ .error_code = unicode_to_ascii_error::unicode_to_ascii_error_code::
                non_ascii_character_found_from_utf8, .detail = unicode_conversion_error{ .detail = forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                        generic_error, .detail = basic_unicode_error{
                        .u8_code_points = utf8_chars_arg,
    .char32_character = character_arg,
    .auxillary_data = length_of_chars,
    .character_type = character_type_enum::utf8
                    } }, .character_index = index_arg, .partial_output_size = partial_output_size_arg } };
    }

    inline unicode_bridge::unicode_to_ascii_error
        mk_to_ascii_non_ascii_character_found_from_utf16(
            const char32_t                 character_arg,
            const std::array<char16_t, 2>& utf16_chars_arg,
            const std::size_t              index_arg,
            const std::uint8_t             length_of_chars,
            const bool                     is_wchar_arg,
            const std::size_t              partial_output_size_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return unicode_to_ascii_error{ .error_code = unicode_to_ascii_error::unicode_to_ascii_error_code::
                non_ascii_character_found_from_utf16, .detail = unicode_conversion_error{ .detail = forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                        generic_error, .detail = basic_unicode_error{
        .char32_character = character_arg,
        .auxillary_data = length_of_chars,
        .u16_code_points = utf16_chars_arg,
        .character_type = is_wchar_arg ? character_type_enum::utf16_wchar
                                     : character_type_enum::utf16
                    } }, .character_index = index_arg, .partial_output_size = partial_output_size_arg } };
    }

    inline unicode_bridge::unicode_to_ascii_error
        mk_to_ascii_non_ascii_character_found_from_utf32(
            const char32_t    character_arg,
            const std::size_t index_arg,
            const bool        is_wchar_arg,
            const std::size_t partial_output_size_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return unicode_to_ascii_error{ .error_code = unicode_to_ascii_error::unicode_to_ascii_error_code::
                non_ascii_character_found_from_utf32, .detail = unicode_conversion_error{ .detail = forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                        generic_error, .detail = basic_unicode_error{
                        .char32_character = character_arg,
                        .auxillary_data = 1,
                        .character_type = is_wchar_arg ? character_type_enum::utf32_wchar
                                     : character_type_enum::utf32
                    } }, .character_index = index_arg, .partial_output_size = partial_output_size_arg } };
    }

    inline unicode_bridge::unicode_to_ascii_error
        mk_to_ascii_invalid_unicode_character(
            const std::size_t                 index_arg,
            const unicode_bridge::forward_scan_unicode_error& unicode_error_arg,
            const std::size_t                 partial_output_size_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return unicode_to_ascii_error{ .error_code = unicode_to_ascii_error::unicode_to_ascii_error_code::
                invalid_unicode_character, .detail = unicode_conversion_error{ .detail = unicode_error_arg, .character_index = index_arg, .partial_output_size = partial_output_size_arg } };
    }

    inline unicode_bridge::next_char32_error
        mk_next_forward_error(
            const unicode_bridge::forward_scan_unicode_error& error_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return next_char32_error{ .error_code = next_char32_error::next_char32_error_code::unicode_error, .detail = error_arg };
    }

    inline unicode_bridge::next_char32_error
        mk_next_iterator_exhausted(

        ) noexcept
    {
        using namespace unicode_bridge;
        return next_char32_error{ .error_code = next_char32_error::next_char32_error_code::iterator_end, .detail = forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                    generic_error, .detail = basic_unicode_error{
                } } };
    }

    inline unicode_bridge::from_formatted_string_error
        mk_fmt_invalid_unicode_char(
            const std::size_t                 current_pos_arg,
            const unicode_bridge::forward_scan_unicode_error& forward_scan_error_arg,
            const unicode_bridge::character_type_enum         character_output_type_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return from_formatted_string_error{ .error_code = from_formatted_string_error::error_code_enum::invalid_unicode_char, .detail = forward_scan_error_arg, .numeric_values = { 0, 0, current_pos_arg }, .text = {}, .char32 = U'\0', .character_output_type = character_output_type_arg };
    }

    inline unicode_bridge::from_formatted_string_error
        mk_fmt_ascii_out_of_range(
            const std::size_t         current_pos_arg,
            const char32_t            next_char32_arg,
            const unicode_bridge::character_type_enum character_type_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return from_formatted_string_error{ .error_code = from_formatted_string_error::error_code_enum::ascii_out_of_range, .detail = forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                    generic_error, .detail = basic_unicode_error{
                    .char32_character = next_char32_arg,
    .character_type = character_type_arg
                } }, .numeric_values = { 0, 0, current_pos_arg }, .text = {}, .char32 = next_char32_arg, .character_output_type = character_type_enum::ascii };
    }

    inline unicode_bridge::from_formatted_string_error
        mk_fmt_escape_char_then_unable_to_extract_unicode(
            const std::size_t                 current_pos_arg,
            const unicode_bridge::forward_scan_unicode_error& forward_scan_error_arg,
            const unicode_bridge::character_type_enum         character_output_type_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return from_formatted_string_error{ .error_code = from_formatted_string_error::error_code_enum::
                escape_char_then_unable_to_extract_unicode, .detail = forward_scan_error_arg, .numeric_values = { 0, 0, current_pos_arg }, .text = {}, .char32 = U'\0', .character_output_type = character_output_type_arg };
    }

    inline unicode_bridge::from_formatted_string_error
        mk_fmt_escape_char_then_end_of_input(
            const std::size_t         current_pos_arg,
            const unicode_bridge::character_type_enum character_input_type_arg,
            const unicode_bridge::character_type_enum character_output_type_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return from_formatted_string_error{ .error_code = from_formatted_string_error::error_code_enum::escape_char_then_end_of_input, .detail = forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                    generic_error, .detail = basic_unicode_error{
    .character_type = character_input_type_arg
                } }, .numeric_values = { 0, 0, current_pos_arg }, .text = {}, .char32 = U'\0', .character_output_type = character_output_type_arg };
    }

    inline unicode_bridge::from_formatted_string_error
        mk_fmt_unrecognised_escape_char(
            const std::size_t         current_pos_arg,
            const char32_t            next_char32_arg,
            const unicode_bridge::character_type_enum character_input_type_arg,
            const unicode_bridge::character_type_enum character_output_type_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return from_formatted_string_error{ .error_code = from_formatted_string_error::error_code_enum::unrecognised_escape_char, .detail = forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                    generic_error, .detail = basic_unicode_error{
                    .char32_character = next_char32_arg,
    .character_type = character_input_type_arg
                } }, .numeric_values = { 0, 0, current_pos_arg }, .text = {}, .char32 = next_char32_arg, .character_output_type = character_output_type_arg };
    }

    inline unicode_bridge::from_formatted_string_error
        mk_fmt_reading_hex_unable_to_extract_unicode(
            const std::size_t                 current_pos_arg,
            const unicode_bridge::forward_scan_unicode_error& forward_scan_error_arg,
            const std::string_view            hex_digits_arg,
            const std::size_t                 idx_arg,
            const std::size_t                 n_chars_to_read_arg,
            const unicode_bridge::character_type_enum         character_output_type_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return from_formatted_string_error{ .error_code = from_formatted_string_error::error_code_enum::
                reading_hex_unable_to_extract_unicode, .detail = forward_scan_error_arg, .numeric_values = { idx_arg, n_chars_to_read_arg, current_pos_arg }, .text = std::string(hex_digits_arg), .char32 = U'\0', .character_output_type = character_output_type_arg };
    }

    inline unicode_bridge::from_formatted_string_error
        mk_fmt_reading_hex_end_of_input_found(
            const std::size_t         current_pos_arg,
            const std::size_t         idx_arg,
            const std::size_t         n_chars_to_read_arg,
            const std::string_view    hex_digits_arg,
            const unicode_bridge::character_type_enum character_input_type_arg,
            const unicode_bridge::character_type_enum character_output_type_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return from_formatted_string_error{ .error_code = from_formatted_string_error::error_code_enum::reading_hex_end_of_input_found, .detail = forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                    generic_error, .detail = basic_unicode_error{
    .character_type = character_input_type_arg
                } }, .numeric_values = { idx_arg, n_chars_to_read_arg, current_pos_arg }, .text = std::string(hex_digits_arg), .char32 = U'\0', .character_output_type = character_output_type_arg };
    }

    inline unicode_bridge::from_formatted_string_error
        mk_fmt_invalid_hex_digit(
            const std::size_t         current_pos_arg,
            const char32_t            chars_to_read_arg,
            const std::size_t         idx_arg,
            const std::size_t         n_chars_to_read_arg,
            const std::string_view    hex_digits_arg,
            const unicode_bridge::character_type_enum character_input_type_arg,
            const unicode_bridge::character_type_enum character_output_type_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return from_formatted_string_error{ .error_code = from_formatted_string_error::error_code_enum::invalid_hex_digit, .detail = forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                    generic_error, .detail = basic_unicode_error{
        .char32_character = chars_to_read_arg,
    .character_type = character_input_type_arg
                } }, .numeric_values = { idx_arg, n_chars_to_read_arg, current_pos_arg }, .text = std::string(hex_digits_arg), .char32 = chars_to_read_arg, .character_output_type = character_output_type_arg };
    }

    inline unicode_bridge::from_formatted_string_error
        mk_fmt_invalid_unicode_after_conversion(
            const std::size_t         current_pos_arg,
            const std::size_t         n_digits_read,
            const char32_t            encoded_char_arg,
            const std::string_view    hex_digits_arg,
            const unicode_bridge::character_type_enum character_input_type_arg,
            const unicode_bridge::character_type_enum character_output_type_arg
        ) noexcept
    {
        using namespace unicode_bridge;
        return from_formatted_string_error{ .error_code = from_formatted_string_error::error_code_enum::
                invalid_unicode_after_conversion, .detail = forward_scan_unicode_error{ .error_code = forward_scan_unicode_error::forward_scan_unicode_error_code::
                    generic_error, .detail = basic_unicode_error{
                    .char32_character = encoded_char_arg,
    .character_type = character_input_type_arg
                } }, .numeric_values = { 0, n_digits_read, current_pos_arg }, .text = std::string(hex_digits_arg), .char32 = encoded_char_arg, .character_output_type = character_output_type_arg };
    }

    template <typename CharT>
    std::vector<std::tuple<
        std::basic_string<CharT>,
        unicode_bridge::unicode_to_ascii_error,
        std::string>>
        get_invalid_convert_unicode_to_ascii_and_is_valid_ascii_data()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge_testing;
        using namespace unicode_bridge::internal;
        std::array<std::u8string, 4> arr;
        initializer_list<tuple<
            tuple<u8string, u16string, u32string>,
            unicode_to_ascii_error,
            string>>
            invalid_ascii_errors = {
                { { u8"ℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳ⷽ",
                  u"ℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳",
                  U"ℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳" },
                 mk_to_ascii_non_ascii_character_found_from_utf32(U'ℝ', 0, true, 0),
                 "" },
                { { u8"aaℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳ⷽ",
                  u"aaℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳",
                  U"aaℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳" },
                 mk_to_ascii_non_ascii_character_found_from_utf32(U'ℝ', 2, true, 0),
                 "aa" }
        };
        auto mk_invalid_leading_byte = [](const char8_t invalid_byte_arg)
            {
                return forward_scan_unicode_error{
                    forward_scan_unicode_error::forward_scan_unicode_error_code::
                        invalid_leading_byte,
                    basic_unicode_error{
                                        .u8_code_points = { invalid_byte_arg },
                                        .character_type = character_type_enum::utf8
                    }
                };
            };
        initializer_list<tuple<u8string, unicode_to_ascii_error, string>>
            invalid_u8_errors = {
                { mk_unicode<char8_t>({ 0xFF }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_leading_byte(static_cast<char8_t>(0xFF)), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xFE }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_leading_byte(static_cast<char8_t>(0xFE)), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_leading_byte(static_cast<char8_t>(0x80)), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xBF }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_leading_byte(static_cast<char8_t>(0xBF)), 0
                 ), "" },
                { u8string(u8"abc").append(mk_unicode<char8_t>({ 0xFF }, u8"def")),
                 mk_to_ascii_invalid_unicode_character(
                     3, mk_invalid_leading_byte(static_cast<char8_t>(0xFF)), 3
                 ), "abc" },
                { mk_unicode<char8_t>({ 0xC2 }),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_truncated_sequence(
                         { static_cast<char8_t>(0xC2), u8'\0', u8'\0', u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_2_found_1
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xE2 }),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_truncated_sequence(
                         { static_cast<char8_t>(0xE2), u8'\0', u8'\0', u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_3_found_1
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xE2, 0x80 }),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_truncated_sequence(
                         { static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x80),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_3_found_2
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xF0 }),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_truncated_sequence(
                         { static_cast<char8_t>(0xF0), u8'\0', u8'\0', u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_4_found_1
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xF0, 0x90 }),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_truncated_sequence(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_4_found_2
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xF0, 0x90, 0x80 }),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_truncated_sequence(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          static_cast<char8_t>(0x80),
                          u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_4_found_3
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xE2, 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x80),
                          u8'h',
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_3_invalid_indexes_2
                     ), 0
                 ), "" },
                { u8string(u8"abc") + mk_unicode<char8_t>({ 0xF0, 0x90 }, u8"def"),
                 mk_to_ascii_invalid_unicode_character(
                     3, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          u8'd',
                          u8'e' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_4_invalid_indexes_2_3
                     ), 3
                 ), "abc" },
                { mk_unicode<char8_t>({ 0xC2, 0x00 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xC2),
                          static_cast<char8_t>(0x00),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_2_invalid_indexes_1
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xC2, 0x20 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xC2),
                          static_cast<char8_t>(0x20),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_2_invalid_indexes_1
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xC2, 0xC0 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xC2),
                          static_cast<char8_t>(0xC0),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_2_invalid_indexes_1
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xE2, 0x80, 0x20 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x20),
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_3_invalid_indexes_2
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xE2, 0x20, 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x20),
                          static_cast<char8_t>(0x80),
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_3_invalid_indexes_1
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xF0, 0x90, 0x20, 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          static_cast<char8_t>(0x20),
                          static_cast<char8_t>(0x80) },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_4_invalid_indexes_2
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xF0, 0x90, 0x80, 0x20 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x20) },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_4_invalid_indexes_3
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xF0, 0x20, 0x80, 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x20),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80) },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_4_invalid_indexes_1
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xC0, 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_overlong_encoding(
                         { static_cast<char8_t>(0xC0),
                          static_cast<char8_t>(0x80),
                          u8'\0',
                          u8'\0' },
                 2, U'\0'
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xC1, 0xBF }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_overlong_encoding(
                         { static_cast<char8_t>(0xC1),
                          static_cast<char8_t>(0xBF),
                          u8'\0',
                          u8'\0' },
                 2, U'\x7F'
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xE0, 0x80, 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_overlong_encoding(
                         { static_cast<char8_t>(0xE0),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80),
                          u8'\0' },
                 3, U'\0'
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xE0, 0x81, 0xBF }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_overlong_encoding(
                         { static_cast<char8_t>(0xE0),
                          static_cast<char8_t>(0x81),
                          static_cast<char8_t>(0xBF),
                          u8'\0' },
                 3, U'\x7F'
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xE0, 0x9F, 0xBF }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_overlong_encoding(
                         { static_cast<char8_t>(0xE0),
                          static_cast<char8_t>(0x9F),
                          static_cast<char8_t>(0xBF),
                          u8'\0' },
                 3, U'\x7FF'
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xF0, 0x80, 0x80, 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_overlong_encoding(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80) },
                 4, U'\0'
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xF0, 0x80, 0x80, 0xBF }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_overlong_encoding(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0xBF) },
                 4, U'\x3F'
                     ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xED, 0xA0, 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xED),
                              static_cast<char8_t>(0xA0),
                              static_cast<char8_t>(0x80),
                              u8'\0' },
                 3, U'\xD800'
                         ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xED, 0xAF, 0xBF }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xED),
                              static_cast<char8_t>(0xAF),
                              static_cast<char8_t>(0xBF),
                              u8'\0' },
                 3, U'\xDBFF'
                         ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xED, 0xB0, 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xED),
                              static_cast<char8_t>(0xB0),
                              static_cast<char8_t>(0x80),
                              u8'\0' },
                 3, U'\xDC00'
                         ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xED, 0xBF, 0xBF }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xED),
                              static_cast<char8_t>(0xBF),
                              static_cast<char8_t>(0xBF),
                              u8'\0' },
                 3, U'\xDFFF'
                         ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xF4, 0x90, 0x80, 0x80 }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xF4),
                              static_cast<char8_t>(0x90),
                              static_cast<char8_t>(0x80),
                              static_cast<char8_t>(0x80) },
                 4, U'\x110000'
                         ), 0
                 ), "" },
                { mk_unicode<char8_t>({ 0xF7, 0xBF, 0xBF, 0xBF }, u8"hello"),
                 mk_to_ascii_invalid_unicode_character(
                     0, mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xF7),
                              static_cast<char8_t>(0xBF),
                              static_cast<char8_t>(0xBF),
                              static_cast<char8_t>(0xBF) },
                 4, U'\x1FFFFF'
                         ), 0
                 ), "" },
                { u8string(u8"abc")
                     + mk_unicode<char8_t>({ 0xED, 0xA0, 0x80 }, u8"def"),
                 mk_to_ascii_invalid_unicode_character(
                     3, mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xED),
                              static_cast<char8_t>(0xA0),
                              static_cast<char8_t>(0x80),
                              u8'\0' },
                 3, U'\xD800'
                         ), 3
                 ), "abc" },
                { u8"😂",
                 mk_to_ascii_non_ascii_character_found_from_utf8(
                         U'😂',{ static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x9F),
                          static_cast<char8_t>(0x98),
                          static_cast<char8_t>(0x82) },
                 0, 4,
                 0
                     ), "" },
                { u8"hello😂goodbye",
                 mk_to_ascii_non_ascii_character_found_from_utf8(
                         U'😂',{ static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x9F),
                          static_cast<char8_t>(0x98),
                          static_cast<char8_t>(0x82) },
                 5, 4,
                 5
                     ), "hello" },
                { u8"€",
                 mk_to_ascii_non_ascii_character_found_from_utf8(
                         U'€',{ static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x82),
                          static_cast<char8_t>(0xAC),
                          static_cast<char8_t>(0x00) },
                 0, 3,
                 0
                     ), "" },
                { u8"hello€goodbye",
                 mk_to_ascii_non_ascii_character_found_from_utf8(
                         U'€',{ static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x82),
                          static_cast<char8_t>(0xAC),
                          static_cast<char8_t>(0x00) },
                 5, 3,
                 0
                     ), "hello" },
                { u8"é",
                 mk_to_ascii_non_ascii_character_found_from_utf8(
                         U'é',{ static_cast<char8_t>(0xC3),
                          static_cast<char8_t>(0xA9),
                          static_cast<char8_t>(0x00),
                          static_cast<char8_t>(0x00) },
                 0, 2,
                 0
                     ), "" },
                { u8"helloégoodbye",
                 mk_to_ascii_non_ascii_character_found_from_utf8(
                         U'é',{ static_cast<char8_t>(0xC3),
                          static_cast<char8_t>(0xA9),
                          static_cast<char8_t>(0x00),
                          static_cast<char8_t>(0x00) },
                 5, 2,
                 0
                     ), "hello" },
        };
        initializer_list<tuple<u16string, unicode_to_ascii_error, string>> invalid_u16_errors = {
            { mk_unicode<char16_t>({ 0xD800 }),
             mk_to_ascii_invalid_unicode_character(
                 0, mk_high_surrogate_then_end_of_stream(u'\xD800', same_as<CharT, wchar_t>),
             0
             ), "" },
            { mk_unicode<char16_t>({ 0xDBFF }),
             mk_to_ascii_invalid_unicode_character(
                 0, mk_high_surrogate_then_end_of_stream(u'\xDBFF', same_as<CharT, wchar_t>),
             0
             ), "" },
            { u16string(u"hello") + mk_unicode<char16_t>({ 0xDBFF }),
             mk_to_ascii_invalid_unicode_character(
                 5, mk_high_surrogate_then_end_of_stream(u'\xDBFF', same_as<CharT, wchar_t>),
             5
             ), "hello" },
            { mk_unicode<char16_t>({ 0xDBFF }, u"hello"),
             mk_to_ascii_invalid_unicode_character(
                 0, mk_high_surrogate_not_followed_by_low_surrogate(u'\xDBFF', u'h', same_as<CharT, wchar_t>),
             0
             ), "" },
            { mk_unicode<char16_t>({ 0xD800, 0xD801 }),
             mk_to_ascii_invalid_unicode_character(
                 0, mk_high_surrogate_not_followed_by_low_surrogate(u'\xD800', u'\xD801', same_as<CharT, wchar_t>),
             0
             ), "" },
            { mk_unicode<char16_t>({ 0xDBFF, 0x4E00 }),
             mk_to_ascii_invalid_unicode_character(
                 0, mk_high_surrogate_not_followed_by_low_surrogate(u'\xDBFF', u'\x4E00', same_as<CharT, wchar_t>),
             0
             ), "" },
            { mk_unicode<char16_t>({ 0x0041, 0xD800, 0x0042, 0x0043 }),
             mk_to_ascii_invalid_unicode_character(
                 1, mk_high_surrogate_not_followed_by_low_surrogate(u'\xD800', u'\x0042', same_as<CharT, wchar_t>),
             1
             ), "A" },
            { mk_unicode<char16_t>({ 0xDC00 }),
             mk_to_ascii_invalid_unicode_character(
                 0, mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>),
             0
             ), "" },
            { mk_unicode<char16_t>({ 0xDFFF }),
             mk_to_ascii_invalid_unicode_character(
                 0, mk_unexpected_low_surrogate(u'\xDFFF', same_as<CharT, wchar_t>),
             0
             ), "" },
            { mk_unicode<char16_t>({ 0x0041, 0x0042, 0xDC00 }),
             mk_to_ascii_invalid_unicode_character(
                 2, mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>),
             2
             ), "AB" },
            { mk_unicode<char16_t>({ 0xDC00, 0x0041, 0x0042 }),
             mk_to_ascii_invalid_unicode_character(
                 0, mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>),
             0
             ), "" },
            { mk_unicode<char16_t>({ 0xDC00, 0xDC01 }),
             mk_to_ascii_invalid_unicode_character(
                 0, mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>),
             0
             ), "" },
            { u"é",
             mk_to_ascii_non_ascii_character_found_from_utf16(
                 U'é',{ static_cast<char16_t>(0x00E9), static_cast<char16_t>(0x0) },
             0, 1,
             std::same_as<CharT, wchar_t>,
             0
             ), "" },
            { u"helloégoodbye",
             mk_to_ascii_non_ascii_character_found_from_utf16(
                 U'é',{ static_cast<char16_t>(0x00E9), static_cast<char16_t>(0x0) },
             5, 1,
             std::same_as<CharT, wchar_t>,
             5
             ), "hello" },
            { u"😂",
             mk_to_ascii_non_ascii_character_found_from_utf16(
                 U'😂',{ static_cast<char16_t>(0xD83D), static_cast<char16_t>(0xDE02) },
             0, 2,
             std::same_as<CharT, wchar_t>,
             0
             ), "" },
            { u"hello😂goodbye",
             mk_to_ascii_non_ascii_character_found_from_utf16(
                 U'😂',{ static_cast<char16_t>(0xD83D), static_cast<char16_t>(0xDE02) },
             5, 2,
             std::same_as<CharT, wchar_t>,
             5
             ), "hello" },
        };
        initializer_list<tuple<u32string, unicode_to_ascii_error, string>> invalid_u32_errors = {
            { mk_unicode<char32_t>({ 0xD800 }),
             mk_to_ascii_invalid_unicode_character(
                 0,     mk_invalid_utf32_code_point(U'\xD800',     same_as<CharT,      wchar_t>),
             0
             ),                                                                                                      "" },
            { mk_unicode<char32_t>({ 0xDBFF }),
             mk_to_ascii_invalid_unicode_character(
                 0,     mk_invalid_utf32_code_point(U'\xDBFF',     same_as<CharT,      wchar_t>),
             0
             ),                                                                                                      "" },
            { mk_unicode<char32_t>({ 0xDC00 }),
             mk_to_ascii_invalid_unicode_character(
                 0,     mk_invalid_utf32_code_point(U'\xDC00',     same_as<CharT,      wchar_t>),
             0
             ),                                                                                                      "" },
            { mk_unicode<char32_t>({ 0xDFFF }),
             mk_to_ascii_invalid_unicode_character(
                 0,     mk_invalid_utf32_code_point(U'\xDFFF',     same_as<CharT,      wchar_t>),
             0
             ),                                                                                                      "" },
            { mk_unicode<char32_t>({ 0x0041, 0x0042, 0xD800 }),
             mk_to_ascii_invalid_unicode_character(
                 2,     mk_invalid_utf32_code_point(U'\xD800',     same_as<CharT,      wchar_t>),
             2
             ),                                                                                                      "AB" },
            { mk_unicode<char32_t>({ 0x0041, 0xD800, 0x0042 }),
             mk_to_ascii_invalid_unicode_character(
                 1,     mk_invalid_utf32_code_point(U'\xD800',     same_as<CharT,      wchar_t>),
             1
             ),                                                                                                      "A" },
            { mk_unicode<char32_t>({ 0x11'0000 }),
             mk_to_ascii_invalid_unicode_character(
                 0,     mk_invalid_utf32_code_point(U'\x110000',   same_as<CharT,      wchar_t>),
             0
             ),                                                                                                      "" },
            { mk_unicode<char32_t>({ 0x20'0000 }),
             mk_to_ascii_invalid_unicode_character(
                 0,     mk_invalid_utf32_code_point(U'\x200000',   same_as<CharT,      wchar_t>),
             0
             ),                                                                                                      "" },
            { mk_unicode<char32_t>({ 0xFFFF'FFFF }),
             mk_to_ascii_invalid_unicode_character(
                 0,     mk_invalid_utf32_code_point(U'\xFFFFFFFF', same_as<CharT,      wchar_t>),
             0
             ),                                                                                                      "" },
            { mk_unicode<char32_t>({ 0x0041, 0x0042, 0x11'0000 }),
             mk_to_ascii_invalid_unicode_character(
                 2,     mk_invalid_utf32_code_point(U'\x110000',   same_as<CharT,      wchar_t>),
             2
             ),                                                                                                      "AB" },
            { mk_unicode<char32_t>({ 0x0041, 0x11'0000, 0x0042 }),
             mk_to_ascii_invalid_unicode_character(
                 1,     mk_invalid_utf32_code_point(U'\x110000',   same_as<CharT,      wchar_t>),
             1
             ),                                                                                                      "A" },
            { U"😂",
             mk_to_ascii_non_ascii_character_found_from_utf32(
                 U'😂', 0,                                                  std::same_as<CharT, wchar_t>,  0
             ), "" },
            { U"hello😂goodbye",
             mk_to_ascii_non_ascii_character_found_from_utf32(
                 U'😂', 5,                                                  std::same_as<CharT, wchar_t>,  5
             ), "hello" },
        };
        vector<tuple<basic_string<CharT>, unicode_to_ascii_error, string>> rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [unicode_str, err, partial_str] : list_arg)
            {
                rv.push_back(
                    make_tuple(spl_convert<CharT>(unicode_str), err, partial_str)
                );
            }
        };
        if constexpr (same_as<char8_t, CharT>)
        {
            fill_vector_func(invalid_u8_errors);
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            fill_vector_func(invalid_u16_errors);
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            fill_vector_func(invalid_u32_errors);
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                fill_vector_func(invalid_u16_errors);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                fill_vector_func(invalid_u32_errors);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "convert_unicode_to_ascii and is_valid_ascii using char8_t is computed "
    "correctly",
    "[convert_unicode_to_ascii,is_valid_ascii]"
)
{
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    using namespace unicode_bridge;
    using namespace std;
    convert_unicode_to_ascii_and_is_valid_ascii_testing_correct_result(
        get_valid_convert_unicode_to_ascii_and_is_valid_ascii_data<char8_t>()
    );
    auto data_to_test
        = get_invalid_convert_unicode_to_ascii_and_is_valid_ascii_data<char8_t>(
        );
    convert_unicode_to_ascii_and_is_valid_ascii_testing_failure(data_to_test);
}

TEST_CASE(
    "convert_unicode_to_ascii and is_valid_ascii using char16_t is "
    "computed "
    "correctly",
    "[convert_unicode_to_ascii,is_valid_ascii]"
)
{
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    using namespace unicode_bridge;
    using namespace std;
    convert_unicode_to_ascii_and_is_valid_ascii_testing_correct_result(
        get_valid_convert_unicode_to_ascii_and_is_valid_ascii_data<char16_t>()
    );
    auto data_to_test
        = get_invalid_convert_unicode_to_ascii_and_is_valid_ascii_data<
        char16_t>();
    convert_unicode_to_ascii_and_is_valid_ascii_testing_failure(data_to_test);
}

TEST_CASE(
    "convert_unicode_to_ascii and is_valid_ascii using char32_t is "
    "computed "
    "correctly",
    "[convert_unicode_to_ascii,is_valid_ascii]"
)
{
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    using namespace unicode_bridge;
    using namespace std;
    convert_unicode_to_ascii_and_is_valid_ascii_testing_correct_result(
        get_valid_convert_unicode_to_ascii_and_is_valid_ascii_data<char32_t>()
    );
    auto data_to_test
        = get_invalid_convert_unicode_to_ascii_and_is_valid_ascii_data<
        char32_t>();
    convert_unicode_to_ascii_and_is_valid_ascii_testing_failure(data_to_test);
}

TEST_CASE(
    "convert_unicode_to_ascii and is_valid_ascii using wchar_t is computed "
    "correctly",
    "[convert_unicode_to_ascii,is_valid_ascii]"
)
{
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    using namespace unicode_bridge;
    using namespace std;
    convert_unicode_to_ascii_and_is_valid_ascii_testing_correct_result(
        get_valid_convert_unicode_to_ascii_and_is_valid_ascii_data<wchar_t>()
    );
    auto data_to_test
        = get_invalid_convert_unicode_to_ascii_and_is_valid_ascii_data<wchar_t>(
        );
    convert_unicode_to_ascii_and_is_valid_ascii_testing_failure(data_to_test);
}

namespace unicode_bridge_testing
{
    /*!
     * @brief Generic tester for all unicode types.
     * @tparam CharT The character parameter to use for these tests.
     */
    template <typename CharT>
    inline void
        convert_ascii_to_unicode_and_is_valid_ascii_testing()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge::internal;
        initializer_list<tuple<
            string,
            unicode_bridge::ascii_to_unicode_error,
            basic_string<CharT>>>
            invalid_results = {
                { make_str({ '\x80' },                   ""),
                 ascii_to_unicode_error{ .character = '\x80', .index = 0 },
                 value_or_throw(unicode_conversion<CharT>(u8"")) },
                { make_str({ '\xFF' },                   ""),
                 ascii_to_unicode_error{ .character = '\xFF', .index = 0 },
                 value_or_throw(unicode_conversion<CharT>(u8"")) },
                { make_str({ '\xC3', '\xA9' },           ""),
                 ascii_to_unicode_error{ .character = '\xC3', .index = 0 },
                 value_or_throw(unicode_conversion<CharT>(u8"")) },
                { make_str({ '\x80', '\x41' },           ""),
                 ascii_to_unicode_error{ .character = '\x80', .index = 0 },
                 value_or_throw(unicode_conversion<CharT>(u8"")) },
                { make_str({ '\x41', '\x80' },           ""),
                 ascii_to_unicode_error{ .character = '\x80', .index = 1 },
                 value_or_throw(unicode_conversion<CharT>(u8"A")) },

                { make_str({ '\xFF', '\xFE' },           ""),
                 ascii_to_unicode_error{ .character = '\xFF', .index = 0 },
                 value_or_throw(unicode_conversion<CharT>(u8"")) },
                { make_str({ '\x81', '\x82', '\x83' },   ""),
                 ascii_to_unicode_error{ .character = '\x81', .index = 0 },
                 value_or_throw(unicode_conversion<CharT>(u8"")) },

                { string("hello") + make_str({ '\x80' }, "hello"),
                 ascii_to_unicode_error{ .character = '\x80', .index = 5 },
                 value_or_throw(unicode_conversion<CharT>(u8"hello")) },
                { make_str({ '\x80' },                   "hello"),
                 ascii_to_unicode_error{ .character = '\x80', .index = 0 },
                 value_or_throw(unicode_conversion<CharT>(u8"")) },
                { string("h") + make_str({ '\x80' },     "ello"),
                 ascii_to_unicode_error{ .character = '\x80', .index = 1 },
                 value_or_throw(unicode_conversion<CharT>(u8"h")) },
        };
        // Run invalid tests.
        for (auto&& [input_string, expected_arg, partial_str_res] : invalid_results)
        {
            INFO("Input string " << input_string);
            auto run_func = [&]<typename T>(const T input_arg)
            {
                // Checks its valid ascii.
                REQUIRE(is_valid_ascii(input_arg) == false);
                auto check_func
                    = [&](const std::tuple<
                        // Used to catch non-caught exceptions. False is "major
                        // unknown failure".
                        bool,
                        // Catches the half-created output.
                        std::optional<pair<basic_string<CharT>, size_t>>,
                        // Result and optional error.
                        std::expected<
                        std::basic_string<CharT>,
                        optional<ascii_to_unicode_error>>>& result_arg)
                    {
                        if (get<0>(result_arg) == false)
                        {
                            INFO("Unknown functio failure");
                            FAIL();
                        }
                        if (get<2>(result_arg).has_value())
                        {
                            string output{
                                "Unexpected successful convert_unicode_to_ascii "
                                "conversion. std::string result is \""
                            };
                            output.append(
                                unicode_print(get<2>(result_arg).value()).str()
                            );
                            output.append("\"");
                            FAIL(output);
                        }
                        else
                        {
                            // Otherwise, test that the failure is the one expected.
                            if (get<2>(result_arg).error().has_value())
                            {
                                auto& failure_result{ get<2>(result_arg).error().value()
                                };
                                INFO(unicode_print(failure_result.message(input_string))
                                );
                                REQUIRE(
                                    failure_result.character
                                    == expected_arg.character
                                );
                                REQUIRE(
                                    failure_result.index
                                    == expected_arg.index
                                );
                                if (get<1>(result_arg).has_value())
                                {
                                    REQUIRE(
                                        (get<1>(result_arg).value().first)
                                        == partial_str_res
                                    );
                                    REQUIRE(
                                        (get<1>(result_arg).value().second)
                                        == expected_arg.index
                                    );
                                }
                            }
                            else
                            {
                                SUCCEED();
                            }
                        }
                    };
                tuple<
                    bool,
                    optional<pair<basic_string<CharT>, size_t>>,
                    expected<basic_string<CharT>, optional<ascii_to_unicode_error>>>
                    test_arg;
                {
                    auto result
                        = unicode_bridge::convert_ascii_to_unicode<CharT>(input_arg
                        );
                    check_func({ true, std::nullopt, result });
                }
                {
                    test_arg
                        = { true,
                           std::nullopt,
                           value_or_throw(unicode_conversion<CharT>(u8"")) };
                    try
                    {
                        // Checks that with_exception also returns the correct
                        // value.
                        auto result
                            = value_or_throw(convert_ascii_to_unicode<CharT>(
                                input_arg
                            ));
                        get<2>(test_arg) = result;
                    }
                    catch (const unicode_bridge_exception<ascii_to_unicode_error>&
                        unexpected_exception)
                    {
                        get<2>(test_arg) = unexpected(unexpected_exception.error());
                    }
                    catch (...)
                    {
                        get<0>(test_arg) = false;
                    }
                    check_func(test_arg);
                }
                {
                    basic_string<CharT> str;
                    const auto result
                        = unicode_bridge::convert_ascii_to_unicode_append(input_arg, str);
                    REQUIRE(not result.succeeded);
                    REQUIRE(str == partial_str_res);
                    REQUIRE(result.code_units_written == partial_str_res.size());
                }
                {
                    test_arg
                        = { true,
                           std::nullopt,
                           value_or_throw(unicode_conversion<CharT>(u8"")) };
                    auto result
                        = unicode_bridge::to_optional(convert_ascii_to_unicode<CharT>(
                            input_arg
                        ));
                    if (result.has_value())
                    {
                        get<2>(test_arg) = result.value();
                    }
                    else
                    {
                        get<2>(test_arg) = unexpected(std::nullopt);
                    }
                    check_func(test_arg);
                }
            };
            run_all_string_types(run_func, input_string);
        }
        initializer_list<pair<string, u32string>> valid_results = {
            { make_str({ '\0' }, ""), u32string(1, U'\0') },
            { make_str({ '\x41', '\x00', '\x41' }, ""),
             u32string(1, U'A') + u32string(1, '\0') + u32string(1, 'A') }
        };
        // Run valid tests.
        for (auto&& [input_string, u32_output_string] : valid_results)
        {
            INFO(
                "input string \"" << (convert_ascii_to_string(input_string)) << "\""
            );
            INFO(
                "Expected string \""
                << (convert_unicode_to_string(u32_output_string)) << "\""
            );
            auto run_func = [&]<typename T>(const T input_arg)
            {
                auto check_func = [&](const std::tuple<
                    // Used to catch non-caught exceptions. False
                    // is "major unknown failure".
                    bool,
                    // Result and optional error.
                    std::expected<
                    std::basic_string<CharT>,
                    ascii_to_unicode_error>>&result_arg)
                    {
                        if (get<0>(result_arg) == false)
                        {
                            INFO("Unknown functio failure");
                            FAIL();
                        }
                        if (get<1>(result_arg).has_value())
                        {
                            auto resk = value_or_throw(unicode_conversion<CharT>(
                                u32_output_string
                            ));
                            REQUIRE((get<1>(result_arg).value()) == resk);
                        }
                        else
                        {
                            string output{ "Unexpected output: \"" };
                            output.append(convert_unicode_to_string(
                                get<1>(result_arg).error().message()
                            ));
                            output.append("\"");
                            FAIL(output);
                        }
                    };
                tuple<bool, expected<basic_string<CharT>, ascii_to_unicode_error>>
                    test_args;
                // Checks is_valid_ascii fails.
                REQUIRE(is_valid_ascii(input_arg) == true);
                {
                    auto result{
                        unicode_bridge::convert_ascii_to_unicode<CharT>(input_arg)
                    };
                    check_func({ true, result });
                }
                {
                    basic_string<CharT> str;
                    const auto result
                        = unicode_bridge::convert_ascii_to_unicode_append(input_arg, str);
                    const auto expected_str
                        = value_or_throw(unicode_conversion<CharT>(u32_output_string));
                    REQUIRE(result.succeeded);
                    REQUIRE(str == expected_str);
                    REQUIRE(result.code_units_written == expected_str.size());
                }
                {
                    test_args = { true, basic_string<CharT>() };
                    basic_string<CharT> str;
                    auto                result{
                        unicode_bridge::to_optional(convert_ascii_to_unicode<CharT>(
                            input_arg
                        ))
                    };
                    if (result.has_value())
                    {
                        get<1>(test_args) = result.value();
                    }
                    else
                    {
                        get<0>(test_args) = false;
                    }
                    check_func(test_args);
                }

                {
                    test_args = { true, basic_string<CharT>() };
                    basic_string<CharT> str;
                    try
                    {
                        // Checks that with_exception also returns the correct
                        // value.
                        auto result
                            = value_or_throw(convert_ascii_to_unicode<CharT>(
                                input_arg
                            ));
                        get<1>(test_args) = result;
                    }
                    catch (const unicode_bridge_exception<ascii_to_unicode_error>&
                        unexpected_exception)
                    {
                        get<1>(test_args)
                            = unexpected(unexpected_exception.error());
                    }
                    catch (...)
                    {
                        get<0>(test_args) = false;
                    }
                    check_func(test_args);
                }

            };
            run_all_string_types(run_func, input_string);
        }
    }
} // namespace unicode_bridge_testing

TEST_CASE(
    "convert_ascii_to_unicode and is_valid_ascii using char8_t is computed "
    "correctly",
    "[convert_ascii_to_unicode,is_valid_ascii]"
)
{
    using namespace unicode_bridge_testing;
    convert_ascii_to_unicode_and_is_valid_ascii_testing<char8_t>();
}

TEST_CASE(
    "convert_ascii_to_unicode and is_valid_ascii using char16_t is "
    "computed "
    "correctly",
    "[convert_ascii_to_unicode,is_valid_ascii]"
)
{
    using namespace unicode_bridge_testing;
    convert_ascii_to_unicode_and_is_valid_ascii_testing<char16_t>();
}

TEST_CASE(
    "convert_ascii_to_unicode and is_valid_ascii using char32_t is "
    "computed "
    "correctly",
    "[convert_ascii_to_unicode,is_valid_ascii]"
)
{
    using namespace unicode_bridge_testing;
    convert_ascii_to_unicode_and_is_valid_ascii_testing<char32_t>();
}

TEST_CASE(
    "convert_ascii_to_unicode and is_valid_ascii using wchar_t is computed "
    "correctly",
    "[convert_ascii_to_unicode,is_valid_ascii]"
)
{
    using namespace unicode_bridge_testing;
    convert_ascii_to_unicode_and_is_valid_ascii_testing<wchar_t>();
}

namespace unicode_bridge_testing
{
    /*!
     * @brief Performs tests given unicode strings, that unicode_conversion
     * can convert between the types.
     *
     * This test is only for valid unicode strings.
     *
     * @tparam CharU Type parameter of the input string.
     * @tparam CharT Type parameter of the output string.
     * @param input_string The input string.
     * @param expected_output The expected output.
     */
    template <typename CharU, typename CharT>
    inline void
        test_valid_unicode_conversion_and_is_valid_unicode(
            const std::basic_string<CharT>& input_string,
            const std::basic_string<CharU>& expected_output
        )
    {
        using namespace std;
        using namespace unicode_bridge;
        INFO(
            "CharT = " << typeid(CharT).name()
            << ", CharU = " << typeid(CharU).name()
        );
        INFO(
            "input string \"" << (convert_unicode_to_string(input_string)) << "\""
        );
        INFO(
            "Output string \"" << (convert_unicode_to_string(input_string)) << "\""
        );
        auto run_func = [&]<typename T>(const T input_argument)
        {
            CHECK(is_valid_unicode(input_argument) == true);
            auto check_func = [&](const std::tuple<
                // Used to catch non-caught exceptions. False
                // is "major unknown failure".
                bool,
                // Result and optional error.
                std::expected<
                std::basic_string<CharU>,
                unicode_conversion_error>>&result_arg)
                {
                    if (get<0>(result_arg) == false)
                    {
                        INFO("Unknown functio failure");
                        FAIL();
                    }
                    if (get<1>(result_arg).has_value())
                    {
                        REQUIRE((get<1>(result_arg).value()) == expected_output);
                    }
                    else
                    {
                        string output{ "Unexpected output: \"" };
                        output.append(
                            unicode_print(get<1>(result_arg).error().message()).str()
                        );
                        output.append("\"");
                        FAIL(output);
                    }
                };
            tuple<bool, expected<basic_string<CharU>, unicode_conversion_error>>
                test_args;
            {
                auto converted = unicode_conversion<CharU>(input_argument);
                check_func({ true, converted });
            }
            {
                basic_string<CharU> str;
                const auto res = unicode_conversion_append(input_argument, str);
                REQUIRE(res.succeeded);
                REQUIRE(str == expected_output);
                REQUIRE(res.code_units_written == expected_output.size());
            }
            {
                test_args = { true, basic_string<CharU>() };
                auto res = to_optional(unicode_conversion<CharU>(input_argument));
                if (res.has_value())
                {
                    get<1>(test_args) = res.value();
                }
                else
                {
                    get<0>(test_args) = false;
                }
                check_func(test_args);
            }
            {
                test_args = { true, basic_string<CharU>() };
                try
                {
                    auto res
                        = value_or_throw(unicode_conversion<CharU>(input_argument));
                    get<1>(test_args) = res;
                }
                catch (const unicode_bridge_exception<unicode_conversion_error>&
                    unexpected_exception)
                {
                    get<1>(test_args) = unexpected(unexpected_exception.error());
                }
                catch (...)
                {
                    get<0>(test_args) = false;
                }
            }
        };
        run_all_string_types(run_func, input_string);
    }
} // namespace unicode_bridge_testing

TEST_CASE(
    "unicode_conversion and is_valid_unicode is correct for valid unicode "
    "strings",
    "[unicode_conversion,is_valid_unicode]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    initializer_list<tuple<u8string, u16string, u32string, wstring>>
        valid_results = {
            { u8"",                     u"",           U"",                     L"" },

            { u8"ℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳ⷽ",
             u"ℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳ⷽ",                   U"ℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳ⷽ",
             L"ℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳ⷽ" },

            { u8"aaℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳ⷽ",
             u"aaℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳ⷽ",                 U"aaℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳ⷽ",
             L"aaℝ┹ⶬ⯿⎣⊚⻀→⇮⸣⽛╡⽛ⱕ⩳ⷽ" },
            { u8"\u007Fⷽ",               u"\u007Fⷽ",     U"\u007Fⷽ",               L"\u007Fⷽ" },
            { u8"\u0080",               u"\u0080",     U"\u0080",               L"\u0080" },
            { u8"\u07FF",               u"\u07FF",     U"\u07FF",               L"\u07FF" },
            { u8"\u0800",               u"\u0800",     U"\u0800",               L"\u0800" },
            { u8"\uFFFF",               u"\uFFFF",     U"\uFFFF",               L"\uFFFF" },
            { u8"\U00010000",           u"\U00010000", U"\U00010000",           L"\U00010000" },
            { u8"\U0010FFFF",           u"\U0010FFFF", U"\U0010FFFF",           L"\U0010FFFF" },
            { u8"😀",                   u"😀",         U"😀",                   L"😀" },
            { u8"𝄞",                    u"𝄞",          U"𝄞",                    L"𝄞" },
            { u8"a😀b",                 u"a😀b",       U"a😀b",                 L"a😀b" },
            { u8"ℝℝℝ",                  u"ℝℝℝ",        U"ℝℝℝ",                  L"ℝℝℝ" },
    };
    for (auto&& [u8, u16, u32, ws] : valid_results)
    {
        test_valid_unicode_conversion_and_is_valid_unicode(u8, u8);
        test_valid_unicode_conversion_and_is_valid_unicode(u8, u16);
        test_valid_unicode_conversion_and_is_valid_unicode(u8, u32);
        test_valid_unicode_conversion_and_is_valid_unicode(u8, ws);
        test_valid_unicode_conversion_and_is_valid_unicode(u16, u8);
        test_valid_unicode_conversion_and_is_valid_unicode(u16, u16);
        test_valid_unicode_conversion_and_is_valid_unicode(u16, u32);
        test_valid_unicode_conversion_and_is_valid_unicode(u16, ws);
        test_valid_unicode_conversion_and_is_valid_unicode(u32, u8);
        test_valid_unicode_conversion_and_is_valid_unicode(u32, u16);
        test_valid_unicode_conversion_and_is_valid_unicode(u32, u32);
        test_valid_unicode_conversion_and_is_valid_unicode(u32, ws);
    }
}

namespace unicode_bridge_testing
{
    /*!
     * @brief Checks unicode_conversion and is_valid_unicode return the
     * correct values for invalid unicode input arguments.
     * @tparam T
     * @param list_of_test_cases
     */
    template <typename T>
    inline void
        run_unicode_conversion_and_is_valid_unicode_on_invalid_strings(
            const std::vector<std::tuple<
            std::basic_string<T>,
            unicode_bridge::unicode_conversion_error,
            std::basic_string<T>>>& list_of_test_cases
        )
    {
        using namespace unicode_bridge;
        using namespace std;
        for (auto&& [input_string, expected_error, partial_str_res] :
            list_of_test_cases)
        {
            CHECK(is_valid_unicode(input_string) == false);
            INFO("str = " << convert_unicode_to_string(input_string));
            auto test_func
                = [&]<typename TargetType, typename U>(const U input_argument)
            {
                auto check_func =
                    [&](const std::tuple<
                        // Used to catch non-caught exceptions. False is "major
                        // unknown failure".
                        bool,
                        // Catches the half-created output.
                        optional<std::pair<basic_string<TargetType>, std::size_t>>,
                        // Result and optional error.
                        std::expected<
                        std::basic_string<TargetType>,
                        optional<unicode_conversion_error>>>& result_arg)
                    {
                        if (get<0>(result_arg) == false)
                        {
                            INFO("Unknown functio failure");
                            FAIL();
                        }
                        if (get<2>(result_arg).has_value())
                        {
                            string output{ "Unexpected successful unicode_conversion "
                                          "conversion. result is \"" };
                            output.append(
                                unicode_print(get<2>(result_arg).value()).str()
                            );
                            output.append("\"");
                            FAIL(output);
                        }
                        else
                        {
                            // Otherwise, test that the failure is the one expected.
                            if (get<2>(result_arg).error().has_value())
                            {
                                auto& failure_result{ get<2>(result_arg).error().value()
                                };
                                INFO(unicode_print(failure_result.message(input_string))
                                );
                                equal_unicode_error(failure_result, expected_error);
                                auto normalised_res
                                    = value_or_throw(unicode_conversion<TargetType>(
                                        partial_str_res
                                    ));
                                if (get<1>(result_arg).has_value())
                                {
                                    REQUIRE(
                                        (get<1>(result_arg).value().first)
                                        == normalised_res
                                    );
                                    REQUIRE(
                                        (get<1>(result_arg).value().second)
                                        == expected_error.partial_output_size
                                    );
                                }
                            }
                            else
                            {
                                SUCCEED();
                            }
                        }
                    };
                tuple<
                    bool,
                    optional<std::pair<basic_string<TargetType>, std::size_t>>,
                    expected<
                    basic_string<TargetType>,
                    optional<unicode_conversion_error>>>
                    test_arg;
                {
                    test_arg = { true, std::nullopt, basic_string<TargetType>() };
                    auto converted = unicode_conversion<TargetType>(input_argument);
                    get<2>(test_arg) = converted;
                    check_func(test_arg);
                }

                {
                    test_arg = { true, std::nullopt, basic_string<TargetType>() };
                    auto converted
                        = to_optional(unicode_conversion<TargetType>(input_argument));
                    if (converted.has_value())
                    {
                        get<2>(test_arg) = converted.value();
                    }
                    else
                    {
                        get<2>(test_arg) = unexpected(std::nullopt);
                    }
                    check_func(test_arg);
                }

                {
                    basic_string<TargetType> str;
                    const auto converted = unicode_conversion_append(input_argument, str);
                    const auto normalised_res
                        = value_or_throw(unicode_conversion<TargetType>(partial_str_res));
                    REQUIRE(not converted.succeeded);
                    REQUIRE(str == normalised_res);
                    REQUIRE(converted.code_units_written == normalised_res.size());
                }

                {
                    test_arg = { true, std::nullopt, basic_string<TargetType>() };
                    try
                    {
                        auto converted
                            = value_or_throw(unicode_conversion<TargetType>(
                                input_argument
                            ));
                        get<2>(test_arg) = converted;
                    }
                    catch (const unicode_bridge_exception<unicode_conversion_error>&
                        _exception)
                    {
                        get<2>(test_arg) = unexpected(_exception.error());
                    }
                    catch (...)
                    {
                        get<0>(test_arg) = false;
                    }
                    check_func(test_arg);
                }

            };
            auto test_type = [&]<typename TargetType>()
            {
                auto bound_function = [&]<typename U>(const U input_argument)
                {
                    test_func.template operator() < TargetType > (input_argument);
                };
                run_all_string_types(bound_function, input_string);
            };
            // Trying it with all different output types.
            test_type.template operator() < char8_t > ();
            test_type.template operator() < char16_t > ();
            test_type.template operator() < char32_t > ();
        }
    }
} // namespace unicode_bridge_testing

namespace unicode_bridge_test_cases
{
    template <typename CharT>
    std::vector<std::tuple<
        std::basic_string<CharT>,
        unicode_bridge::unicode_conversion_error,
        std::basic_string<CharT>>>
        get_invalid_unicode_conversion_and_is_valid_unicode_data()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge_testing;
        using namespace unicode_bridge::internal;
        std::array<std::u8string, 4> arr;
        initializer_list<tuple<u8string, unicode_conversion_error, u8string>>
            invalid_u8_errors = {
                { mk_unicode<char8_t>({ 0xFF }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_leading_byte(static_cast<char8_t>(0xFF)), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xFE }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_leading_byte(static_cast<char8_t>(0xFE)), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_leading_byte(static_cast<char8_t>(0x80)), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xBF }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_leading_byte(static_cast<char8_t>(0xBF)), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { u8string(u8"abc").append(mk_unicode<char8_t>({ 0xFF }, u8"def")),
                 unicode_conversion_error{ .detail = mk_invalid_leading_byte(static_cast<char8_t>(0xFF)), .character_index = 3, .partial_output_size = 3 }, u8"abc" },

                { mk_unicode<char8_t>({ 0xC2 }, u8""),
                 unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xC2), u8'\0', u8'\0', u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_2_found_1
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xE2 }, u8""),
                 unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xE2), u8'\0', u8'\0', u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_3_found_1
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xE2, 0x80 }, u8""),
                 unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x80),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_3_found_2
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xF0 }, u8""),
                 unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xF0), u8'\0', u8'\0', u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_4_found_1
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xF0, 0x90 }, u8""),
                 unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_4_found_2
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xF0, 0x90, 0x80 }, u8""),
                 unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          static_cast<char8_t>(0x80),
                          u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_4_found_3
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xE2, 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x80),
                          u8'h',
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_3_invalid_indexes_2
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { u8string(u8"abc") + mk_unicode<char8_t>({ 0xF0, 0x90 }, u8"def"),
                 unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          u8'd',
                          u8'e' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_4_invalid_indexes_2_3
                     ), .character_index = 3, .partial_output_size = 3 }, u8"abc" },
                { mk_unicode<char8_t>({ 0xC2, 0x00 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xC2),
                          static_cast<char8_t>(0x00),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_2_invalid_indexes_1
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xC2, 0x20 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xC2),
                          static_cast<char8_t>(0x20),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_2_invalid_indexes_1
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xC2, 0xC0 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xC2),
                          static_cast<char8_t>(0xC0),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_2_invalid_indexes_1
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xE2, 0x80, 0x20 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x20),
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_3_invalid_indexes_2
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xE2, 0x20, 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x20),
                          static_cast<char8_t>(0x80),
                          u8'\0' },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_3_invalid_indexes_1
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xF0, 0x90, 0x20, 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          static_cast<char8_t>(0x20),
                          static_cast<char8_t>(0x80) },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_4_invalid_indexes_2
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xF0, 0x90, 0x80, 0x20 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x20) },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_4_invalid_indexes_3
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xF0, 0x20, 0x80, 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x20),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80) },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_4_invalid_indexes_1
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xC0, 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_overlong_encoding(
                         { static_cast<char8_t>(0xC0),
                          static_cast<char8_t>(0x80),
                          u8'\0',
                          u8'\0' },
                 2, U'\0'
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xC1, 0xBF }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_overlong_encoding(
                         { static_cast<char8_t>(0xC1),
                          static_cast<char8_t>(0xBF),
                          u8'\0',
                          u8'\0' },
                 2, U'\x7F'
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xE0, 0x80, 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_overlong_encoding(
                         { static_cast<char8_t>(0xE0),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80),
                          u8'\0' },
                 3, U'\0'
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xE0, 0x81, 0xBF }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_overlong_encoding(
                         { static_cast<char8_t>(0xE0),
                          static_cast<char8_t>(0x81),
                          static_cast<char8_t>(0xBF),
                          u8'\0' },
                 3, U'\x7F'
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xE0, 0x9F, 0xBF }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_overlong_encoding(
                         { static_cast<char8_t>(0xE0),
                          static_cast<char8_t>(0x9F),
                          static_cast<char8_t>(0xBF),
                          u8'\0' },
                 3, U'\x7FF'
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xF0, 0x80, 0x80, 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_overlong_encoding(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80) },
                 4, U'\0'
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xF0, 0x80, 0x80, 0xBF }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_overlong_encoding(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0xBF) },
                 4, U'\x3F'
                     ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xED, 0xA0, 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xED),
                              static_cast<char8_t>(0xA0),
                              static_cast<char8_t>(0x80),
                              u8'\0' },
                 3, U'\xD800'
                         ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xED, 0xAF, 0xBF }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xED),
                              static_cast<char8_t>(0xAF),
                              static_cast<char8_t>(0xBF),
                              u8'\0' },
                 3, U'\xDBFF'
                         ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xED, 0xB0, 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xED),
                              static_cast<char8_t>(0xB0),
                              static_cast<char8_t>(0x80),
                              u8'\0' },
                 3, U'\xDC00'
                         ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xED, 0xBF, 0xBF }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xED),
                              static_cast<char8_t>(0xBF),
                              static_cast<char8_t>(0xBF),
                              u8'\0' },
                 3, U'\xDFFF'
                         ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xF4, 0x90, 0x80, 0x80 }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xF4),
                              static_cast<char8_t>(0x90),
                              static_cast<char8_t>(0x80),
                              static_cast<char8_t>(0x80) },
                 4, U'\x110000'
                         ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { mk_unicode<char8_t>({ 0xF7, 0xBF, 0xBF, 0xBF }, u8"hello"),
                 unicode_conversion_error{ .detail = mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xF7),
                              static_cast<char8_t>(0xBF),
                              static_cast<char8_t>(0xBF),
                              static_cast<char8_t>(0xBF) },
                 4, U'\x1FFFFF'
                         ), .character_index = 0, .partial_output_size = 0 }, u8"" },
                { u8string(u8"abc")
                     + mk_unicode<char8_t>({ 0xED, 0xA0, 0x80 }, u8"def"),
                 unicode_conversion_error{ .detail = mk_invalid_utf32_code_point_after_utf8_conversion(
                             { static_cast<char8_t>(0xED),
                              static_cast<char8_t>(0xA0),
                              static_cast<char8_t>(0x80),
                              u8'\0' },
                 3, U'\xD800'
                         ), .character_index = 3, .partial_output_size = 3 }, u8"abc" },
        };
        initializer_list<tuple<u16string, unicode_conversion_error, u16string>> invalid_u16_errors = {
            { mk_unicode<char16_t>({ 0xD800 }, u""),
             unicode_conversion_error{ .detail = mk_high_surrogate_then_end_of_stream(u'\xD800', same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, u"" },
            { mk_unicode<char16_t>({ 0xDBFF }, u""),
             unicode_conversion_error{ .detail = mk_high_surrogate_then_end_of_stream(u'\xDBFF', same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, u"" },
            { u16string(u"hello") + mk_unicode<char16_t>({ 0xDBFF }, u""),
             unicode_conversion_error{ .detail = mk_high_surrogate_then_end_of_stream(u'\xDBFF', same_as<CharT, wchar_t>), .character_index = 5, .partial_output_size = 5 }, u"hello" },
            { mk_unicode<char16_t>({ 0xDBFF }, u"hello"),
             unicode_conversion_error{ .detail = mk_high_surrogate_not_followed_by_low_surrogate(u'\xDBFF', u'h', same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, u"" },
            { mk_unicode<char16_t>({ 0xD800, 0xD801 }, u""),
             unicode_conversion_error{ .detail = mk_high_surrogate_not_followed_by_low_surrogate(u'\xD800', u'\xD801', same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, u"" },
            { mk_unicode<char16_t>({ 0xDBFF, 0x4E00 }, u""),
             unicode_conversion_error{ .detail = mk_high_surrogate_not_followed_by_low_surrogate(u'\xDBFF', u'\x4E00', same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, u"" },
            { mk_unicode<char16_t>({ 0x0041, 0xD800, 0x0042, 0x0043 }, u""),
             unicode_conversion_error{ .detail = mk_high_surrogate_not_followed_by_low_surrogate(u'\xD800', u'\x0042', same_as<CharT, wchar_t>), .character_index = 1, .partial_output_size = 1 }, u"A" },
            { mk_unicode<char16_t>({ 0xDC00 }, u""),
             unicode_conversion_error{ .detail = mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, u"" },
            { mk_unicode<char16_t>({ 0xDFFF }, u""),
             unicode_conversion_error{ .detail = mk_unexpected_low_surrogate(u'\xDFFF', same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, u"" },
            { mk_unicode<char16_t>({ 0x0041, 0x0042, 0xDC00 }, u""),
             unicode_conversion_error{ .detail = mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>), .character_index = 2, .partial_output_size = 2 }, u"AB" },
            { mk_unicode<char16_t>({ 0xDC00, 0x0041, 0x0042 }, u""),
             unicode_conversion_error{ .detail = mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, u"" },
            { mk_unicode<char16_t>({ 0xDC00, 0xDC01 }, u""),
             unicode_conversion_error{ .detail = mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, u"" },
        };
        initializer_list<tuple<u32string, unicode_conversion_error, u32string>> invalid_u32_errors = {
            { mk_unicode<char32_t>({ 0xD800 },                    U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\xD800',     same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, U"" },
            { mk_unicode<char32_t>({ 0xDBFF },                    U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\xDBFF',     same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, U"" },
            { mk_unicode<char32_t>({ 0xDC00 },                    U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\xDC00',     same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, U"" },
            { mk_unicode<char32_t>({ 0xDFFF },                    U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\xDFFF',     same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, U"" },
            { mk_unicode<char32_t>({ 0x0041, 0x0042, 0xD800 },    U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\xD800',     same_as<CharT, wchar_t>), .character_index = 2, .partial_output_size = 2 }, U"AB" },
            { mk_unicode<char32_t>({ 0x0041, 0xD800, 0x0042 },    U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\xD800',     same_as<CharT, wchar_t>), .character_index = 1, .partial_output_size = 1 }, U"A" },
            { mk_unicode<char32_t>({ 0x11'0000 },                 U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\x110000',   same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, U"" },
            { mk_unicode<char32_t>({ 0x20'0000 },                 U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\x200000',   same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, U"" },
            { mk_unicode<char32_t>({ 0xFFFF'FFFF },               U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\xFFFFFFFF', same_as<CharT, wchar_t>), .character_index = 0, .partial_output_size = 0 }, U"" },
            { mk_unicode<char32_t>({ 0x0041, 0x0042, 0x11'0000 }, U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\x110000',   same_as<CharT, wchar_t>), .character_index = 2, .partial_output_size = 2 }, U"AB" },
            { mk_unicode<char32_t>({ 0x0041, 0x11'0000, 0x0042 }, U""),
             unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(U'\x110000',   same_as<CharT, wchar_t>), .character_index = 1, .partial_output_size = 1 }, U"A" },
        };
        vector<tuple<
            basic_string<CharT>,
            unicode_conversion_error,
            basic_string<CharT>>>
            rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [unicode_str, err, partial_str] : list_arg)
            {
                rv.push_back(make_tuple(
                    spl_convert<CharT>(unicode_str),
                    err,
                    spl_convert<CharT>(partial_str)
                ));
            }
        };
        if constexpr (same_as<char8_t, CharT>)
        {
            fill_vector_func(invalid_u8_errors);
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            fill_vector_func(invalid_u16_errors);
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            fill_vector_func(invalid_u32_errors);
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                fill_vector_func(invalid_u16_errors);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                fill_vector_func(invalid_u32_errors);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "unicode_conversion and is_valid_unicode is correct for invalid "
    "u8strings",
    "[unicode_conversion,is_valid_unicode]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_u8
        = get_invalid_unicode_conversion_and_is_valid_unicode_data<char8_t>();
    run_unicode_conversion_and_is_valid_unicode_on_invalid_strings(
        error_results_u8
    );
}

TEST_CASE(
    "unicode_conversion and is_valid_unicode is correct for invalid "
    "u16strings",
    "[unicode_conversion,is_valid_unicode]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_u16
        = get_invalid_unicode_conversion_and_is_valid_unicode_data<char16_t>();
    run_unicode_conversion_and_is_valid_unicode_on_invalid_strings(
        error_results_u16
    );
}

TEST_CASE(
    "unicode_conversion and is_valid_unicode is correct for invalid "
    "u32strings",
    "[unicode_conversion,is_valid_unicode]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_u32
        = get_invalid_unicode_conversion_and_is_valid_unicode_data<char32_t>();
    run_unicode_conversion_and_is_valid_unicode_on_invalid_strings(
        error_results_u32
    );
}

TEST_CASE(
    "unicode_conversion and is_valid_unicode is correct for invalid "
    "wstrings",
    "[unicode_conversion,is_valid_unicode]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_ws
        = get_invalid_unicode_conversion_and_is_valid_unicode_data<wchar_t>();
    run_unicode_conversion_and_is_valid_unicode_on_invalid_strings(
        error_results_ws
    );
}

namespace unicode_bridge_testing
{
    /*!
     * @brief Checks that next_char32_t returns the correct values.
     * @tparam CharT
     * @param valid_strs_arg
     */
    template <typename CharT>
    inline void
        run_valid_next_char32_t_checks(
            const std::vector<std::pair<
            std::basic_string<CharT>,
            std::vector<std::pair<char32_t, std::ptrdiff_t>>>>&valid_strs_arg
        )
    {
        using namespace std;
        using namespace unicode_bridge;
        for (auto&& [str, expected_output] : valid_strs_arg)
        {
            INFO("str = " << convert_unicode_to_string(str));
            auto test_func = [&]<typename U>(const U input_argument)
            {
                auto   begin_iterator = std::begin(input_argument);
                auto   current_iterator = std::begin(input_argument);
                auto   end_iterator = std::end(input_argument);
                size_t idx{ 1 };
                for (auto& [unicode_char, iterator_index] : expected_output)
                {
                    INFO(
                        "Expected output index = "
                        << idx << " Expected character = `"
                        << convert_unicode_to_string(u32string(1, unicode_char))
                        << ", iterator index = " << iterator_index
                    );
                    ++idx;
                    auto test_result_1 = [&](const auto& pair_arg)
                        {
                            REQUIRE(pair_arg.first == unicode_char);
                            REQUIRE(std::cmp_equal(pair_arg.second, iterator_index));
                        };
                    // Test with error returned.
                    auto res = next_char32(current_iterator, end_iterator);
                    if (res.has_value())
                    {
                        test_result_1(res.value());
                    }
                    else
                    {
                        FAIL(
                            "Unexpected error \""
                            << convert_unicode_to_string(res.error().message())
                            << "\""
                        );
                    }
                    // Test without error returned.
                    auto res2
                        = to_optional(next_char32(current_iterator, end_iterator));
                    if (res2.has_value())
                    {
                        test_result_1(res2.value());
                    }
                    else
                    {
                        FAIL("Unexpected empty optional");
                    }

                    try
                    {
                        // Checks that with_exception also returns the
                        // correct value.
                        auto res2a = value_or_throw(next_char32(
                            current_iterator, end_iterator
                        ));
                        test_result_1(res2a);
                    }
                    catch (const unicode_bridge_exception<next_char32_error>&
                        unexpected_exception)
                    {
                        string msg = "Unexpected exception: \"";
                        msg.append(convert_unicode_to_string(
                            unexpected_exception.error().message(

                            )
                        ));
                        msg.append("\"");
                        FAIL(msg);
                    }
                    catch (...)
                    {
                        string msg = "Unexpected, unknown exception";
                        FAIL(msg);
                    }

                    auto new_iterator = current_iterator;

                    auto test_result_2 = [&](const auto& character_arg)
                        {
                            CHECK(character_arg == unicode_char);
                            CHECK(
                                std::distance(current_iterator, new_iterator)
                                == iterator_index
                            );
                        };

                    // Next with error returned and increment iterator.
                    auto res3 = next_char32_and_increment_iterator(
                        new_iterator, end_iterator
                    );
                    if (res3.has_value())
                    {
                        test_result_2(res3.value());
                    }
                    else
                    {
                        auto str_as_u8 = res.error().message();
                        auto str_containing_u8
                            = string(str_as_u8.begin(), str_as_u8.end());
                        FAIL("Unexpected error \"" << str_containing_u8);
                    }

                    // Next with no error returned and increment iterator.
                    // Reset iterator.
                    new_iterator = current_iterator;
                    auto res4 = to_optional(next_char32_and_increment_iterator(
                        new_iterator, end_iterator
                    ));
                    if (res4.has_value())
                    {
                        test_result_2(res4.value());
                    }
                    else
                    {
                        FAIL("Unexpected empty optional");
                    }
                    new_iterator = current_iterator;
                    try
                    {
                        // Checks that with_exception also returns the
                        // correct value.
                        auto res4a
                            = value_or_throw(next_char32_and_increment_iterator(
                                new_iterator, end_iterator
                            ));
                        test_result_2(res4a);
                    }
                    catch (const unicode_bridge_exception<next_char32_error>&
                        unexpected_exception)
                    {
                        string msg = "Unexpected exception: \"";
                        msg.append(convert_unicode_to_string(
                            unexpected_exception.error().message()
                        ));
                        msg.append("\"");
                        FAIL(msg);
                    }
                    catch (...)
                    {
                        string msg = "Unexpected, unknown exception";
                        FAIL(msg);
                    }

                    // Now test all the backwards versions too.
                    auto next_iterator = current_iterator + iterator_index;
                    auto res5 = prev_char32(next_iterator, begin_iterator);
                    if (res5.has_value())
                    {
                        test_result_1(res5.value());
                    }
                    else
                    {
                        FAIL(
                            "Unexpected error \""
                            << convert_unicode_to_string(res5.error().message())
                            << "\""
                        );
                    }
                    // Test without error returned.
                    auto res6 = to_optional(prev_char32(next_iterator, begin_iterator));
                    if (res6.has_value())
                    {
                        test_result_1(res6.value());
                    }
                    else
                    {
                        FAIL("Unexpected empty optional");
                    }

                    try
                    {
                        // Checks that with_exception also returns the
                        // correct value.
                        auto res6a = value_or_throw(prev_char32(
                            next_iterator, begin_iterator
                        ));
                        test_result_1(res6a);
                    }
                    catch (const unicode_bridge_exception<prev_char32_error>&
                        unexpected_exception)
                    {
                        string msg = "Unexpected exception: \"";
                        msg.append(convert_unicode_to_string(
                            unexpected_exception.error().message(

                            )
                        ));
                        msg.append("\"");
                        FAIL(msg);
                    }
                    catch (...)
                    {
                        string msg = "Unexpected, unknown exception";
                        FAIL(msg);
                    }
                    new_iterator = next_iterator;
                    auto res7 = prev_char32_and_decrement_iterator(
                        new_iterator, begin_iterator
                    );
                    auto test_result_3 = [&](const auto& character_arg)
                        {
                            CHECK(character_arg == unicode_char);
                            CHECK(
                                std::distance(new_iterator, next_iterator)
                                == (iterator_index)
                            );
                        };
                    if (res7.has_value())
                    {
                        test_result_3(res7.value());
                    }
                    else
                    {
                        auto str_as_u8 = res7.error().message();
                        auto str_containing_u8
                            = string(str_as_u8.begin(), str_as_u8.end());
                        FAIL("Unexpected error \"" << str_containing_u8);
                    }

                    // Next with no error returned and increment iterator.
                    // Reset iterator.
                    new_iterator = next_iterator;
                    auto res8 = to_optional(prev_char32_and_decrement_iterator(
                        new_iterator, begin_iterator
                    ));
                    if (res8.has_value())
                    {
                        test_result_3(res8.value());
                    }
                    else
                    {
                        FAIL("Unexpected empty optional");
                    }
                    new_iterator = next_iterator;
                    try
                    {
                        // Checks that with_exception also returns the
                        // correct value.
                        auto res4a
                            = value_or_throw(prev_char32_and_decrement_iterator(
                                new_iterator, begin_iterator
                            ));
                        test_result_3(res4a);
                    }
                    catch (const unicode_bridge_exception<prev_char32_error>&
                        unexpected_exception)
                    {
                        string msg = "Unexpected exception: \"";
                        msg.append(convert_unicode_to_string(
                            unexpected_exception.error().message()
                        ));
                        msg.append("\"");
                        FAIL(msg);
                    }
                    catch (...)
                    {
                        string msg = "Unexpected, unknown exception";
                        FAIL(msg);
                    }

                    // Incrmeent iterator to the next code point for hte
                    // next test.
                    to_optional(next_char32_and_increment_iterator(
                        current_iterator, end_iterator
                    ));
                }
            };
            // Run all string tests but without single char, or c string.
            run_all_string_types<decltype(test_func), decltype(str), false, false>(
                test_func, str
            );
        }
    }
} // namespace unicode_bridge_testing

namespace unicode_bridge_test_cases
{
    template <typename CharT>
    std::vector<std::pair<
        std::basic_string<CharT>,
        std::vector<std::pair<char32_t, std::ptrdiff_t>>>>
        get_valid_next_char_32_t_data()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge_testing;
        using namespace unicode_bridge::internal;
        std::array<std::u8string, 4> arr;
        initializer_list<pair<u8string, vector<pair<char32_t, ptrdiff_t>>>>
            valid_results_u8 = {
            // single ASCII character
            { u8"a",
             {
                 { U'a', 1 },
             } },

             // all four byte-length encodings
             { u8"a£→𝄞",
              {
                  { U'a', 1 },
                  { U'£', 2 },
                  { U'→', 3 },
                  { U'𝄞', 4 },
              } },

              // all 2-byte, tests no byte-length transitions
              { u8"£©®",
               {
                   { U'£', 2 },
                   { U'©', 2 },
                   { U'®', 2 },
               } },

               // mixed ASCII and multibyte with a 4-byte in the middle
               { u8"a😀b",
                {
                    { U'a', 1 },
                    { U'😀', 4 },
                    { U'b', 1 },
                } },

                // modifier/combining character mixed with others
                { u8"aⷽ→",
                 {
                     { U'a', 1 },
                     { U'ⷽ', 3 },
                     { U'→', 3 },
                 } },
        };
        initializer_list<pair<u16string, vector<pair<char32_t, ptrdiff_t>>>>
            valid_results_u16 = {
            // single ASCII character
            { u"a",
             {
                 { U'a', 1 },
             } },

             // BMP only, all 1 code unit
             { u"a→£",
              {
                  { U'a', 1 },
                  { U'→', 1 },
                  { U'£', 1 },
              } },

              // surrogate pair only
              { u"𝄞",
               {
                   { U'𝄞', 2 },
               } },

               // BMP mixed with surrogate pairs
               { u"a→𝄞£😀",
                {
                    { U'a', 1 },
                    { U'→', 1 },
                    { U'𝄞', 2 },
                    { U'£', 1 },
                    { U'😀', 2 },
                } },

                // consecutive surrogate pairs
                { u"𝄞😀",
                 {
                     { U'𝄞', 2 },
                     { U'😀', 2 },
                 } },
        };
        initializer_list<pair<u32string, vector<pair<char32_t, ptrdiff_t>>>>
            valid_results_u32 = {
            // single ASCII character
            { U"a",
             {
                 { U'a', 1 },
             } },

             // mix of ranges, all 1 code unit
             { U"a→𝄞",
              {
                  { U'a', 1 },
                  { U'→', 1 },
                  { U'𝄞', 1 },
              } },

              // supplementary plane characters
              { U"𝄞😀",
               {
                   { U'𝄞', 1 },
                   { U'😀', 1 },
               } },

               // boundary codepoints
               { U"\u007F\u0080\u07FF\u0800",
                {
                    { U'\u007F', 1 },
                    { U'\u0080', 1 },
                    { U'\u07FF', 1 },
                    { U'\u0800', 1 },
                } },

                // modifier mixed with others
                { U"aⷽ→",
                 {
                     { U'a', 1 },
                     { U'ⷽ', 1 },
                     { U'→', 1 },
                 } },
        };
        vector<pair<basic_string<CharT>, vector<pair<char32_t, ptrdiff_t>>>> rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [unicode_str, vect] : list_arg)
            {
                rv.push_back(make_pair(spl_convert<CharT>(unicode_str), vect));
            }
        };
        if constexpr (same_as<char8_t, CharT>)
        {
            fill_vector_func(valid_results_u8);
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            fill_vector_func(valid_results_u16);
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            fill_vector_func(valid_results_u32);
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                fill_vector_func(valid_results_u16);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                fill_vector_func(valid_results_u32);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "next_char32_t, next_char32_t_and_increment_iterator, prev_char32_t and "
    "prev_char32_t_and_decrement_iterator are correct "
    "for char8_t arguments",
    "[next_char32_t,next_char32_t_and_increment_iterator,prev_char32_t,prev_"
    "char32_t_and_decrement_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    run_valid_next_char32_t_checks(get_valid_next_char_32_t_data<char8_t>());
}

TEST_CASE(
    "next_char32_t, next_char32_t_and_increment_iterator, prev_char32_t and "
    "prev_char32_t_and_decrement_iterator are correct for "
    "char16_t arguments",
    "[next_char32_t,next_char32_t_and_increment_iterator,prev_char32_t,prev_"
    "char32_t_and_decrement_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    run_valid_next_char32_t_checks(get_valid_next_char_32_t_data<char16_t>());
}

TEST_CASE(
    "next_char32_t, next_char32_t_and_increment_iterator, prev_char32_t and "
    "prev_char32_t_and_decrement_iterator are correct for "
    "char32_t arguments",
    "[next_char32_t,next_char32_t_and_increment_iterator,prev_char32_t,prev_"
    "char32_t_and_decrement_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    run_valid_next_char32_t_checks(get_valid_next_char_32_t_data<char32_t>());
}

TEST_CASE(
    "next_char32_t, next_char32_t_and_increment_iterator, prev_char32_t and "
    "prev_char32_t_and_decrement_iterator are correct for "
    "wchar_t arguments",
    "[next_char32_t,next_char32_t_and_increment_iterator,prev_char32_t,prev_"
    "char32_t_and_decrement_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    run_valid_next_char32_t_checks(get_valid_next_char_32_t_data<wchar_t>());
}

namespace unicode_bridge_testing
{
    template <typename CharT>
    inline void
        run_invalid_next_char32_t_checks(
            const std::vector<std::tuple<
            std::basic_string<CharT>,
            size_t,
            unicode_bridge::next_char32_error>>&invalid_strs_arg
        )
    {
        using namespace std;
        using namespace unicode_bridge;
        size_t info_idx{ 1 };
        auto   char_printer = [&]<typename T>(const T character_arg)
        {
            return convert_unicode_to_string(basic_string<T>(1, character_arg));
        };
        for (auto&& [str, idx, expected_output] : invalid_strs_arg)
        {
            INFO(info_idx);
            ++info_idx;
            INFO("str = " << convert_unicode_to_string(str));
            auto test_func = [&]<typename U>(const U input_argument)
            {
                auto current_iterator = std::begin(input_argument);
                auto end_iterator = std::end(input_argument);
                current_iterator += idx;

                auto res = next_char32(current_iterator, end_iterator);
                if (res.has_value())
                {
                    FAIL(
                        "Unexpected success. Values returned = `"
                        << char_printer(res.value().first) << "', "
                        << res.value().second
                    );
                }
                else
                {
                    equal_next_char32_error(res.error(), expected_output);
                }

                auto res2 = to_optional(next_char32(current_iterator, end_iterator));
                if (res2.has_value())
                {
                    FAIL(
                        "Unexpected success. Values returned = `"
                        << char_printer(res.value().first) << "', "
                        << res.value().second
                    );
                }
                else
                {
                    SUCCEED("Returned std::nullopt, as expected");
                }

                try
                {
                    std::ignore = value_or_throw(next_char32(
                        current_iterator, end_iterator
                    ));
                    FAIL("Unexpected successful call of "
                        "next_char32_t_with_exception.");
                }
                catch (const unicode_bridge_exception<next_char32_error>& _exception
                    )
                {
                    equal_next_char32_error(_exception.error(), expected_output);
                }
                catch (...)
                {
                    string msg = "Unexpected, unknown exception";
                    FAIL(msg);
                }

                auto new_iterator = current_iterator;
                auto res3 = next_char32_and_increment_iterator(
                    new_iterator, end_iterator
                );
                if (res3.has_value())
                {
                    FAIL(
                        "Unexpected success. Values returned = `"
                        << char_printer(res.value().first) << "'"
                    );
                }
                else
                {
                    equal_next_char32_error(res.error(), expected_output);
                    CHECK(std::distance(new_iterator, current_iterator) == 0);
                }

                new_iterator = current_iterator;
                auto res4 = to_optional(next_char32_and_increment_iterator(
                    new_iterator, end_iterator
                ));
                if (res4.has_value())
                {
                    FAIL(
                        "Unexpected success. Values returned = `"
                        << char_printer(res.value().first) << "'"
                    );
                }
                else
                {
                    CHECK(std::distance(new_iterator, current_iterator) == 0);
                }
                try
                {
                    std::ignore = value_or_throw(next_char32_and_increment_iterator(
                        new_iterator, end_iterator
                    ));
                    FAIL("Unexpected successful call of "
                        "next_char32_t_with_exception.");
                }
                catch (const unicode_bridge_exception<next_char32_error>& _exception
                    )
                {
                    equal_next_char32_error(_exception.error(), expected_output);
                }
                catch (...)
                {
                    string msg = "Unexpected, unknown exception";
                    FAIL(msg);
                }
            };
            run_all_string_types<decltype(test_func), decltype(str), false, false>(
                test_func, str
            );
        }
    }
} // namespace unicode_bridge_testing

namespace unicode_bridge_test_cases
{
    template <typename CharT>
    std::vector<std::tuple<
        std::basic_string<CharT>,
        std::size_t,
        unicode_bridge::next_char32_error>>
        get_invalid_next_char32_t_data()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge_testing;
        using namespace unicode_bridge::internal;
        std::array<std::u8string, 4> arr;
        initializer_list<tuple<u8string, size_t, next_char32_error>>
            invalid_u8_errors = {
            // invalid leading byte at offset 0
            { mk_unicode<char8_t>({ 0xFF }),
             0, mk_next_forward_error(
                 mk_invalid_leading_byte(static_cast<char8_t>(0xFF))
             ) },
            { mk_unicode<char8_t>({ 0x80 }),
             0, mk_next_forward_error(
                 mk_invalid_leading_byte(static_cast<char8_t>(0x80))
             ) },
            { mk_unicode<char8_t>({ 0xBF }),
             0, mk_next_forward_error(
                 mk_invalid_leading_byte(static_cast<char8_t>(0xBF))
             ) },
            { mk_unicode<char8_t>({ 0xFF }),
             0, mk_next_forward_error(
                 mk_invalid_leading_byte(static_cast<char8_t>(0xFF))
             ) },
            // invalid leading byte mid-string
            { u8string(u8"a") + mk_unicode<char8_t>({ 0xFF }),
             1, mk_next_forward_error(
                 mk_invalid_leading_byte(static_cast<char8_t>(0xFF))
             ) },
            { u8string(u8"ab") + mk_unicode<char8_t>({ 0x80 }),
             2, mk_next_forward_error(
                 mk_invalid_leading_byte(static_cast<char8_t>(0x80))
             ) },
            { u8string(u8"abc") + mk_unicode<char8_t>({ 0xFE }),
             3, mk_next_forward_error(
                 mk_invalid_leading_byte(static_cast<char8_t>(0xFE))
             ) },

            // truncated sequence at offset 0
            { mk_unicode<char8_t>({ 0xC2 }),
             0, mk_next_forward_error(mk_truncated_sequence(
                 { static_cast<char8_t>(0xC2), u8'\0', u8'\0', u8'\0' },
             forward_scan_unicode_error::truncated_sequence_sub_error::
                     expected_2_found_1
             )) },
            { mk_unicode<char8_t>({ 0xE2 }),
             0, mk_next_forward_error(mk_truncated_sequence(
                 { static_cast<char8_t>(0xE2), u8'\0', u8'\0', u8'\0' },
             forward_scan_unicode_error::truncated_sequence_sub_error::
                     expected_3_found_1
             )) },
            { mk_unicode<char8_t>({ 0xE2, 0x80 }),
             0, mk_next_forward_error(mk_truncated_sequence(
                 { static_cast<char8_t>(0xE2),
                  static_cast<char8_t>(0x80),
                  u8'\0',
                  u8'\0' },
             forward_scan_unicode_error::truncated_sequence_sub_error::
                     expected_3_found_2
             )) },
            { mk_unicode<char8_t>({ 0xF0 }),
             0, mk_next_forward_error(mk_truncated_sequence(
                 { static_cast<char8_t>(0xF0), u8'\0', u8'\0', u8'\0' },
             forward_scan_unicode_error::truncated_sequence_sub_error::
                     expected_4_found_1
             )) },
            { mk_unicode<char8_t>({ 0xF0, 0x90 }),
             0, mk_next_forward_error(mk_truncated_sequence(
                 { static_cast<char8_t>(0xF0),
                  static_cast<char8_t>(0x90),
                  u8'\0',
                  u8'\0' },
             forward_scan_unicode_error::truncated_sequence_sub_error::
                     expected_4_found_2
             )) },
            { mk_unicode<char8_t>({ 0xF0, 0x90, 0x80 }),
             0, mk_next_forward_error(mk_truncated_sequence(
                 { static_cast<char8_t>(0xF0),
                  static_cast<char8_t>(0x90),
                  static_cast<char8_t>(0x80),
                  u8'\0' },
             forward_scan_unicode_error::truncated_sequence_sub_error::
                     expected_4_found_3
             )) },
            // truncated sequence mid-string
            { u8string(u8"a") + mk_unicode<char8_t>({ 0xC2 }),
             1, mk_next_forward_error(mk_truncated_sequence(
                 { static_cast<char8_t>(0xC2), u8'\0', u8'\0', u8'\0' },
             forward_scan_unicode_error::truncated_sequence_sub_error::
                     expected_2_found_1
             )) },
            { u8string(u8"ab") + mk_unicode<char8_t>({ 0xE2, 0x80 }),
             2, mk_next_forward_error(mk_truncated_sequence(
                 { static_cast<char8_t>(0xE2),
                  static_cast<char8_t>(0x80),
                  u8'\0',
                  u8'\0' },
             forward_scan_unicode_error::truncated_sequence_sub_error::
                     expected_3_found_2
             )) },
            { u8string(u8"abc") + mk_unicode<char8_t>({ 0xF0, 0x90, 0x80 }),
             3, mk_next_forward_error(mk_truncated_sequence(
                 { static_cast<char8_t>(0xF0),
                  static_cast<char8_t>(0x90),
                  static_cast<char8_t>(0x80),
                  u8'\0' },
             forward_scan_unicode_error::truncated_sequence_sub_error::
                     expected_4_found_3
             )) },

            // invalid continuation byte at offset 0
            { mk_unicode<char8_t>({ 0xC2, 0x20 }),
             0, mk_next_forward_error(
                 mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xC2),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_2_invalid_indexes_1
                 )
             ) },
            { mk_unicode<char8_t>({ 0xE2, 0x21, 0x80 }),
             0, mk_next_forward_error(
                 mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xE2),
                      static_cast<char8_t>(0x21),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_3_invalid_indexes_1
                 )
             ) },
            { mk_unicode<char8_t>({ 0xE2, 0x80, 0x20 }),
             0, mk_next_forward_error(
                 mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xE2),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x00) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_3_invalid_indexes_2
                 )
             ) },
            { mk_unicode<char8_t>({ 0xF0, 0x20, 0x80, 0x80 }),
             0, mk_next_forward_error(
                 mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_1
                 )
             ) },
            { mk_unicode<char8_t>({ 0xF0, 0x90, 0x20, 0x80 }),
             0, mk_next_forward_error(
                 mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x90),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x80) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_2
                 )
             ) },
            { mk_unicode<char8_t>({ 0xF0, 0x90, 0x80, 0x20 }),
             0, mk_next_forward_error(
                 mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x90),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x20) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_3
                 )
             ) },
            // invalid continuation byte mid-string
            { u8string(u8"a") + mk_unicode<char8_t>({ 0xC2, 0x20 }),
             1, mk_next_forward_error(
                 mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xC2),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_2_invalid_indexes_1
                 )
             ) },
            { u8string(u8"ab") + mk_unicode<char8_t>({ 0xE2, 0x80, 0x20 }),
             2, mk_next_forward_error(
                 mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xE2),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x00) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_3_invalid_indexes_2
                 )
             ) },
            { u8string(u8"abc") + mk_unicode<char8_t>({ 0xF0, 0x90, 0x80, 0x20 }),
             3, mk_next_forward_error(
                 mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x90),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x20) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_3
                 )
             ) },
            // overlong at offset 0
            { mk_unicode<char8_t>({ 0xC0, 0x80 }),
             0, mk_next_forward_error(mk_overlong_encoding(
                 { static_cast<char8_t>(0xC0),
                  static_cast<char8_t>(0x80),
                  static_cast<char8_t>(0x00),
                  static_cast<char8_t>(0x00) },
             2, U'\0'
             )) },
            { mk_unicode<char8_t>({ 0xC1, 0xBF }),
             0, mk_next_forward_error(mk_overlong_encoding(
                 { static_cast<char8_t>(0xC1),
                  static_cast<char8_t>(0xBF),
                  static_cast<char8_t>(0x00),
                  static_cast<char8_t>(0x00) },
             2, U'\u007F'
             )) },
            { mk_unicode<char8_t>({ 0xE0, 0x9F, 0xBF }),
             0, mk_next_forward_error(mk_overlong_encoding(
                 { static_cast<char8_t>(0xE0),
                  static_cast<char8_t>(0x9F),
                  static_cast<char8_t>(0xBF),
                  static_cast<char8_t>(0x00) },
             3, U'\u07FF'
             )) },
            { mk_unicode<char8_t>({ 0xF0, 0x80, 0x80, 0x80 }),
             0, mk_next_forward_error(mk_overlong_encoding(
                 { static_cast<char8_t>(0xF0),
                  static_cast<char8_t>(0x80),
                  static_cast<char8_t>(0x80),
                  static_cast<char8_t>(0x80) },
             4, U'\0'
             )) },

            // overlong mid-string
            { u8string(u8"a") + mk_unicode<char8_t>({ 0xC0, 0x80 }),
             1, mk_next_forward_error(mk_overlong_encoding(
                 { static_cast<char8_t>(0xC0),
                  static_cast<char8_t>(0x80),
                  static_cast<char8_t>(0x00),
                  static_cast<char8_t>(0x00) },
             2, U'\0'
             )) },
            { u8string(u8"ab") + mk_unicode<char8_t>({ 0xE0, 0x9F, 0xBF }),
             2, mk_next_forward_error(mk_overlong_encoding(
                 { static_cast<char8_t>(0xE0),
                  static_cast<char8_t>(0x9F),
                  static_cast<char8_t>(0xBF),
                  static_cast<char8_t>(0x00) },
             3, U'\u07FF'
             )) },
            { u8string(u8"abc") + mk_unicode<char8_t>({ 0xF0, 0x80, 0x80, 0x80 }),
             3, mk_next_forward_error(mk_overlong_encoding(
                 { static_cast<char8_t>(0xF0),
                  static_cast<char8_t>(0x80),
                  static_cast<char8_t>(0x80),
                  static_cast<char8_t>(0x80) },
             4, U'\0'
             )) },
            // surrogates / out of range at offset 0
            { mk_unicode<char8_t>({ 0xED, 0xA0, 0x80 }),
             0, mk_next_forward_error(
                 mk_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xED),
                          static_cast<char8_t>(0xA0),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x00) },
             3, U'\xD800'
                     )
             ) },
            { mk_unicode<char8_t>({ 0xED, 0xBF, 0xBF }),
             0, mk_next_forward_error(
                 mk_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xED),
                          static_cast<char8_t>(0xBF),
                          static_cast<char8_t>(0xBF),
                          static_cast<char8_t>(0x00) },
             3, U'\xDFFF'
                     )
             ) },
            { mk_unicode<char8_t>({ 0xF4, 0x90, 0x80, 0x80 }),
             0, mk_next_forward_error(
                 mk_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xF4),
                          static_cast<char8_t>(0x90),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80) },
             4, U'\x110000'
                     )
             ) },
            // surrogates / out of range mid-string
            { u8string(u8"a") + mk_unicode<char8_t>({ 0xED, 0xA0, 0x80 }),
             1, mk_next_forward_error(
                 mk_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xED),
                          static_cast<char8_t>(0xA0),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x00) },
             3, U'\xD800'
                     )
             ) },
            { u8string(u8"ab") + mk_unicode<char8_t>({ 0xED, 0xBF, 0xBF }),
             2, mk_next_forward_error(
                 mk_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xED),
                          static_cast<char8_t>(0xBF),
                          static_cast<char8_t>(0xBF),
                          static_cast<char8_t>(0x00) },
             3, U'\xDFFF'
                     )
             ) },
            { u8string(u8"abc") + mk_unicode<char8_t>({ 0xF4, 0x90, 0x80, 0x80 }),
             3, mk_next_forward_error(
                 mk_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xF4),
                          static_cast<char8_t>(0x90),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80) },
             4, U'\x110000'
                     )
             ) },
            // advance into the middle of a 2-byte sequence
            { u8"£",
             1, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0xA3))
             ) },

            // advance into the middle of a 3-byte sequence
            { u8"→",
             1, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x86))
             ) },
            { u8"→",
             2, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x92))
             ) },

            // advance into the middle of a 4-byte sequence
            { u8"𝄞",
             1, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x9D))
             ) },
            { u8"𝄞",
             2, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x84))
             ) },
            { u8"𝄞",
             3, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x9E))
             ) },

            // advance past ASCII into middle of multibyte
            { u8"a£",
             2, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0xA3))
             ) },
            { u8"a→",
             2, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x86))
             ) },
            { u8"a→",
             3, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x92))
             ) },
            { u8"a𝄞",
             2, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x9D))
             ) },

            // advance past a valid multibyte into middle of another
            { u8"£→",
             3, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x86))
             ) },
            { u8"→𝄞",
             4, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x9D))
             ) },
            { u8"→𝄞",
             5, mk_next_forward_error(
                 mk_invalid_leading_byte(char8_t(0x84))
             ) },
        };

        initializer_list<tuple<u16string, size_t, next_char32_error>> invalid_u16_errors = {
            // high surrogate then end of stream at offset 0
            { mk_unicode<char16_t>({ 0xD800 }),
             0, mk_next_forward_error(
                 mk_high_surrogate_then_end_of_stream(u'\xD800', same_as<CharT, wchar_t>)
             ) },
            { mk_unicode<char16_t>({ 0xDBFF }),
             0, mk_next_forward_error(
                 mk_high_surrogate_then_end_of_stream(u'\xDBFF', same_as<CharT, wchar_t>)
             ) },

            // high surrogate then end of stream mid-string
            { u16string(u"a") + mk_unicode<char16_t>({ 0xD800 }),
             1, mk_next_forward_error(
                 mk_high_surrogate_then_end_of_stream(u'\xD800', same_as<CharT, wchar_t>)
             ) },
            { u16string(u"ab") + mk_unicode<char16_t>({ 0xDBFF }),
             2, mk_next_forward_error(
                 mk_high_surrogate_then_end_of_stream(u'\xDBFF', same_as<CharT, wchar_t>)
             ) },
            { u16string(u"abc") + mk_unicode<char16_t>({ 0xD800 }),
             3, mk_next_forward_error(
                 mk_high_surrogate_then_end_of_stream(u'\xD800', same_as<CharT, wchar_t>)
             ) },

            // high surrogate not followed by low surrogate at offset 0
            { mk_unicode<char16_t>({ 0xD800, 0xD801 }),
             0, mk_next_forward_error(
                 mk_high_surrogate_not_followed_by_low_surrogate(u'\xD800', u'\xD801', same_as<CharT, wchar_t>)
             ) },
            { mk_unicode<char16_t>({ 0xDBFF, 0x4E00 }),
             0, mk_next_forward_error(
                 mk_high_surrogate_not_followed_by_low_surrogate(u'\xDBFF', u'\x4E00', same_as<CharT, wchar_t>)
             ) },
            { mk_unicode<char16_t>({ 0xDBFF }, u"hello"),
             0, mk_next_forward_error(
                 mk_high_surrogate_not_followed_by_low_surrogate(u'\xDBFF', u'h', same_as<CharT, wchar_t>)
             ) },

            // high surrogate not followed by low surrogate mid-string
            { u16string(u"a") + mk_unicode<char16_t>({ 0xD800, 0xD801 }),
             1, mk_next_forward_error(
                 mk_high_surrogate_not_followed_by_low_surrogate(u'\xD800', u'\xD801', same_as<CharT, wchar_t>)
             ) },
            { u16string(u"ab") + mk_unicode<char16_t>({ 0xDBFF, 0x4E00 }),
             2, mk_next_forward_error(
                 mk_high_surrogate_not_followed_by_low_surrogate(u'\xDBFF', u'\x4E00', same_as<CharT, wchar_t>)
             ) },
            { u16string(u"abc") + mk_unicode<char16_t>({ 0xDBFF }, u"hello"),
             3, mk_next_forward_error(
                 mk_high_surrogate_not_followed_by_low_surrogate(u'\xDBFF', u'h', same_as<CharT, wchar_t>)
             ) },

            // unexpected low surrogate at offset 0
            { mk_unicode<char16_t>({ 0xDC00 }),
             0, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>)
             ) },
            { mk_unicode<char16_t>({ 0xDFFF }),
             0, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDFFF', same_as<CharT, wchar_t>)
             ) },
            { mk_unicode<char16_t>({ 0xDC00, 0xDC01 }),
             0, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>)
             ) },

            // unexpected low surrogate mid-string
            { u16string(u"a") + mk_unicode<char16_t>({ 0xDC00 }),
             1, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>)
             ) },
            { u16string(u"ab") + mk_unicode<char16_t>({ 0xDFFF }),
             2, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDFFF', same_as<CharT, wchar_t>)
             ) },
            { u16string(u"abc") + mk_unicode<char16_t>({ 0xDC00 }),
             3, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDC00', same_as<CharT, wchar_t>)
             ) },
            // advance into the low surrogate of a pair
            { u"𝄞",
             1, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDD1E', same_as<CharT, wchar_t>)
             ) },
            { u"😀",
             1, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDE00', same_as<CharT, wchar_t>)
             ) },

            // advance past BMP character into low surrogate
            { u"a𝄞",
             2, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDD1E', same_as<CharT, wchar_t>)
             ) },
            { u"→𝄞",
             2, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDD1E', same_as<CharT, wchar_t>)
             ) },

            // advance past one surrogate pair into low surrogate of
            // next
            { u"𝄞😀",
             3, mk_next_forward_error(
                 mk_unexpected_low_surrogate(u'\xDE00', same_as<CharT, wchar_t>)
             ) },
        };
        initializer_list<tuple<u32string, size_t, next_char32_error>> invalid_u32_errors = {
            // at offset 0
            { mk_unicode<char32_t>({ 0xD800 }),
             0, mk_next_forward_error(
                 mk_invalid_utf32_code_point(U'\xD800',     same_as<CharT, wchar_t>)
             ) },
            { mk_unicode<char32_t>({ 0xDFFF }),
             0, mk_next_forward_error(
                 mk_invalid_utf32_code_point(U'\xDFFF',     same_as<CharT, wchar_t>)
             ) },
            { mk_unicode<char32_t>({ 0x11'0000 }),
             0, mk_next_forward_error(
                 mk_invalid_utf32_code_point(U'\x110000',   same_as<CharT, wchar_t>)
             ) },
            { mk_unicode<char32_t>({ 0xFFFF'FFFF }),
             0, mk_next_forward_error(
                 mk_invalid_utf32_code_point(U'\xFFFFFFFF', same_as<CharT, wchar_t>)
             ) },

            // mid-string
            { u32string(U"a") + mk_unicode<char32_t>({ 0xD800 }),
             1, mk_next_forward_error(
                 mk_invalid_utf32_code_point(U'\xD800',     same_as<CharT, wchar_t>)
             ) },
            { u32string(U"ab") + mk_unicode<char32_t>({ 0xDFFF }),
             2, mk_next_forward_error(
                 mk_invalid_utf32_code_point(U'\xDFFF',     same_as<CharT, wchar_t>)
             ) },
            { u32string(U"abc") + mk_unicode<char32_t>({ 0x11'0000 }),
             3, mk_next_forward_error(
                 mk_invalid_utf32_code_point(U'\x110000',   same_as<CharT, wchar_t>)
             ) },
            { u32string(U"a") + mk_unicode<char32_t>({ 0xFFFF'FFFF }),
             1, mk_next_forward_error(
                 mk_invalid_utf32_code_point(U'\xFFFFFFFF', same_as<CharT, wchar_t>)
             ) },
        };
        vector<tuple<basic_string<CharT>, size_t, next_char32_error>> rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [unicode_str, size, err] : list_arg)
            {
                rv.push_back(make_tuple(spl_convert<CharT>(unicode_str), size, err)
                );
            }
        };
        if constexpr (same_as<char8_t, CharT>)
        {
            fill_vector_func(invalid_u8_errors);
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            fill_vector_func(invalid_u16_errors);
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            fill_vector_func(invalid_u32_errors);
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                fill_vector_func(invalid_u16_errors);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                fill_vector_func(invalid_u32_errors);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "next_char32_t and next_char32_t_and_increment_iterator are correct "
    "for "
    "invalid char8_t arguments",
    "[next_char32_t,next_char32_t_and_increment_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_u8 = get_invalid_next_char32_t_data<char8_t>();
    run_invalid_next_char32_t_checks(error_results_u8);
}

TEST_CASE(
    "next_char32_t and next_char32_t_and_increment_iterator are correct "
    "for "
    "invalid char16_t arguments",
    "[next_char32_t,next_char32_t_and_increment_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_u16 = get_invalid_next_char32_t_data<char16_t>();
    run_invalid_next_char32_t_checks(error_results_u16);
}

TEST_CASE(
    "next_char32_t and next_char32_t_and_increment_iterator are correct "
    "for "
    "invalid char32_t arguments",
    "[next_char32_t,next_char32_t_and_increment_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_u32 = get_invalid_next_char32_t_data<char32_t>();
    run_invalid_next_char32_t_checks(error_results_u32);
}

TEST_CASE(
    "next_char32_t and next_char32_t_and_increment_iterator are correct "
    "for "
    "invalid wchar_t arguments",
    "[next_char32_t,next_char32_t_and_increment_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_ws = get_invalid_next_char32_t_data<wchar_t>();
    run_invalid_next_char32_t_checks(error_results_ws);
}

namespace unicode_bridge_testing
{
    template <typename CharT>
    inline void
        run_invalid_prev_char32_t_checks(
            const std::vector<std::tuple<
            std::basic_string<CharT>,
            size_t,
            unicode_bridge::prev_char32_error>>&invalid_strs_arg
        )
    {
        using namespace std;
        using namespace unicode_bridge;
        size_t info_idx{ 1 };
        auto   char_printer = [&]<typename T>(const T character_arg)
        {
            return convert_unicode_to_string(basic_string<T>(1, character_arg));
        };
        for (auto&& [str, idx, expected_output] : invalid_strs_arg)
        {
            INFO(info_idx);
            ++info_idx;
            INFO("str = " << convert_unicode_to_string(str));
            auto test_func = [&]<typename U>(const U input_argument)
            {
                auto current_iterator = std::end(input_argument);
                auto end_iterator = std::begin(input_argument);
                current_iterator -= idx;

                auto res = prev_char32(current_iterator, end_iterator);
                if (res.has_value())
                {
                    auto res356 = prev_char32(current_iterator, end_iterator);
                    FAIL(
                        "Unexpected success. Values returned = `"
                        << char_printer(res.value().first) << "', "
                        << res.value().second
                    );
                }
                else
                {
                    equal_prev_char32_error(res.error(), expected_output);
                    auto res55 = prev_char32(current_iterator, end_iterator);
                }

                auto res2 = to_optional(prev_char32(current_iterator, end_iterator));
                if (res2.has_value())
                {
                    FAIL(
                        "Unexpected success. Values returned = `"
                        << char_printer(res.value().first) << "', "
                        << res.value().second
                    );
                }
                else
                {
                    SUCCEED("Returned std::nullopt, as expected");
                }

                try
                {
                    std::ignore = value_or_throw(prev_char32(
                        current_iterator, end_iterator
                    ));
                    FAIL("Unexpected successful call of "
                        "prev_char32_t_with_exception.");
                }
                catch (const unicode_bridge_exception<prev_char32_error>& _exception
                    )
                {
                    equal_prev_char32_error(_exception.error(), expected_output);
                }
                catch (...)
                {
                    string msg = "Unexpected, unknown exception";
                    FAIL(msg);
                }

                auto new_iterator = current_iterator;
                auto res3 = prev_char32_and_decrement_iterator(
                    new_iterator, end_iterator
                );
                if (res3.has_value())
                {
                    FAIL(
                        "Unexpected success. Values returned = `"
                        << char_printer(res.value().first) << "'"
                    );
                }
                else
                {
                    equal_prev_char32_error(res.error(), expected_output);
                    CHECK(std::distance(new_iterator, current_iterator) == 0);
                }

                new_iterator = current_iterator;
                auto res4 = to_optional(prev_char32_and_decrement_iterator(
                    new_iterator, end_iterator
                ));
                if (res4.has_value())
                {
                    FAIL(
                        "Unexpected success. Values returned = `"
                        << char_printer(res.value().first) << "'"
                    );
                }
                else
                {
                    CHECK(std::distance(new_iterator, current_iterator) == 0);
                }
                try
                {
                    std::ignore = value_or_throw(prev_char32_and_decrement_iterator(
                        new_iterator, end_iterator
                    ));
                    FAIL("Unexpected successful call of "
                        "prev_char32_t_with_exception.");
                }
                catch (const unicode_bridge_exception<prev_char32_error>& _exception
                    )
                {
                    equal_prev_char32_error(_exception.error(), expected_output);
                }
                catch (...)
                {
                    string msg = "Unexpected, unknown exception";
                    FAIL(msg);
                }
            };
            run_all_string_types<decltype(test_func), decltype(str), false, false>(
                test_func, str
            );
        }
    }
} // namespace unicode_bridge_testing

namespace unicode_bridge_test_cases
{
    template <typename CharT>
    std::vector<std::tuple<
        std::basic_string<CharT>,
        std::size_t,
        unicode_bridge::prev_char32_error>>
        get_invalid_prev_char32_t_data()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge_testing;
        using namespace unicode_bridge::internal;
        std::array<std::u8string, 4> arr;
        initializer_list<tuple<u8string, size_t, prev_char32_error>>
            invalid_u8_errors = {
                { mk_unicode<char8_t>({ 0x80, 0xA9, 0x80, 0xBF }),
                 0, mk_prev_no_valid_leading_byte_found(
                     { static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0xA9),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0xBF) }
                 ) },
                { u8string(u8"hello world"
                 ) + mk_unicode<char8_t>({ 0x80, 0xA9, 0x80, 0xBF }, u8"hello world"),
                 11, mk_prev_no_valid_leading_byte_found(
                     { static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0xA9),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0xBF) }
                 ) },
                { mk_unicode<char8_t>({ 0x41, 0x80 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0x41),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 1
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0x41, 0x80 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0x41),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 1
                 ) },
                { mk_unicode<char8_t>({ 0x41, 0x80, 0x80 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0x41),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0x41, 0x80, 0x80 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0x41),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ) },
                { mk_unicode<char8_t>({ 0x41, 0x80, 0x80, 0x80 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0x41),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
                 3
                 ) },
                { u8string(u8"hello world"
                 ) + mk_unicode<char8_t>({ 0x41, 0x80, 0x80, 0x80 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0x41),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
                 3
                 ) },
                { mk_unicode<char8_t>({ 0xC3 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xC3),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 0
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0xC3 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xC3),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 0
                 ) },
                { mk_unicode<char8_t>({ 0xC3, 0x80, 0x80 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xC3),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0xC3, 0x80, 0x80 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xC3),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ) },
                { mk_unicode<char8_t>({ 0xC3, 0x80, 0x80, 0x80 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xC3),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
                 3
                 ) },
                { u8string(u8"hello world"
                 ) + mk_unicode<char8_t>({ 0xC3, 0x80, 0x80, 0x80 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xC3),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
                 3
                 ) },
                { mk_unicode<char8_t>({ 0xE0 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 0
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0xE0 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 0
                 ) },
                { mk_unicode<char8_t>({ 0xE0, 0x80 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 1
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0xE0, 0x80 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 1
                 ) },
                { mk_unicode<char8_t>({ 0xE0, 0x80, 0x80, 0x80 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
                 3
                 ) },
                { u8string(u8"hello world"
                 ) + mk_unicode<char8_t>({ 0xE0, 0x80, 0x80, 0x80 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
                 3
                 ) },
                { mk_unicode<char8_t>({ 0xF0 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 0
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0xF0 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 0
                 ) },
                { mk_unicode<char8_t>({ 0xF0, 0x80 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 1
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0xF0, 0x80 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 1
                 ) },
                { mk_unicode<char8_t>({ 0xF0, 0x80, 0x80 }),
                 0, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0xF0, 0x80, 0x80 }, u8"hello world"),
                 11, mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ) },
                { mk_unicode<char8_t>({ 0xFF, 0x80, 0x80 }),
                 0, mk_prev_invalid_utf8_byte(
                     { static_cast<char8_t>(0xFF),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0xFF, 0x80, 0x80 }, u8"hello world"),
                 11, mk_prev_invalid_utf8_byte(
                     { static_cast<char8_t>(0xFF),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ) },
                { mk_unicode<char8_t>({ 0xFF }),
                 0, mk_prev_invalid_utf8_byte(
                     { static_cast<char8_t>(0xFF),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 0
                 ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0xFF }, u8"hello world"),
                 11, mk_prev_invalid_utf8_byte(
                     { static_cast<char8_t>(0xFF),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 0
                 ) },
                { mk_unicode<char8_t>({ 0xED, 0xA0, 0x80 }),
                 0, mk_prev_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xED),
                          static_cast<char8_t>(0xA0),
                          static_cast<char8_t>(0x80),
                          u8'\0' },
                 3, U'\xD800'
                     ) },
                { u8string(u8"hello world")
                     + mk_unicode<char8_t>({ 0xED, 0xA0, 0x80 }, u8"hello world"),
                 11, mk_prev_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xED),
                          static_cast<char8_t>(0xA0),
                          static_cast<char8_t>(0x80),
                          u8'\0' },
                 3, U'\xD800'
                     ) },
                { mk_unicode<char8_t>({ 0x80 }),
                 0, mk_prev_iterator_begin_reached_before_leading_byte(
                         { static_cast<char8_t>(0x80), u8'\0', u8'\0', u8'\0' }, 1
                     ) },
                { mk_unicode<char8_t>({ 0x80 }, u8"hello world"),
                 11, mk_prev_iterator_begin_reached_before_leading_byte(
                         { static_cast<char8_t>(0x80), u8'\0', u8'\0', u8'\0' }, 1
                     ) },
                { mk_unicode<char8_t>({ 0x80, 0xBF }),
                 0, mk_prev_iterator_begin_reached_before_leading_byte(
                         { static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0xBF),
                          u8'\0',
                          u8'\0' },
                 2
                     ) },
                { mk_unicode<char8_t>({ 0x80, 0xBF }, u8"hello world"),
                 11, mk_prev_iterator_begin_reached_before_leading_byte(
                         { static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0xBF),
                          u8'\0',
                          u8'\0' },
                 2
                     ) },
                { mk_unicode<char8_t>({ 0x80, 0xA0, 0xBF }),
                 0, mk_prev_iterator_begin_reached_before_leading_byte(
                         { static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0xA0),
                          static_cast<char8_t>(0xBF),
                          u8'\0' },
                 3
                     ) },
                { mk_unicode<char8_t>({ 0x80, 0xA0, 0xBF }, u8"hello world"),
                 11, mk_prev_iterator_begin_reached_before_leading_byte(
                         { static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0xA0),
                          static_cast<char8_t>(0xBF),
                          u8'\0' },
                 3
                     ) },
        };
        initializer_list<tuple<u16string, size_t, prev_char32_error>> invalid_u16_errors = {
            { mk_unicode<char16_t>({ 0xDC00 }),
             0, mk_prev_low_surrogate_then_start_of_stream(static_cast<char16_t>(0xDC00), same_as<CharT, wchar_t>)
            },
            { mk_unicode<char16_t>({ 0xDC00 }, u"hello world"),
             11, mk_prev_low_surrogate_then_start_of_stream(static_cast<char16_t>(0xDC00), same_as<CharT, wchar_t>)
            },
            { mk_unicode<char16_t>({ 0x0041, 0xDC00 }),
             0, mk_prev_low_surrogate_not_preceded_by_high_surrogate(static_cast<char16_t>(0x0041), static_cast<char16_t>(0xDC00), same_as<CharT, wchar_t>)
            },
            { u16string(u"hello world")
                 + mk_unicode<char16_t>({ 0x0041, 0xDC00 }, u"hello world"),
             11, mk_prev_low_surrogate_not_preceded_by_high_surrogate(static_cast<char16_t>(0x0041), static_cast<char16_t>(0xDC00), same_as<CharT, wchar_t>)
            },
            { mk_unicode<char16_t>({ 0xD800 }),
             0, mk_prev_unexpected_high_surrogate(static_cast<char16_t>(0xD800), same_as<CharT, wchar_t>)
            },
            { u16string(u"hello world")
                 + mk_unicode<char16_t>({ 0xD800 }, u"hello world"),
             11, mk_prev_unexpected_high_surrogate(static_cast<char16_t>(0xD800), same_as<CharT, wchar_t>)
            },
        };
        initializer_list<tuple<u32string, size_t, prev_char32_error>>
            invalid_u32_errors = {
            // at offset 0
            { mk_unicode<char32_t>({ 0xD800 }),
             0, mk_prev_invalid_utf32_code_point(U'\xD800', same_as<CharT, wchar_t>) },
            { mk_unicode<char32_t>({ 0xDFFF }),
             0, mk_prev_invalid_utf32_code_point(U'\xDFFF', same_as<CharT, wchar_t>) },
            { mk_unicode<char32_t>({ 0x11'0000 }),
             0, mk_prev_invalid_utf32_code_point(U'\x110000', same_as<CharT, wchar_t>)
            },
            { mk_unicode<char32_t>({ 0xFFFF'FFFF }),
             0, mk_prev_invalid_utf32_code_point(U'\xFFFFFFFF', same_as<CharT, wchar_t>)
            },

            // mid-string
            { u32string(U"a") + mk_unicode<char32_t>({ 0xD800 }),
             0, mk_prev_invalid_utf32_code_point(U'\xD800', same_as<CharT, wchar_t>) },
            { u32string(U"ab") + mk_unicode<char32_t>({ 0xDFFF }),
             0, mk_prev_invalid_utf32_code_point(U'\xDFFF', same_as<CharT, wchar_t>) },
            { u32string(U"abc") + mk_unicode<char32_t>({ 0x11'0000 }),
             0, mk_prev_invalid_utf32_code_point(U'\x110000', same_as<CharT, wchar_t>)
            },
            { u32string(U"a") + mk_unicode<char32_t>({ 0xFFFF'FFFF }),
             0, mk_prev_invalid_utf32_code_point(U'\xFFFFFFFF', same_as<CharT, wchar_t>)
            },

            // End of string.
            { u32string(U"a") + mk_unicode<char32_t>({ 0xD800 }, U"a"),
             1, mk_prev_invalid_utf32_code_point(U'\xD800', same_as<CharT, wchar_t>) },
            { u32string(U"ab") + mk_unicode<char32_t>({ 0xDFFF }, U"ab"),
             2, mk_prev_invalid_utf32_code_point(U'\xDFFF', same_as<CharT, wchar_t>) },
            { u32string(U"abc") + mk_unicode<char32_t>({ 0x11'0000 }, U"abcd"),
             4, mk_prev_invalid_utf32_code_point(U'\x110000', same_as<CharT, wchar_t>)
            },
            { u32string(U"abcdef")
                 + mk_unicode<char32_t>({ 0xFFFF'FFFF }, U"abcdefghij"),
             10, mk_prev_invalid_utf32_code_point(U'\xFFFFFFFF', same_as<CharT, wchar_t>)
            },
        };
        vector<tuple<basic_string<CharT>, size_t, prev_char32_error>> rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [unicode_str, size, err] : list_arg)
            {
                rv.push_back(make_tuple(spl_convert<CharT>(unicode_str), size, err)
                );
            }
        };
        if constexpr (same_as<char8_t, CharT>)
        {
            fill_vector_func(invalid_u8_errors);
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            fill_vector_func(invalid_u16_errors);
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            fill_vector_func(invalid_u32_errors);
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                fill_vector_func(invalid_u16_errors);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                fill_vector_func(invalid_u32_errors);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "prev_char32_t and prev_char32_t_and_increment_iterator are correct "
    "for "
    "invalid char8_t arguments",
    "[prev_char32_t,prev_char32_t_and_increment_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_u8 = get_invalid_prev_char32_t_data<char8_t>();
    run_invalid_prev_char32_t_checks(error_results_u8);
}

TEST_CASE(
    "prev_char32_t and prev_char32_t_and_increment_iterator are correct "
    "for "
    "invalid char16_t arguments",
    "[prev_char32_t,prev_char32_t_and_increment_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_u16 = get_invalid_prev_char32_t_data<char16_t>();
    run_invalid_prev_char32_t_checks(error_results_u16);
}

TEST_CASE(
    "prev_char32_t and prev_char32_t_and_increment_iterator are correct "
    "for "
    "invalid char32_t arguments",
    "[prev_char32_t,prev_char32_t_and_increment_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_u32 = get_invalid_prev_char32_t_data<char32_t>();
    run_invalid_prev_char32_t_checks(error_results_u32);
}

TEST_CASE(
    "prev_char32_t and prev_char32_t_and_increment_iterator are correct "
    "for "
    "invalid wchar_t arguments",
    "[prev_char32_t,prev_char32_t_and_increment_iterator]"
)
{
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge;
    using namespace unicode_bridge_test_cases;
    auto error_results_ws = get_invalid_prev_char32_t_data<wchar_t>();
    run_invalid_prev_char32_t_checks(error_results_ws);
}

namespace unicode_bridge_testing
{
    /*!
     * @brief Tests that test_unicode_to_formatted_u8string returns the
     * correct output.
     * @tparam CharT The character type of the input parameter.
     * @param list_arg The list of value pairs to test.
     */
    template <typename CharT>
    inline void
        test_to_formatted_unicode_string(
            const std::vector<std::pair<std::basic_string<CharT>, std::u8string>>&
            list_arg
        )
    {
        using namespace unicode_bridge;
        using namespace std;
        for (auto& [str, output_arg] : list_arg)
        {
            INFO(
                "input string = \"" << convert_unicode_to_string(str)
                << "\", expected output = \""
                << convert_unicode_to_string(output_arg) << "\""
            );
            auto test_func = [&]<typename T>(T input_arg)
            {
                auto u16_output
                    = value_or_throw(unicode_conversion<char16_t>(output_arg));
                auto u32_output
                    = value_or_throw(unicode_conversion<char32_t>(output_arg));
                auto ws_output
                    = value_or_throw(unicode_conversion<wchar_t>(output_arg));
                std::u8string result1
                    = to_formatted_unicode_string<char8_t>(input_arg);
                INFO("Actual output " << convert_unicode_to_string(result1));
                REQUIRE(result1 == output_arg);

                auto result2 = to_formatted_unicode_string<char16_t>(input_arg);
                if (result2 != u16_output)
                {
                    std::u8string result4
                        = to_formatted_unicode_string<char8_t>(input_arg);
                }
                REQUIRE(result2 == u16_output);
                auto result3 = to_formatted_unicode_string<char32_t>(input_arg);
                REQUIRE(result3 == u32_output);
                auto result4 = to_formatted_unicode_string<wchar_t>(input_arg);
                REQUIRE(result4 == ws_output);
                auto test_from_formatted = [&]<typename U>(U test_arg)
                {
                    auto result_var
                        = from_formatted_unicode_string<CharT>(test_arg);
                    if (result_var.has_value())
                    {
                        REQUIRE(str == result_var.value());
                    }
                    else
                    {
                        FAIL();
                    }
                };
                test_from_formatted(output_arg);
                test_from_formatted(u16_output);
                test_from_formatted(u32_output);
                test_from_formatted(ws_output);
            };
            run_all_string_types(test_func, str);
        }
    }
} // namespace unicode_bridge_testing

namespace unicode_bridge_test_cases
{
    template <typename CharT>
    std::vector<std::pair<std::basic_string<CharT>, std::u8string>>
        get_to_formatted_unicode_string_data()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge_testing;
        using namespace unicode_bridge::internal;
        initializer_list<pair<u8string, u8string>> input_output_pairs_u8 = {
            { u8"",                                                               u8"" },
            { u8"hello",                                                          u8"hello" },
            { u8"a£→𝄞",                                                           u8"a£→𝄞" },
            { u8"ℝℝℝ",                                                            u8"ℝℝℝ" },
            { u8"aⷽ→",                                                             u8"aⷽ→" },
            { u8"😀",                                                             u8"😀" },
            { u8"a😀b",                                                           u8"a😀b" },
            // single characters
            { mk_unicode<char8_t>({ 0x0 }),                                         u8"\\0" },
            { u8"\a",                                                             u8"\\a" },
            { u8"\b",                                                             u8"\\b" },
            { u8"\t",                                                             u8"\\t" },
            { u8"\n",                                                             u8"\\n" },
            { u8"\v",                                                             u8"\\v" },
            { u8"\f",                                                             u8"\\f" },
            { u8"\r",                                                             u8"\\r" },
            { u8"\"",                                                             u8"\\\"" },
            { u8"\'",                                                             u8"\\'" },
            { u8"\\",                                                             u8"\\\\" },

            // embedded in normal strings
            { u8"a\tb",                                                           u8"a\\tb" },
            { u8"a\nb",                                                           u8"a\\nb" },
            { u8"a\rb",                                                           u8"a\\rb" },
            { u8"a\\b",                                                           u8"a\\\\b" },
            { u8"a\"b",                                                           u8"a\\\"b" },
            { u8"a\'b",                                                           u8"a\\'b" },

            // multiple escape sequences
            { u8"\t\n",                                                           u8"\\t\\n" },
            { u8"\r\n",                                                           u8"\\r\\n" },
            { u8"a\t\nb",                                                         u8"a\\t\\nb" },

            // escape sequences with unicode
            { u8"£\t→",                                                           u8"£\\t→" },
            { u8"😀\n😀",                                                         u8"😀\\n😀" },
            // control characters (< 0x20, excluding escape sequences)
            { u8"\u0001",                                                         u8"\\x01" },
            { u8"\u0002",                                                         u8"\\x02" },
            { u8"\u0010",                                                         u8"\\x10" },
            { u8"\u001F",                                                         u8"\\x1F" },

            // 0x7F-0x9F range
            { u8"\u007F",                                                         u8"\\x7F" },
            { u8"\u0080",                                                         u8"\\u0080" }, // U+0080
            { u8"\u009F",                                                         u8"\\u009F" }, // U+009F

            // special unicode characters
            { u8"\u00A0",                                                         u8"\\u00A0" }, // non-breaking space
            { u8"\u1680",                                                         u8"\\u1680" }, // ogham space mark
            { u8"\u2006",                                                         u8"\\u2006" }, // six-per-em space
            { u8"\u200B",                                                         u8"\\u200B" }, // zero width space
            { u8"\u2028",                                                         u8"\\u2028" }, // line separator
            { u8"\u2029",                                                         u8"\\u2029" }, // paragraph separator
            { u8"\u3000",                                                         u8"\\u3000" }, // ideographic space
            { u8"\uFEFF",                                                         u8"\\uFEFF" }, // byte order mark
            { u8"\uFFFD",                                                         u8"\\uFFFD" }, // replacement character

            // embedded in normal strings
            { u8"a\u00A0b",                                                       u8"a\\u00A0b" }, // non-breaking space
            { u8"a\u2006b",                                                       u8"a\\u2006b" }, // six-per-em space
            { u8"£\uFEFF→",                                                       u8"£\\uFEFF→" },

            // multiple special characters
            { u8"\u00A0\u00A0",                                                   u8"\\u00A0\\u00A0" },
            { u8"\u2006\u200B",                                                   u8"\\u2006\\u200B" },
            // single invalid leading bytes
            { mk_unicode<char8_t>({ 0xFF }),                                        u8"\\xFF" },
            { mk_unicode<char8_t>({ 0xFE }),                                        u8"\\xFE" },
            { mk_unicode<char8_t>({ 0x80 }),                                        u8"\\x80" },
            { mk_unicode<char8_t>({ 0xBF }),                                        u8"\\xBF" },

            // truncated sequences
            { mk_unicode<char8_t>({ 0xC2 }),                                        u8"\\xC2" },
            { mk_unicode<char8_t>({ 0xE2 }),                                        u8"\\xE2" },
            { mk_unicode<char8_t>({ 0xE2, 0x80 }),                                  u8"\\xE2\\x80" },
            { mk_unicode<char8_t>({ 0xF0 }),                                        u8"\\xF0" },
            { mk_unicode<char8_t>({ 0xF0, 0x90 }),                                  u8"\\xF0\\x90" },
            { mk_unicode<char8_t>({ 0xF0, 0x90, 0x80 }),                            u8"\\xF0\\x90\\x80" },

            // invalid continuation bytes
            { mk_unicode<char8_t>({ 0xC2, 0x20 }),                                  u8"\\xC2 " },
            { mk_unicode<char8_t>({ 0xE2, 0x20, 0x80 }),                            u8"\\xE2 \\x80" },
            { mk_unicode<char8_t>({ 0xE2, 0x80, 0x20 }),                            u8"\\xE2\\x80 " },
            { mk_unicode<char8_t>({ 0xF0, 0x20, 0x80, 0x80 }),                      u8"\\xF0 \\x80\\x80" },

            // overlong encodings - keep as hex, do not decode to code
            // point.
            { mk_unicode<char8_t>({ 0xC0, 0x80 }),                                  u8"\\xC0\\x80"
            }, // decodes to U+0000
            { mk_unicode<char8_t>({ 0xC1, 0xBF }),                                  u8"\\xC1\\xBF"
            }, // decodes to U+007F
            { mk_unicode<char8_t>({ 0xE0, 0x9F, 0xBF }),                            u8"\\xE0\\x9F\\xBF"
            }, // decodes to U+07FF

            // surrogates - invalid utf8, so keep as hex.
            { mk_unicode<char8_t>({ 0xED, 0xA0, 0x80 }),                            u8"\\xED\\xA0\\x80" },
            { mk_unicode<char8_t>({ 0xED, 0xBF, 0xBF }),                            u8"\\xED\\xBF\\xBF" },

            // malformed embedded in valid string
            { u8string(u8"a") + mk_unicode<char8_t>({ 0xFF }),                      u8"a\\xFF" },
            { u8string(u8"a") + mk_unicode<char8_t>({ 0xC2 }),                      u8"a\\xC2" },
            { u8string(u8"a") + mk_unicode<char8_t>({ 0xC2, 0x20 }),                u8"a\\xC2 " },
            { u8string(u8"ab") + mk_unicode<char8_t>({ 0xE2, 0x80 }),               u8"ab\\xE2\\x80"
            },
            // normal + escape
            { u8"hello\tworld",                                                   u8"hello\\tworld" },
            { u8"£\n→",                                                           u8"£\\n→" },

            // normal + hex codepoint
            { u8"a" + mk_unicode<char8_t>({ 0xC2, 0xA0 }) + u8"b",                  u8"a\\u00A0b" },
            { u8"→" + mk_unicode<char8_t>({ 0xEF, 0xBB, 0xBF }) + u8"£",            u8"→\\uFEFF£"
            },

            // normal + malformed
            { u8string(u8"hello") + mk_unicode<char8_t>({ 0xFF }),                  u8"hello\\xFF" },
            { u8string(u8"£→") + mk_unicode<char8_t>({ 0xC2 }),                     u8"£→\\xC2" },

            // escape + hex codepoint
            { u8"\t\u00A0",                                                       u8"\\t\\u00A0" },
            { u8"\u00A0\n",                                                       u8"\\u00A0\\n" },

            // escape + malformed
            { u8string(u8"\t") + mk_unicode<char8_t>({ 0xFF }),                     u8"\\t\\xFF" },
            { mk_unicode<char8_t>({ 0xFF }) + u8string(u8"\n"),                     u8"\\xFF\\n" },

            // hex codepoint + malformed
            { u8string(u8"\u00A0") + mk_unicode<char8_t>({ 0xFF }),                 u8"\\u00A0\\xFF" },
            { mk_unicode<char8_t>({ 0xFF, 0xC2, 0xA0 }),                            u8"\\xFF\\u00A0" },

            // all four categories
            { u8string(u8"a\t\u00A0") + mk_unicode<char8_t>({ 0xFF }),
             u8"a\\t\\u00A0\\xFF" },
            { mk_unicode<char8_t>({ 0xC2 }) + u8string(u8"\n£\uFEFF"),
             u8"\\xC2\\n£\\uFEFF" },
            { u8string(u8"hello\n£") + u8"\u00A0"
                 + mk_unicode<char8_t>({ 0xED, 0xA0, 0x80 }) + u8"world",
             u8"hello\\n£\\u00A0\\xED\\xA0\\x80world" },
        };
        initializer_list<pair<u16string, u8string>> input_output_pairs_u16 = {
            { u"", u8"" },
            { u"hello", u8"hello" },
            { u"a£→𝄞", u8"a£→𝄞" },
            { u"ℝℝℝ", u8"ℝℝℝ" },
            { u"aⷽ→", u8"aⷽ→" },
            { u"😀", u8"😀" },
            { u"a😀b", u8"a😀b" },
            // single characters
            { mk_unicode<char16_t>({ 0x0 }), u8"\\0" },
            { u"\a", u8"\\a" },
            { u"\b", u8"\\b" },
            { u"\t", u8"\\t" },
            { u"\n", u8"\\n" },
            { u"\v", u8"\\v" },
            { u"\f", u8"\\f" },
            { u"\r", u8"\\r" },
            { u"\"", u8"\\\"" },
            { u"\'", u8"\\'" },
            { u"\\", u8"\\\\" },

            // embedded in normal strings
            { u"a\tb", u8"a\\tb" },
            { u"a\nb", u8"a\\nb" },
            { u"a\rb", u8"a\\rb" },
            { u"a\\b", u8"a\\\\b" },
            { u"a\"b", u8"a\\\"b" },
            { u"a\'b", u8"a\\'b" },

            // multiple escape sequences
            { u"\t\n", u8"\\t\\n" },
            { u"\r\n", u8"\\r\\n" },
            { u"a\t\nb", u8"a\\t\\nb" },

            // escape sequences with unicode
            { u"£\t→", u8"£\\t→" },
            { u"😀\n😀", u8"😀\\n😀" },
            // control characters (< 0x20, excluding escape sequences)
            { u"\u0001", u8"\\x01" },
            { u"\u0002", u8"\\x02" },
            { u"\u0010", u8"\\x10" },
            { u"\u001F", u8"\\x1F" },

            // 0x7F-0x9F range
            { u"\u007F", u8"\\x7F" },
            { u"\u0080", u8"\\u0080" },
            { u"\u009F", u8"\\u009F" },

            // special unicode characters
            { u"\u00A0", u8"\\u00A0" }, // non-breaking space
            { u"\u1680", u8"\\u1680" }, // ogham space mark
            { u"\u2006", u8"\\u2006" }, // six-per-em space
            { u"\u200B", u8"\\u200B" }, // zero width space
            { u"\u2028", u8"\\u2028" }, // line separator
            { u"\u2029", u8"\\u2029" }, // paragraph separator
            { u"\u3000", u8"\\u3000" }, // ideographic space
            { u"\uFEFF", u8"\\uFEFF" }, // byte order mark
            { u"\uFFFD", u8"\\uFFFD" }, // replacement character

            // embedded in normal strings
            { u"a\u00A0b", u8"a\\u00A0b" }, // non-breaking space
            { u"a\u2006b", u8"a\\u2006b" }, // six-per-em space
            { u"£\uFEFF→", u8"£\\uFEFF→" },

            // multiple special characters
            { u"\u00A0\u00A0", u8"\\u00A0\\u00A0" },
            { u"\u2006\u200B", u8"\\u2006\\u200B" },
            // lone high surrogate at offset 0
            { mk_unicode<char16_t>({ 0xD800 }), u8"\\uD800" },
            { mk_unicode<char16_t>({ 0xDBFF }), u8"\\uDBFF" },

            // lone high surrogate - end of stream
            { u16string(u"a") + mk_unicode<char16_t>({ 0xD800 }), u8"a\\uD800" },
            { u16string(u"ab") + mk_unicode<char16_t>({ 0xDBFF }), u8"ab\\uDBFF" },

            // high surrogate followed by high surrogate
            { mk_unicode<char16_t>({ 0xD800, 0xD801 }), u8"\\uD800\\uD801" },
            { mk_unicode<char16_t>({ 0xDBFF, 0xD800 }), u8"\\uDBFF\\uD800" },

            // high surrogate followed by non-surrogate
            { mk_unicode<char16_t>({ 0xD800, 0x0041 }), u8"\\uD800A" },
            { mk_unicode<char16_t>({ 0xDBFF }, u"中"), u8"\\uDBFF中" },

            // lone low surrogate at offset 0
            { mk_unicode<char16_t>({ 0xDC00 }), u8"\\uDC00" },
            { mk_unicode<char16_t>({ 0xDFFF }), u8"\\uDFFF" },
            { mk_unicode<char16_t>({ 0xDC00, 0xDC01 }), u8"\\uDC00\\uDC01" },

            // lone low surrogate mid-string
            { u16string(u"a") + mk_unicode<char16_t>({ 0xDC00 }), u8"a\\uDC00" },
            { u16string(u"ab") + mk_unicode<char16_t>({ 0xDFFF }), u8"ab\\uDFFF" },
            { u16string(u"abc") + mk_unicode<char16_t>({ 0xDC00 }), u8"abc\\uDC00" },

            // malformed embedded with valid content after
            { mk_unicode<char16_t>({ 0xD800 }) + u16string(u"hello"), u8"\\uD800hello"
            },
            { mk_unicode<char16_t>({ 0xDC00 }) + u16string(u"hello"), u8"\\uDC00hello"
            },
            // normal + escape
            { u"hello\tworld", u8"hello\\tworld" },
            { u"£\n→", u8"£\\n→" },

            // normal + hex codepoint
            { u"a\u00A0b", u8"a\\u00A0b" },
            { u"→\uFEFF£", u8"→\\uFEFF£" },

            // normal + malformed
            { u16string(u"hello") + mk_unicode<char16_t>({ 0xD800 }), u8"hello\\uD800"
            },
            { u16string(u"£→") + mk_unicode<char16_t>({ 0xDC00 }), u8"£→\\uDC00" },

            // escape + hex codepoint
            { u"\t\u00A0", u8"\\t\\u00A0" },
            { u"\u00A0\n", u8"\\u00A0\\n" },

            // escape + malformed
            { u16string(u"\t") + mk_unicode<char16_t>({ 0xD800 }), u8"\\t\\uD800" },
            { mk_unicode<char16_t>({ 0xDC00 }) + u16string(u"\n"), u8"\\uDC00\\n" },

            // hex codepoint + malformed
            { u16string(u"\u00A0") + mk_unicode<char16_t>({ 0xD800 }),
             u8"\\u00A0\\uD800" },
            { mk_unicode<char16_t>({ 0xDC00 }) + u16string(u"\u00A0"),
             u8"\\uDC00\\u00A0" },

            // all four categories
            { u16string(u"a\t") + u"\u00A0" + mk_unicode<char16_t>({ 0xD800 }),
             u8"a\\t\\u00A0\\uD800" },
            { mk_unicode<char16_t>({ 0xDC00 }) + u16string(u"\n£\uFEFF"),
             u8"\\uDC00\\n£\\uFEFF" },
            { u16string(u"hello\n£") + u"\u00A0"
                 + mk_unicode<char16_t>({ 0xD800, 0xD801 }) + u"world",
             u8"hello\\n£\\u00A0\\uD800\\uD801world" },
        };
        initializer_list<pair<u32string, u8string>> input_output_pairs_u32 = {
            { U"",                                                            u8"" },
            { U"hello",                                                       u8"hello" },
            { U"a£→𝄞",                                                        u8"a£→𝄞" },
            { U"ℝℝℝ",                                                         u8"ℝℝℝ" },
            { U"aⷽ→",                                                          u8"aⷽ→" },
            { U"😀",                                                          u8"😀" },
            { U"a😀b",                                                        u8"a😀b" },
            // single characters
            { mk_unicode<char32_t>({ 0x0 }),                                    u8"\\0" },
            { U"\a",                                                          u8"\\a" },
            { U"\b",                                                          u8"\\b" },
            { U"\t",                                                          u8"\\t" },
            { U"\n",                                                          u8"\\n" },
            { U"\v",                                                          u8"\\v" },
            { U"\f",                                                          u8"\\f" },
            { U"\r",                                                          u8"\\r" },
            { U"\"",                                                          u8"\\\"" },
            { U"\'",                                                          u8"\\'" },
            { U"\\",                                                          u8"\\\\" },

            // embedded in normal strings
            { U"a\tb",                                                        u8"a\\tb" },
            { U"a\nb",                                                        u8"a\\nb" },
            { U"a\rb",                                                        u8"a\\rb" },
            { U"a\\b",                                                        u8"a\\\\b" },
            { U"a\"b",                                                        u8"a\\\"b" },
            { U"a\'b",                                                        u8"a\\'b" },

            // multiple escape sequences
            { U"\t\n",                                                        u8"\\t\\n" },
            { U"\r\n",                                                        u8"\\r\\n" },
            { U"a\t\nb",                                                      u8"a\\t\\nb" },

            // escape sequences with unicode
            { U"£\t→",                                                        u8"£\\t→" },
            { U"😀\n😀",                                                      u8"😀\\n😀" },
            // control characters (< 0x20, excluding escape sequences)
            { U"\u0001",                                                      u8"\\x01" },
            { U"\u0002",                                                      u8"\\x02" },
            { U"\u0010",                                                      u8"\\x10" },
            { U"\u001F",                                                      u8"\\x1F" },

            // 0x7F-0x9F range
            { U"\u007F",                                                      u8"\\x7F" },
            { U"\u0080",                                                      u8"\\u0080" },
            { U"\u009F",                                                      u8"\\u009F" },

            // special unicode characters
            { U"\u00A0",                                                      u8"\\u00A0" }, // non-breaking space
            { U"\u1680",                                                      u8"\\u1680" }, // ogham space mark
            { U"\u2006",                                                      u8"\\u2006" }, // six-per-em space
            { U"\u200B",                                                      u8"\\u200B" }, // zero width space
            { U"\u2028",                                                      u8"\\u2028" }, // line separator
            { U"\u2029",                                                      u8"\\u2029" }, // paragraph separator
            { U"\u3000",                                                      u8"\\u3000" }, // ideographic space
            { U"\uFEFF",                                                      u8"\\uFEFF" }, // byte order mark
            { U"\uFFFD",                                                      u8"\\uFFFD" }, // replacement character

            // embedded in normal strings
            { U"a\u00A0b",                                                    u8"a\\u00A0b" }, // non-breaking space
            { U"a\u2006b",                                                    u8"a\\u2006b" }, // six-per-em space
            { U"£\uFEFF→",                                                    u8"£\\uFEFF→" },

            // multiple special characters
            { U"\u00A0\u00A0",                                                u8"\\u00A0\\u00A0" },
            { U"\u2006\u200B",                                                u8"\\u2006\\u200B" },
            // surrogates - use \uNNNN
            { mk_unicode<char32_t>({ 0xD800 }),                                 u8"\\uD800" },
            { mk_unicode<char32_t>({ 0xDBFF }),                                 u8"\\uDBFF" },
            { mk_unicode<char32_t>({ 0xDC00 }),                                 u8"\\uDC00" },
            { mk_unicode<char32_t>({ 0xDFFF }),                                 u8"\\uDFFF" },

            // surrogates mid-string
            { u32string(U"a") + mk_unicode<char32_t>({ 0xD800 }),               u8"a\\uD800" },
            { u32string(U"ab") + mk_unicode<char32_t>({ 0xDC00 }),              u8"ab\\uDC00" },
            { u32string(U"abc") + mk_unicode<char32_t>({ 0xDFFF }),             u8"abc\\uDFFF" },
            { mk_unicode<char32_t>({ 0xD800 }) + u32string(U"hello"),           u8"\\uD800hello"
            },
            { mk_unicode<char32_t>({ 0xDC00 }) + u32string(U"hello"),           u8"\\uDC00hello"
            },

            // consecutive surrogates
            { mk_unicode<char32_t>({ 0xD800, 0xDC00 }),                         u8"\\uD800\\uDC00" },
            { mk_unicode<char32_t>({ 0xDBFF, 0xDFFF }),                         u8"\\uDBFF\\uDFFF" },

            // out of range - use \UNNNNNNNN
            { mk_unicode<char32_t>({ 0x11'0000 }),                              u8"\\U00110000" },
            { mk_unicode<char32_t>({ 0x20'0000 }),                              u8"\\U00200000" },
            { mk_unicode<char32_t>({ 0xFFFF'FFFF }),                            u8"\\UFFFFFFFF" },

            // out of range mid-string
            { u32string(U"a") + mk_unicode<char32_t>({ 0x11'0000 }),            u8"a\\U00110000" },
            { u32string(U"ab") + mk_unicode<char32_t>({ 0xFFFF'FFFF }),
             u8"ab\\UFFFFFFFF" },
            { mk_unicode<char32_t>({ 0x11'0000 }) + u32string(U"hello"),
             u8"\\U00110000hello" },

            // consecutive out of range
            { mk_unicode<char32_t>({ 0x11'0000, 0x20'0000 }),
             u8"\\U00110000\\U00200000" },
            // normal + escape
            { U"hello\tworld",                                                u8"hello\\tworld" },
            { U"£\n→",                                                        u8"£\\n→" },

            // normal + hex codepoint
            { U"a\u00A0b",                                                    u8"a\\u00A0b" },
            { U"→\uFEFF£",                                                    u8"→\\uFEFF£" },

            // normal + surrogate
            { u32string(U"hello") + mk_unicode<char32_t>({ 0xD800 }),           u8"hello\\uD800"
            },
            { u32string(U"£→") + mk_unicode<char32_t>({ 0xDC00 }),              u8"£→\\uDC00" },

            // normal + out of range
            { u32string(U"hello") + mk_unicode<char32_t>({ 0x11'0000 }),
             u8"hello\\U00110000" },
            { u32string(U"£→") + mk_unicode<char32_t>({ 0xFFFF'FFFF }),
             u8"£→\\UFFFFFFFF" },

            // escape + hex codepoint
            { U"\t\u00A0",                                                    u8"\\t\\u00A0" },
            { U"\u00A0\n",                                                    u8"\\u00A0\\n" },

            // escape + surrogate
            { u32string(U"\t") + mk_unicode<char32_t>({ 0xD800 }),              u8"\\t\\uD800" },
            { mk_unicode<char32_t>({ 0xDC00 }) + u32string(U"\n"),              u8"\\uDC00\\n" },

            // escape + out of range
            { u32string(U"\t") + mk_unicode<char32_t>({ 0x11'0000 }),
             u8"\\t\\U00110000" },
            { mk_unicode<char32_t>({ 0x11'0000 }) + u32string(U"\n"),
             u8"\\U00110000\\n" },

            // hex codepoint + surrogate
            { u32string(U"\u00A0") + mk_unicode<char32_t>({ 0xD800 }),
             u8"\\u00A0\\uD800" },
            { mk_unicode<char32_t>({ 0xDC00 }) + u32string(U"\u00A0"),
             u8"\\uDC00\\u00A0" },

            // hex codepoint + out of range
            { u32string(U"\u00A0") + mk_unicode<char32_t>({ 0x11'0000 }),
             u8"\\u00A0\\U00110000" },
            { mk_unicode<char32_t>({ 0x11'0000 }) + u32string(U"\u00A0"),
             u8"\\U00110000\\u00A0" },

            // all categories
            { u32string(U"a\t") + U"\u00A0" + mk_unicode<char32_t>({ 0xD800 }),
             u8"a\\t\\u00A0\\uD800" },
            { mk_unicode<char32_t>({ 0xDC00 }) + u32string(U"\n£\uFEFF"),
             u8"\\uDC00\\n£\\uFEFF" },
            { u32string(U"hello\n£") + U"\u00A0" + mk_unicode<char32_t>({ 0xD800 })
                 + U"world",
             u8"hello\\n£\\u00A0\\uD800world" },
            { u32string(U"a\t") + U"\u00A0" + mk_unicode<char32_t>({ 0xD800 })
                 + mk_unicode<char32_t>({ 0x11'0000 }) + U"b",
             u8"a\\t\\u00A0\\uD800\\U00110000b" },
        };
        initializer_list<pair<string, u8string>> input_output_pairs_ascii = {
            { "",                                                    u8"" },
            { "hello",                                               u8"hello" },
            { "abc",                                                 u8"abc" },
            { "Hello World",                                         u8"Hello World" },
            { "0123456789",                                          u8"0123456789" },
            { "!@#$%^&*()",                                          u8"!@#$%^&*()" },
            // single characters
            { make_str({ 0x0 }),                                       u8"\\0" },
            { "\a",                                                  u8"\\a" },
            { "\b",                                                  u8"\\b" },
            { "\t",                                                  u8"\\t" },
            { "\n",                                                  u8"\\n" },
            { "\v",                                                  u8"\\v" },
            { "\f",                                                  u8"\\f" },
            { "\r",                                                  u8"\\r" },
            { "\"",                                                  u8"\\\"" },
            { "\'",                                                  u8"\\'" },
            { "\\",                                                  u8"\\\\" },

            // embedded in normal strings
            { "a\tb",                                                u8"a\\tb" },
            { "a\nb",                                                u8"a\\nb" },
            { "a\rb",                                                u8"a\\rb" },
            { "a\\b",                                                u8"a\\\\b" },
            { "a\"b",                                                u8"a\\\"b" },
            { "a\'b",                                                u8"a\\'b" },

            // multiple escape sequences
            { "\t\n",                                                u8"\\t\\n" },
            { "\r\n",                                                u8"\\r\\n" },
            { "a\t\nb",                                              u8"a\\t\\nb" },

            // escape sequences with normal ascii
            { "hello\tworld",                                        u8"hello\\tworld" },
            { "line1\nline2",                                        u8"line1\\nline2" },
            // control characters (< 0x20, excluding escape sequences)
            { "\x01",                                                u8"\\x01" },
            { "\x02",                                                u8"\\x02" },
            { "\x10",                                                u8"\\x10" },
            { "\x1F",                                                u8"\\x1F" },

            // 0x7F
            { "\x7F",                                                u8"\\x7F" },

            // embedded in normal strings
            { "a\x01"
             "b",                                          u8"a\\x01b" },
            { "a\x1F"
             "b",                                          u8"a\\x1Fb" },
            { "a\x7F"
             "b",                                          u8"a\\x7Fb" },

            // multiple control characters
            { "\x01\x02",                                            u8"\\x01\\x02" },
            { "\x1F\x7F",                                            u8"\\x1F\\x7F" },
            // single invalid bytes
            { make_str({ '\x80' }),                                    u8"\\x80" },
            { make_str({ '\xFF' }),                                    u8"\\xFF" },
            { make_str({ '\xFE' }),                                    u8"\\xFE" },
            { make_str({ '\xA0' }),                                    u8"\\xA0" },

            // invalid bytes mid-string
            { string("a") + make_str({ '\x80' }),                      u8"a\\x80" },
            { string("ab") + make_str({ '\xFF' }),                     u8"ab\\xFF" },
            { string("abc") + make_str({ '\x80' }),                    u8"abc\\x80" },
            { make_str({ '\x80' }) + string("hello"),                  u8"\\x80hello" },
            { make_str({ '\xFF' }) + string("hello"),                  u8"\\xFFhello" },

            // consecutive invalid bytes
            { make_str({ '\x80', '\xFF' }),                            u8"\\x80\\xFF" },
            { make_str({ '\xFe', '\xFF' }),                            u8"\\xFE\\xFF" },

            // invalid bytes surrounding valid string
            { make_str({ '\x80' }) + string("a") + make_str({ '\xFF' }), u8"\\x80a\\xFF"
            },
            // normal + escape
            { "hello\tworld",                                        u8"hello\\tworld" },
            { "line1\nline2",                                        u8"line1\\nline2" },

            // normal + control character
            { "a\x01"
             "b",                                          u8"a\\x01b" },
            { "a\x7F"
             "b",                                          u8"a\\x7Fb" },

            // normal + invalid byte
            { string("hello") + make_str({ '\xFF' }),                  u8"hello\\xFF" },
            { string("abc") + make_str({ '\x80' }),                    u8"abc\\x80" },

            // escape + control character
            { "\t\x01",                                              u8"\\t\\x01" },
            { "\x01\n",                                              u8"\\x01\\n" },

            // escape + invalid byte
            { string("\t") + make_str({ '\xFF' }),                     u8"\\t\\xFF" },
            { make_str({ '\x80' }) + string("\n"),                     u8"\\x80\\n" },

            // control character + invalid byte
            { string("\x01") + make_str({ '\xFF' }),                   u8"\\x01\\xFF" },
            { make_str({ '\xFF' }) + string("\x01"),                   u8"\\xFF\\x01" },

            // all four categories
            { string("a\t\x01") + make_str({ '\xFF' }),                u8"a\\t\\x01\\xFF" },
            { make_str({ '\x80' }) + string("\nhello\x01"),            u8"\\x80\\nhello\\x01" },
            { string("hello\t") + string("\x01") + make_str({ '\x80' })
                 + string("world"),
             u8"hello\\t\\x01\\x80world" },
        };
        vector<pair<basic_string<CharT>, u8string>> rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [unicode_str, u8str] : list_arg)
            {
                rv.push_back(make_pair(spl_convert<CharT>(unicode_str), u8str));
            }
        };
        if constexpr (same_as<char, CharT>)
        {
            fill_vector_func(input_output_pairs_ascii);
        }
        else if constexpr (same_as<char8_t, CharT>)
        {
            fill_vector_func(input_output_pairs_u8);
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            fill_vector_func(input_output_pairs_u16);
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            fill_vector_func(input_output_pairs_u32);
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                fill_vector_func(input_output_pairs_u16);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                fill_vector_func(input_output_pairs_u32);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "to_formatted_unicode_string correct for std::string arguments",
    "[to_formatted_unicode_string]"
)
{
    using namespace unicode_bridge;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    auto input_output_pairs = get_to_formatted_unicode_string_data<char>();
    test_to_formatted_unicode_string(input_output_pairs);
}

TEST_CASE(
    "to_formatted_unicode_string correct for u8string arguments",
    "[to_formatted_unicode_string]"
)
{
    using namespace unicode_bridge;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    auto input_output_pairs = get_to_formatted_unicode_string_data<char8_t>();
    test_to_formatted_unicode_string(input_output_pairs);
}

TEST_CASE(
    "to_formatted_unicode_string correct for u16string arguments",
    "[to_formatted_unicode_string]"
)
{
    using namespace unicode_bridge;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    auto input_output_pairs = get_to_formatted_unicode_string_data<char16_t>();
    test_to_formatted_unicode_string(input_output_pairs);
}

TEST_CASE(
    "to_formatted_unicode_string correct for u32string arguments",
    "[to_formatted_unicode_string]"
)
{
    using namespace unicode_bridge;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    auto input_output_pairs = get_to_formatted_unicode_string_data<char32_t>();
    test_to_formatted_unicode_string(input_output_pairs);
}

TEST_CASE(
    "to_formatted_unicode_string correct for wchar_t arguments",
    "[to_formatted_unicode_string]"
)
{
    using namespace unicode_bridge;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    auto input_output_pairs = get_to_formatted_unicode_string_data<wchar_t>();
    test_to_formatted_unicode_string(input_output_pairs);
}

namespace unicode_bridge_testing
{
    template <typename OutputChar, typename InputChar>
    inline void
        test_from_formatted_errors(
            const std::vector<std::tuple<
            std::basic_string<InputChar>,
            unicode_bridge::from_formatted_string_error,
            std::u8string,
            bool,
            bool,
            bool,
            bool>>&input_output_pairs_arg
        )
    {
        using namespace std;
        for (auto&& input_output_tuple : input_output_pairs_arg)
        {
            auto&& [input_str, error_obj, error_str, is_ascii, is_char8, is_char16, is_char32]
                = input_output_tuple;
            auto test_func = [&]<typename T>(T str_like_object)
            {
                INFO("CharT = " << (typeid(InputChar).name()));
                INFO("CharU = " << (typeid(OutputChar).name()));
                INFO(
                    "input_str = " << (unicode_bridge::unchecked_ascii_cast<char>(
                        unicode_bridge::to_formatted_unicode_string<char8_t>(
                            input_str
                        )
                    ))
                );
                auto res
                    = unicode_bridge::from_formatted_unicode_string<OutputChar>(
                        str_like_object
                    );
                if (res.has_value())
                {
                    FAIL(
                        "from_formatted_unicode_string returned output, should fail"
                    );
                }
                else
                {
                    auto& res_error = res.error();
                    CHECK(error_obj.error_code == res_error.error_code);
                    if (error_obj.error_code != res_error.error_code)
                    {
                        auto res2 = unicode_bridge::from_formatted_unicode_string<
                            OutputChar>(str_like_object);
                    }
                    equal_forward_unicode_error(
                        error_obj.detail,
                        res_error.detail
                    );
                    CHECK(
                        error_obj.numeric_values[0]
                        == res_error.numeric_values[0]
                    );
                    CHECK(
                        error_obj.numeric_values[1]
                        == res_error.numeric_values[1]
                    );
                    CHECK(
                        error_obj.numeric_values[2]
                        == res_error.numeric_values[2]
                    );
                    // Required to be done as string_view not compatible with catch2
                    // by default. CHECK(error_obj.text == res_error.text);
                    string lhs = unicode_bridge::unchecked_ascii_cast<char>(error_str);
                    string rhs = unicode_bridge::unchecked_ascii_cast<char>(
                        res_error.message(str_like_object)
                    );
                    INFO(lhs);
                    INFO(rhs);
                    CHECK(lhs == rhs);
                    CHECK(error_obj.char32 == res_error.char32);
                    CHECK(error_str == res_error.message(str_like_object));
                }
            };

            // is_ascii, is_char8, is_char16, is_char32
            if (is_ascii && same_as<OutputChar, char>)
            {
                run_all_string_types(
                    [&]<typename T2>(T2 str_input_arg)
                {
                    test_func(str_input_arg);
                },
                    input_str
                );
            }
            if (is_char8 && same_as<OutputChar, char8_t>)
            {
                run_all_string_types(
                    [&]<typename T2>(T2 str_input_arg)
                {
                    test_func(str_input_arg);
                },
                    input_str
                );
            }
            if ((is_char16 && same_as<OutputChar, char16_t>)
                || (is_char16
                    && same_as<OutputChar, wchar_t> && sizeof(wchar_t) == 2))
            {
                run_all_string_types(
                    [&]<typename T2>(T2 str_input_arg)
                {
                    test_func(str_input_arg);
                },
                    input_str
                );
                run_all_string_types(
                    [&]<typename T2>(T2 str_input_arg)
                {
                    test_func(str_input_arg);
                },
                    input_str
                );
            }
            if ((is_char32 && same_as<OutputChar, char32_t>)
                || (is_char32
                    && same_as<OutputChar, wchar_t> && sizeof(wchar_t) == 4))
            {
                run_all_string_types(
                    [&]<typename T2>(T2 str_input_arg)
                {
                    test_func(str_input_arg);
                },
                    input_str
                );
            }
            // run_all_string_types<decltype(test_func), decltype(input_str)>(
            //     test_func, input_str
            // );
        }
    }
} // namespace unicode_bridge_testing

namespace unicode_bridge_test_cases
{
    template <typename InputChar, typename OutputChar>
    std::vector<std::tuple<
        std::basic_string<InputChar>,
        unicode_bridge::from_formatted_string_error,
        std::u8string,
        bool,
        bool,
        bool,
        bool>>
        get_invalid_from_formatted_unicode_string_data()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge_testing;
        using namespace unicode_bridge::internal;
        constexpr bool is_wchar = same_as<wchar_t, InputChar>;
        auto           input_type = to_enum<InputChar>();
        auto           output_type = to_enum<OutputChar>();
        initializer_list<tuple<
            u8string,
            from_formatted_string_error,
            u8string,
            bool,
            bool,
            bool,
            bool>>
            input_output_pairs_u8 = {
                { u8"hello" + mk_unicode<char8_t>({ 0xFF }),
                 mk_fmt_invalid_unicode_char(
                     5, mk_invalid_leading_byte(0xFF), output_type
                 ), u8"The 6th code unit (0xFF) in the UTF-8 input (\"hello\\xFF\") "
                 u8"passed to the function was found to be an invalid leading "
                 u8"byte. A valid leading "
                 u8"byte must "
                 u8"be inclusively within one of the following ranges: 0x00 to "
                 u8"0x7F "
                 u8"(single-byte sequence), 0xC0 to 0xDF (two-byte sequence), "
                 u8"0xE0 "
                 u8"to 0xEF (three-byte sequence), or 0xF0 to 0xF7 (four-byte "
                 u8"sequence). As 0xFF falls outside all of these ranges, it "
                 u8"cannot "
                 u8"begin a sequence representing a valid Unicode scalar "
                 u8"value, and the function was terminated.", true,
                 true, true,
                 true },
                { u8"hello☺",
                 mk_fmt_ascii_out_of_range(
                     5, U'☺', input_type
                 ), u8"The 6th to 8th code units ([0xE2, 0x98, 0xBA]) in the UTF-8 "
                 u8"input (\"hello☺\") passed "
                 u8"to the function encode the Unicode scalar "
                 u8"value "
                 u8"U+263A ('☺'). However, the output type can only encode valid "
                 u8"ASCII values — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. As "
                 u8"U+263A falls outside this range, it cannot be encoded "
                 u8"as ASCII, and the function was terminated.", true,
                 false, false,
                 false },
                { u8"hello\\" + mk_unicode<char8_t>({ 0xFF }),
                 mk_fmt_escape_char_then_unable_to_extract_unicode(
                         5, mk_invalid_leading_byte(0xFF), output_type
                     ), u8"The 6th code unit is a backslash, which begins an escape "
                 u8"sequence. However, the character immediately following it "
                 u8"could not be decoded. The 7th code unit (0xFF) in the UTF-8 "
                 u8"input "
                 u8"(\"hello\\\\\\xFF\") "
                 u8"passed to the function was found to be an invalid leading "
                 u8"byte. A valid leading "
                 u8"byte must "
                 u8"be inclusively within one of the following ranges: 0x00 to "
                 u8"0x7F "
                 u8"(single-byte sequence), 0xC0 to 0xDF (two-byte sequence), "
                 u8"0xE0 "
                 u8"to 0xEF (three-byte sequence), or 0xF0 to 0xF7 (four-byte "
                 u8"sequence). As 0xFF falls outside all of these ranges, it "
                 u8"cannot "
                 u8"begin a sequence representing a valid Unicode scalar "
                 u8"value, and the function was terminated.", true,
                 true, true,
                 true },
                { u8"hello\\",
                 mk_fmt_escape_char_then_end_of_input(
                     5, input_type, output_type
                 ), u8"The 6th code unit (0x5C) in the UTF-8 input (\"hello\\\\\") "
                 u8"passed to the function is a backslash, indicating the start of "
                 u8"an escape sequence. However, the input ended before the escape "
                 u8"sequence could be completed. When the output type is ASCII, "
                 u8"the "
                 u8"recognised escape sequences are '\\0', '\\a', '\\b', '\\t', "
                 u8"'\\n', '\\v', '\\f', '\\r', '\\\"', '\\'', '\\\\' and '\\x\' "
                 u8"(the "
                 u8"last of which must be followed by exactly two hexadecimal "
                 u8"digits). As the escape sequence is incomplete, it cannot be "
                 u8"decoded, and the function was terminated.", true,
                 false, false,
                 false },
                { u8"hello\\",
                 mk_fmt_escape_char_then_end_of_input(
                     5, input_type, output_type
                 ), u8"The 6th code unit (0x5C) in the UTF-8 input (\"hello\\\\\") "
                 u8"passed to the function is a backslash, indicating the start of "
                 u8"an escape sequence. However, the input ended before the escape "
                 u8"sequence could be completed. When the output type is a Unicode "
                 u8"type, the "
                 u8"recognised escape sequences are '\\0', '\\a', '\\b', '\\t', "
                 u8"'\\n', '\\v', '\\f', '\\r', '\\\"', '\\'', '\\\\', '\\x', "
                 u8"'\\u' and '\\U' (the "
                 u8"last three of which must be followed by exactly two, four and "
                 u8"eight hexadecimal "
                 u8"digits, respectively). As the escape sequence is incomplete, "
                 u8"it cannot be "
                 u8"decoded, and the function was terminated.", false,
                 true, true,
                 true },
                { u8"hello\\u",
                 mk_fmt_unrecognised_escape_char(
                     5, U'u', input_type, output_type
                 ), u8"The 6th and 7th code units ([0x5C, 0x75]) in the UTF-8 input "
                 u8"(\"hello\\\\u\") passed to the function form an escape "
                 u8"sequence: "
                 u8"a backslash followed by U+0075 ('u'). However, this escape "
                 u8"sequence is only recognised when the output type is a Unicode "
                 u8"type. When the output type is ASCII, the recognised escape "
                 u8"sequences are '\\0', '\\a', '\\b', '\\t', '\\n', '\\v', '\\f', "
                 u8"'\\r', '\\\"', '\\'', '\\\\' and '\\x' (the last of which must "
                 u8"be followed by exactly two hexadecimal digits). As this escape "
                 u8"sequence is not recognised for this output type, it cannot be "
                 u8"decoded, and the function was terminated.", true,
                 false, false,
                 false },
                { u8"hello\\;",
                 mk_fmt_unrecognised_escape_char(
                     5, U';', input_type, output_type
                 ), u8"The 6th and 7th code units ([0x5C, 0x3B]) in the UTF-8 input "
                 "(\"hello\\\\;\") passed to the function form an escape sequence: "
                 "a backslash followed by U+003B (';'). However, this is not a "
                 "recognised escape sequence. When the output type is a Unicode "
                 "type, the recognised escape sequences are '\\0', '\\a', '\\b', "
                 "'\\t', '\\n', '\\v', '\\f', '\\r', '\\\"', '\\'', '\\\\', '\\x', "
                 "'\\u' and '\\U' (the last three of which must be followed by "
                 "exactly two, four and eight hexadecimal digits, respectively). "
                 "As this escape sequence is not recognised for this output type, "
                 "it cannot be decoded, and the function was terminated.", false,
                 true, true,
                 true },
                { u8"hello\\;",
                 mk_fmt_unrecognised_escape_char(
                     5, U';', input_type, output_type
                 ), u8"The 6th and 7th code units ([0x5C, 0x3B]) in the UTF-8 input "
                 "(\"hello\\\\;\") passed to the function form an escape sequence: "
                 "a backslash followed by U+003B (';'). However, this is not a "
                 "recognised escape sequence. When the output type is ASCII, the "
                 "recognised escape sequences are '\\0', '\\a', '\\b', "
                 "'\\t', '\\n', '\\v', '\\f', '\\r', '\\\"', '\\'', '\\\\' and "
                 "'\\x' (the last of which must be followed by "
                 "exactly two hexadecimal digits). "
                 "As this escape sequence is not recognised for this output type, "
                 "it cannot be decoded, and the function was terminated.", true,
                 false, false,
                 false },
                { u8"hello\\xF" + mk_unicode<char8_t>({ 0xFF }),
                 mk_fmt_reading_hex_unable_to_extract_unicode(
                         5, mk_invalid_leading_byte(0xFF), "F", 1, 2, output_type
                     ), u8"The escape sequence '\\x' beginning at the 6th code unit must "
                 u8"be followed by exactly two hexadecimal digits. However, after "
                 u8"one hexadecimal digit (\"F\") was read, the next character "
                 u8"could "
                 u8"not be decoded. The 9th code unit (0xFF) in the UTF-8 input "
                 u8"(\"hello\\\\xF\\xFF\") "
                 u8"passed to the function was found to be an invalid leading "
                 u8"byte. A valid leading "
                 u8"byte must "
                 u8"be inclusively within one of the following ranges: 0x00 to "
                 u8"0x7F "
                 u8"(single-byte sequence), 0xC0 to 0xDF (two-byte sequence), "
                 u8"0xE0 "
                 u8"to 0xEF (three-byte sequence), or 0xF0 to 0xF7 (four-byte "
                 u8"sequence). As 0xFF falls outside all of these ranges, it "
                 u8"cannot "
                 u8"begin a sequence representing a valid Unicode scalar "
                 u8"value, and the function was terminated.", true,
                 true, true,
                 true },
                { u8"hello\\x",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 0, 2, "", input_type, output_type
                     ), u8"The 6th and 7th code units ([0x5C, 0x78]) in the UTF-8 "
                 u8"input (\"hello\\\\x\") passed to the function form the start "
                 u8"of "
                 u8"the escape sequence '\\x', which must be followed by exactly "
                 u8"two hexadecimal digits. However, the input ended before any "
                 u8"hexadecimal digits were read. As the escape sequence is "
                 u8"incomplete, it cannot be decoded, and the function was "
                 u8"terminated.", true,
                 true, true,
                 true },
                { u8"hello\\u",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 0, 4, "", input_type, output_type
                     ), u8"The 6th and 7th code units ([0x5C, 0x75]) in the UTF-8 "
                 u8"input (\"hello\\\\u\") passed to the function form the start "
                 u8"of "
                 u8"the escape sequence '\\u', which must be followed by exactly "
                 u8"four hexadecimal digits. However, the input ended before any "
                 u8"hexadecimal digits were read. As the escape sequence is "
                 u8"incomplete, it cannot be decoded, and the function was "
                 u8"terminated.", false,
                 true, true,
                 true },
                { u8"hello\\xF",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 1, 2, "F", input_type, output_type
                     ), u8"The 6th to 8th code units ([0x5C, 0x78, 0x46]) in the UTF-8 "
                 u8"input (\"hello\\\\xF\") passed to the function form the start "
                 u8"of the escape sequence '\\x', which must be followed by "
                 u8"exactly two hexadecimal digits. However, the input ended after "
                 u8"only one hexadecimal digit (\"F\") was read. As the escape "
                 u8"sequence is incomplete, it cannot be decoded, and the function "
                 u8"was terminated.", true,
                 true, true,
                 true },
                { u8"hello\\U0000F",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 5, 8, "0000F", input_type, output_type
                     ), u8"The 6th to 12th code units ([0x5C, 0x55, 0x30, 0x30, 0x30, "
                 u8"0x30, 0x46]) in the UTF-8 "
                 u8"input (\"hello\\\\U0000F\") passed to the function form the "
                 u8"start "
                 u8"of the escape sequence '\\U', which must be followed by "
                 u8"exactly eight hexadecimal digits. However, the input ended "
                 u8"after "
                 u8"only five hexadecimal digits (\"0000F\") were read. As the "
                 u8"escape "
                 u8"sequence is incomplete, it cannot be decoded, and the function "
                 u8"was terminated.", false,
                 true, true,
                 true },
                { u8"hello\\xF☺",
                 mk_fmt_invalid_hex_digit(
                     5, U'☺', 1, 2, "", input_type, output_type
                 ), u8"The 6th to 11th code units ([0x5C, 0x78, 0x46, 0xE2, 0x98, "
                 u8"0xBA]) in the UTF-8 input (\"hello\\\\xF☺\") passed to the "
                 u8"function form the start of the escape sequence '\\x', which "
                 u8"must be followed by exactly two hexadecimal digits. However, "
                 u8"after one hexadecimal digit (\"F\") was read, the next "
                 u8"character, U+263A ('☺'), is not a hexadecimal digit — "
                 u8"hexadecimal digits must be inclusively between '0' and '9', "
                 u8"'a' and 'f', or 'A' and 'F'. As the escape sequence is "
                 u8"invalid, it cannot be decoded, and the function was "
                 u8"terminated.", true,
                 true, true,
                 true },
                { u8"hello\\xFg",
                 mk_fmt_invalid_hex_digit(
                     5, U'g', 1, 2, "", input_type, output_type
                 ), u8"The 6th to 9th code units ([0x5C, 0x78, 0x46, 0x67]) in the "
                 u8"UTF-8 input (\"hello\\\\xFg\") passed to the "
                 u8"function form the start of the escape sequence '\\x', which "
                 u8"must be followed by exactly two hexadecimal digits. However, "
                 u8"after one hexadecimal digit (\"F\") was read, the next "
                 u8"character, U+0067 ('g'), is not a hexadecimal digit — "
                 u8"hexadecimal digits must be inclusively between '0' and '9', "
                 u8"'a' and 'f', or 'A' and 'F'. As the escape sequence is "
                 u8"invalid, it cannot be decoded, and the function was "
                 u8"terminated.", true,
                 true, true,
                 true },
                { u8"hello\\U00110000",
                 mk_fmt_invalid_unicode_after_conversion(
                         5, 8,
                 static_cast<char32_t>(0x11'0000),
                 "00110000", input_type,
                 output_type
                     ), u8"The 6th to 15th code units ([0x5C, 0x55, 0x30, 0x30, 0x31, "
                 u8"0x31, 0x30, "
                 u8"0x30, 0x30, 0x30]) in the UTF-8 input (\"hello\\\\U00110000\") "
                 u8"passed to "
                 u8"the function form the escape sequence '\\U00110000', which "
                 u8"encodes the "
                 u8"value U+110000. However, the output type is UTF-8, which can "
                 u8"only "
                 u8"encode values inclusively between U+0000 and U+10FFFF. As "
                 u8"U+110000 "
                 u8"falls outside this range, it cannot be encoded as UTF-8, and "
                 u8"the "
                 u8"function was terminated.", false,
                 true, false,
                 false },

                { u8"hello\\U00110000",
                 mk_fmt_invalid_unicode_after_conversion(
                         5, 8,
                 static_cast<char32_t>(0x11'0000),
                 "00110000", input_type,
                 output_type
                     ), output_type == character_type_enum::utf16
                     ? u8"The 6th to 15th code units ([0x5C, 0x55, 0x30, 0x30, "
                       u8"0x31, "
                       u8"0x31, 0x30, "
                       u8"0x30, 0x30, 0x30]) in the UTF-8 input "
                       u8"(\"hello\\\\U00110000\") "
                       u8"passed to "
                       u8"the function form the escape sequence '\\U00110000', "
                       u8"which "
                       u8"encodes the "
                       u8"value U+110000. However, the output type is UTF-16, "
                       u8"which can "
                       u8"only "
                       u8"encode values inclusively between U+0000 and U+10FFFF. "
                       u8"As "
                       u8"U+110000 "
                       u8"falls outside this range, it cannot be encoded as "
                       u8"UTF-16, and "
                       u8"the "
                       u8"function was terminated."
                     : u8"The 6th to 15th code units ([0x5C, 0x55, 0x30, 0x30, "
                       u8"0x31, "
                       u8"0x31, 0x30, "
                       u8"0x30, 0x30, 0x30]) in the UTF-8 input "
                       u8"(\"hello\\\\U00110000\") "
                       u8"passed to "
                       u8"the function form the escape sequence '\\U00110000', "
                       u8"which "
                       u8"encodes the "
                       u8"value U+110000. However, the output type is UTF-16 "
                       u8"(encoded as wchar_t), which can "
                       u8"only "
                       u8"encode values inclusively between U+0000 and U+10FFFF. "
                       u8"As "
                       u8"U+110000 "
                       u8"falls outside this range, it cannot be encoded as "
                       u8"UTF-16, and "
                       u8"the "
                       u8"function was terminated.", false,
                 false, true,
                 false },
                { u8"\\U0000000😀",
                 mk_fmt_invalid_hex_digit(
                     0, U'😀', 7, 8, "", input_type, output_type
                 ), u8"The 1st to 13th code units ([0x5C, 0x55, 0x30, 0x30, 0x30, "
                 u8"0x30, 0x30, 0x30, 0x30, 0xF0, 0x9F, 0x98, 0x80]) in the UTF-8 "
                 u8"input (\"\\\\U0000000😀\") passed to the function form the "
                 u8"start of the escape sequence '\\U', which must be followed by "
                 u8"exactly eight hexadecimal digits. However, after seven "
                 u8"hexadecimal digits (\"0000000\") were read, the next "
                 u8"character, "
                 u8"U+1F600 ('😀'), is not a hexadecimal digit — hexadecimal "
                 u8"digits "
                 u8"must be inclusively between '0' and '9', 'a' and 'f', or 'A' "
                 u8"and 'F'. As the escape sequence is invalid, it cannot be "
                 u8"decoded, and the function was terminated.", false,
                 true, true,
                 true },
                { u8"\\U0000000😀",
                 mk_fmt_unrecognised_escape_char(
                     0, U'U', input_type, output_type
                 ), u8"The 1st and 2nd code units ([0x5C, 0x55]) in the UTF-8 input "
                 u8"(\"\\\\U0000000😀\") passed to the function form an escape "
                 u8"sequence: a backslash followed by U+0055 ('U'). However, this "
                 u8"escape sequence is only recognised when the output type is a "
                 u8"Unicode type. When the output type is ASCII, the recognised "
                 u8"escape sequences are '\\0', '\\a', '\\b', '\\t', '\\n', '\\v', "
                 u8"'\\f', '\\r', '\\\"', '\\'', '\\\\' and '\\x' (the last of "
                 u8"which must be followed by exactly two hexadecimal digits). As "
                 u8"this escape sequence is not recognised for this output type, "
                 u8"it "
                 u8"cannot be decoded, and the function was terminated.", true,
                 false, false,
                 false },
        };
        initializer_list<tuple<
            u16string,
            from_formatted_string_error,
            u8string,
            bool,
            bool,
            bool,
            bool>>
            input_output_pairs_u16 = {
                { u"hello" + mk_unicode<char16_t>({ 0xD83D }),
                 mk_fmt_invalid_unicode_char(
                     5, mk_high_surrogate_then_end_of_stream(
                             static_cast<char16_t>(0xD83D), is_wchar
                         ), output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th code unit (0xD83D) in the UTF-16 input "
                       u8"(\"hello\\uD83D\", encoded using wchar_t) passed to the "
                       u8"function is a high surrogate, indicating the start of a "
                       u8"surrogate pair. However, the input ended after this code "
                       u8"unit — a low surrogate was expected to follow but was "
                       u8"not present. As the surrogate pair is incomplete, it "
                       u8"cannot represent a valid Unicode scalar value, and the "
                       u8"function was terminated."
                     : u8"The 6th code unit (0xD83D) in the UTF-16 input "
                       u8"(\"hello\\uD83D\") passed to the function is a high "
                       u8"surrogate, indicating the start of a surrogate pair. "
                       u8"However, the input ended after this code unit — a low "
                       u8"surrogate was expected to follow but was not present. "
                       u8"As the surrogate pair is incomplete, it cannot represent "
                       u8"a valid Unicode scalar value, and the function was "
                       u8"terminated.", true,
                 true, true,
                 true },
                { u"hello☺",
                 mk_fmt_ascii_out_of_range(
                     5, U'☺', input_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th code unit (0x263A) in the UTF-16 input "
                       u8"(\"hello☺\", encoded using wchar_t) passed to the "
                       u8"function encodes the Unicode scalar value U+263A ('☺'). "
                       u8"However, the output type can only encode valid ASCII "
                       u8"values — valid ASCII values are inclusively between "
                       u8"U+0000 and U+007F. As U+263A falls outside this range, "
                       u8"it cannot be encoded as ASCII, and the function was "
                       u8"terminated."
                     : u8"The 6th code unit (0x263A) in the UTF-16 input "
                       u8"(\"hello☺\") passed to the function encodes the Unicode "
                       u8"scalar value U+263A ('☺'). However, the output type can "
                       u8"only encode valid ASCII values — valid ASCII values are "
                       u8"inclusively between U+0000 and U+007F. As U+263A falls "
                       u8"outside this range, it cannot be encoded as ASCII, and "
                       u8"the function was terminated.", true,
                 false, false,
                 false },
                { u"hello\\" + mk_unicode<char16_t>({ 0xD83D }),
                 mk_fmt_escape_char_then_unable_to_extract_unicode(
                         5, mk_high_surrogate_then_end_of_stream(
                                 static_cast<char16_t>(0xD83D), is_wchar
                             ), output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th code unit is a backslash, which begins an "
                       u8"escape sequence. However, the character immediately "
                       u8"following it could not be decoded. The 7th code unit "
                       u8"(0xD83D) in the UTF-16 input (\"hello\\\\\\uD83D\", "
                       u8"encoded using wchar_t) passed to the function is a high "
                       u8"surrogate, indicating the start of a surrogate pair. "
                       u8"However, the input ended after this code unit — a low "
                       u8"surrogate was expected to follow but was not present. "
                       u8"As the surrogate pair is incomplete, it cannot represent "
                       u8"a valid Unicode scalar value, and the function was "
                       u8"terminated."
                     : u8"The 6th code unit is a backslash, which begins an "
                       u8"escape sequence. However, the character immediately "
                       u8"following it could not be decoded. The 7th code unit "
                       u8"(0xD83D) in the UTF-16 input (\"hello\\\\\\uD83D\") "
                       u8"passed to the function is a high surrogate, indicating "
                       u8"the start of a surrogate pair. However, the input ended "
                       u8"after this code unit — a low surrogate was expected to "
                       u8"follow but was not present. As the surrogate pair is "
                       u8"incomplete, it cannot represent a valid Unicode scalar "
                       u8"value, and the function was terminated.", true,
                 true, true,
                 true },
                { u"hello\\",
                 mk_fmt_escape_char_then_end_of_input(
                     5, input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th code unit (0x005C) in the UTF-16 input "
                       u8"(\"hello\\\\\", encoded using wchar_t) passed to the "
                       u8"function is a backslash, indicating the start of an "
                       u8"escape sequence. However, the input ended before the "
                       u8"escape sequence could be completed. When the output type "
                       u8"is ASCII, the recognised escape sequences are '\\0', "
                       u8"'\\a', '\\b', '\\t', '\\n', '\\v', '\\f', '\\r', '\\\"', "
                       u8"'\\'', '\\\\' and '\\x' (the last of which must be "
                       u8"followed by exactly two hexadecimal digits). As the "
                       u8"escape sequence is incomplete, it cannot be decoded, and "
                       u8"the function was terminated."
                     : u8"The 6th code unit (0x005C) in the UTF-16 input "
                       u8"(\"hello\\\\\") passed to the function is a backslash, "
                       u8"indicating the start of an escape sequence. However, the "
                       u8"input ended before the escape sequence could be "
                       u8"completed. When the output type is ASCII, the recognised "
                       u8"escape sequences are '\\0', '\\a', '\\b', '\\t', '\\n', "
                       u8"'\\v', '\\f', '\\r', '\\\"', '\\'', '\\\\' and '\\x' "
                       u8"(the "
                       u8"last of which must be followed by exactly two "
                       u8"hexadecimal digits). As the escape sequence is "
                       u8"incomplete, it cannot be decoded, and the function was "
                       u8"terminated.", true,
                 false, false,
                 false },
                { u"hello\\",
                 mk_fmt_escape_char_then_end_of_input(
                     5, input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th code unit (0x005C) in the UTF-16 input "
                       u8"(\"hello\\\\\", encoded using wchar_t) passed to the "
                       u8"function is a backslash, indicating the start of an "
                       u8"escape sequence. However, the input ended before the "
                       u8"escape sequence could be completed. When the output type "
                       u8"is a Unicode type, the recognised escape sequences are "
                       u8"'\\0', '\\a', '\\b', '\\t', '\\n', '\\v', '\\f', '\\r', "
                       u8"'\\\"', '\\'', '\\\\', '\\x', '\\u' and '\\U' (the last "
                       u8"three of which must be followed by exactly two, four and "
                       u8"eight hexadecimal digits, respectively). As the escape "
                       u8"sequence is incomplete, it cannot be decoded, and the "
                       u8"function was terminated."
                     : u8"The 6th code unit (0x005C) in the UTF-16 input "
                       u8"(\"hello\\\\\") passed to the function is a backslash, "
                       u8"indicating the start of an escape sequence. However, the "
                       u8"input ended before the escape sequence could be "
                       u8"completed. When the output type is a Unicode type, the "
                       u8"recognised escape sequences are '\\0', '\\a', '\\b', "
                       u8"'\\t', '\\n', '\\v', '\\f', '\\r', '\\\"', '\\'', "
                       u8"'\\\\', "
                       u8"'\\x', '\\u' and '\\U' (the last three of which must be "
                       u8"followed by exactly two, four and eight hexadecimal "
                       u8"digits, respectively). As the escape sequence is "
                       u8"incomplete, it cannot be decoded, and the function was "
                       u8"terminated.", false,
                 true, true,
                 true },
                { u"hello\\u",
                 mk_fmt_unrecognised_escape_char(
                     5, U'u', input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th and 7th code units ([0x005C, 0x0075]) in the "
                       u8"UTF-16 input (\"hello\\\\u\", encoded using wchar_t) "
                       u8"passed to the function form an escape sequence: a "
                       u8"backslash followed by U+0075 ('u'). However, this escape "
                       u8"sequence is only recognised when the output type is a "
                       u8"Unicode type. When the output type is ASCII, the "
                       u8"recognised escape sequences are '\\0', '\\a', '\\b', "
                       u8"'\\t', '\\n', '\\v', '\\f', '\\r', '\\\"', '\\'', '\\\\' "
                       u8"and '\\x' (the last of which must be followed by exactly "
                       u8"two hexadecimal digits). As this escape sequence is not "
                       u8"recognised for this output type, it cannot be decoded, "
                       u8"and the function was terminated."
                     : u8"The 6th and 7th code units ([0x005C, 0x0075]) in the "
                       u8"UTF-16 input (\"hello\\\\u\") passed to the function "
                       u8"form an escape sequence: a backslash followed by U+0075 "
                       u8"('u'). However, this escape sequence is only recognised "
                       u8"when the output type is a Unicode type. When the output "
                       u8"type is ASCII, the recognised escape sequences are "
                       u8"'\\0', '\\a', '\\b', '\\t', '\\n', '\\v', '\\f', '\\r', "
                       u8"'\\\"', '\\'', '\\\\' and '\\x' (the last of which must "
                       u8"be followed by exactly two hexadecimal digits). As this "
                       u8"escape sequence is not recognised for this output type, "
                       u8"it cannot be decoded, and the function was terminated.", true,
                 false, false,
                 false },
                { u"hello\\;",
                 mk_fmt_unrecognised_escape_char(
                     5, U';', input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th and 7th code units ([0x005C, 0x003B]) in the "
                       u8"UTF-16 input (\"hello\\\\;\", encoded using wchar_t) "
                       u8"passed to the function form an escape sequence: a "
                       u8"backslash followed by U+003B (';'). However, this is not "
                       u8"a recognised escape sequence. When the output type is a "
                       u8"Unicode type, the recognised escape sequences are '\\0', "
                       u8"'\\a', '\\b', '\\t', '\\n', '\\v', '\\f', '\\r', '\\\"', "
                       u8"'\\'', '\\\\', '\\x', '\\u' and '\\U' (the last three of "
                       u8"which must be followed by exactly two, four and eight "
                       u8"hexadecimal digits, respectively). As this escape "
                       u8"sequence is not recognised for this output type, it "
                       u8"cannot be decoded, and the function was terminated."
                     : u8"The 6th and 7th code units ([0x005C, 0x003B]) in the "
                       u8"UTF-16 input (\"hello\\\\;\") passed to the function "
                       u8"form an escape sequence: a backslash followed by U+003B "
                       u8"(';'). However, this is not a recognised escape "
                       u8"sequence. When the output type is a Unicode type, the "
                       u8"recognised escape sequences are '\\0', '\\a', '\\b', "
                       u8"'\\t', '\\n', '\\v', '\\f', '\\r', '\\\"', '\\'', "
                       u8"'\\\\', "
                       u8"'\\x', '\\u' and '\\U' (the last three of which must be "
                       u8"followed by exactly two, four and eight hexadecimal "
                       u8"digits, respectively). As this escape sequence is not "
                       u8"recognised for this output type, it cannot be decoded, "
                       u8"and the function was terminated.", false,
                 true, true,
                 true },
                { u"hello\\;",
                 mk_fmt_unrecognised_escape_char(
                     5, U';', input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th and 7th code units ([0x005C, 0x003B]) in the "
                       u8"UTF-16 input (\"hello\\\\;\", encoded using wchar_t) "
                       u8"passed to the function form an escape sequence: a "
                       u8"backslash followed by U+003B (';'). However, this is not "
                       u8"a recognised escape sequence. When the output type is "
                       u8"ASCII, the recognised escape sequences are '\\0', '\\a', "
                       u8"'\\b', '\\t', '\\n', '\\v', '\\f', '\\r', '\\\"', '\\'', "
                       u8"'\\\\' and '\\x' (the last of which must be followed by "
                       u8"exactly two hexadecimal digits). As this escape sequence "
                       u8"is not recognised for this output type, it cannot be "
                       u8"decoded, and the function was terminated."
                     : u8"The 6th and 7th code units ([0x005C, 0x003B]) in the "
                       u8"UTF-16 input (\"hello\\\\;\") passed to the function "
                       u8"form an escape sequence: a backslash followed by U+003B "
                       u8"(';'). However, this is not a recognised escape "
                       u8"sequence. When the output type is ASCII, the recognised "
                       u8"escape sequences are '\\0', '\\a', '\\b', '\\t', '\\n', "
                       u8"'\\v', '\\f', '\\r', '\\\"', '\\'', '\\\\' and '\\x' "
                       u8"(the "
                       u8"last of which must be followed by exactly two "
                       u8"hexadecimal digits). As this escape sequence is not "
                       u8"recognised for this output type, it cannot be decoded, "
                       u8"and the function was terminated.", true,
                 false, false,
                 false },
                { u"hello\\xF" + mk_unicode<char16_t>({ 0xD83D }),
                 mk_fmt_reading_hex_unable_to_extract_unicode(
                         5, mk_high_surrogate_then_end_of_stream(
                                 static_cast<char16_t>(0xD83D), is_wchar
                             ), "F",
                 1, 2,
                 output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The escape sequence '\\x' beginning at the 6th code unit "
                       u8"must be followed by exactly two hexadecimal digits. "
                       u8"However, after one hexadecimal digit (\"F\") was read, "
                       u8"the next character could not be decoded. The 9th code "
                       u8"unit (0xD83D) in the UTF-16 input "
                       u8"(\"hello\\\\xF\\uD83D\", "
                       u8"encoded using wchar_t) passed to the function is a high "
                       u8"surrogate, indicating the start of a surrogate pair. "
                       u8"However, the input ended after this code unit — a low "
                       u8"surrogate was expected to follow but was not present. "
                       u8"As the surrogate pair is incomplete, it cannot represent "
                       u8"a valid Unicode scalar value, and the function was "
                       u8"terminated."
                     : u8"The escape sequence '\\x' beginning at the 6th code unit "
                       u8"must be followed by exactly two hexadecimal digits. "
                       u8"However, after one hexadecimal digit (\"F\") was read, "
                       u8"the next character could not be decoded. The 9th code "
                       u8"unit (0xD83D) in the UTF-16 input "
                       u8"(\"hello\\\\xF\\uD83D\") "
                       u8"passed to the function is a high surrogate, indicating "
                       u8"the start of a surrogate pair. However, the input ended "
                       u8"after this code unit — a low surrogate was expected to "
                       u8"follow but was not present. As the surrogate pair is "
                       u8"incomplete, it cannot represent a valid Unicode scalar "
                       u8"value, and the function was terminated.", true,
                 true, true,
                 true },
                { u"hello\\x",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 0, 2, "", input_type, output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th and 7th code units ([0x005C, 0x0078]) in the "
                       u8"UTF-16 input (\"hello\\\\x\", encoded using wchar_t) "
                       u8"passed to the function form the start of the escape "
                       u8"sequence '\\x', which must be followed by exactly two "
                       u8"hexadecimal digits. However, the input ended before any "
                       u8"hexadecimal digits were read. As the escape sequence is "
                       u8"incomplete, it cannot be decoded, and the function was "
                       u8"terminated."
                     : u8"The 6th and 7th code units ([0x005C, 0x0078]) in the "
                       u8"UTF-16 input (\"hello\\\\x\") passed to the function "
                       u8"form the start of the escape sequence '\\x', which must "
                       u8"be followed by exactly two hexadecimal digits. However, "
                       u8"the input ended before any hexadecimal digits were read. "
                       u8"As the escape sequence is incomplete, it cannot be "
                       u8"decoded, and the function was terminated.", true,
                 true, true,
                 true },
                { u"hello\\u",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 0, 4, "", input_type, output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th and 7th code units ([0x005C, 0x0075]) in the "
                       u8"UTF-16 input (\"hello\\\\u\", encoded using wchar_t) "
                       u8"passed to the function form the start of the escape "
                       u8"sequence '\\u', which must be followed by exactly four "
                       u8"hexadecimal digits. However, the input ended before any "
                       u8"hexadecimal digits were read. As the escape sequence is "
                       u8"incomplete, it cannot be decoded, and the function was "
                       u8"terminated."
                     : u8"The 6th and 7th code units ([0x005C, 0x0075]) in the "
                       u8"UTF-16 input (\"hello\\\\u\") passed to the function "
                       u8"form the start of the escape sequence '\\u', which must "
                       u8"be followed by exactly four hexadecimal digits. However, "
                       u8"the input ended before any hexadecimal digits were read. "
                       u8"As the escape sequence is incomplete, it cannot be "
                       u8"decoded, and the function was terminated.", false,
                 true, true,
                 true },
                { u"hello\\xF",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 1, 2, "F", input_type, output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th to 8th code units ([0x005C, 0x0078, 0x0046]) in "
                       u8"the UTF-16 input (\"hello\\\\xF\", encoded using "
                       u8"wchar_t) "
                       u8"passed to the function form the start of the escape "
                       u8"sequence '\\x', which must be followed by exactly two "
                       u8"hexadecimal digits. However, the input ended after only "
                       u8"one hexadecimal digit (\"F\") was read. As the escape "
                       u8"sequence is incomplete, it cannot be decoded, and the "
                       u8"function was terminated."
                     : u8"The 6th to 8th code units ([0x005C, 0x0078, 0x0046]) in "
                       u8"the UTF-16 input (\"hello\\\\xF\") passed to the "
                       u8"function "
                       u8"form the start of the escape sequence '\\x', which must "
                       u8"be followed by exactly two hexadecimal digits. However, "
                       u8"the input ended after only one hexadecimal digit (\"F\") "
                       u8"was read. As the escape sequence is incomplete, it "
                       u8"cannot be decoded, and the function was terminated.", true,
                 true, true,
                 true },
                { u"hello\\U0000F",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 5, 8, "0000F", input_type, output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th to 12th code units ([0x005C, 0x0055, 0x0030, "
                       u8"0x0030, 0x0030, 0x0030, 0x0046]) in the UTF-16 input "
                       u8"(\"hello\\\\U0000F\", encoded using wchar_t) passed to "
                       u8"the function form the start of the escape sequence "
                       u8"'\\U', which must be followed by exactly eight "
                       u8"hexadecimal digits. However, the input ended after only "
                       u8"five hexadecimal digits (\"0000F\") were read. As the "
                       u8"escape sequence is incomplete, it cannot be decoded, and "
                       u8"the function was terminated."
                     : u8"The 6th to 12th code units ([0x005C, 0x0055, 0x0030, "
                       u8"0x0030, 0x0030, 0x0030, 0x0046]) in the UTF-16 input "
                       u8"(\"hello\\\\U0000F\") passed to the function form the "
                       u8"start of the escape sequence '\\U', which must be "
                       u8"followed by exactly eight hexadecimal digits. However, "
                       u8"the input ended after only five hexadecimal digits "
                       u8"(\"0000F\") were read. As the escape sequence is "
                       u8"incomplete, it cannot be decoded, and the function was "
                       u8"terminated.", false,
                 true, true,
                 true },
                { u"hello\\xF☺",
                 mk_fmt_invalid_hex_digit(
                     5, U'☺', 1, 2, "", input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th to 9th code units ([0x005C, 0x0078, 0x0046, "
                       u8"0x263A]) in the UTF-16 input (\"hello\\\\xF☺\", encoded "
                       u8"using wchar_t) passed to the function form the start of "
                       u8"the escape sequence '\\x', which must be followed by "
                       u8"exactly two hexadecimal digits. However, after one "
                       u8"hexadecimal digit (\"F\") was read, the next character, "
                       u8"U+263A ('☺'), is not a hexadecimal digit — hexadecimal "
                       u8"digits must be inclusively between '0' and '9', 'a' and "
                       u8"'f', or 'A' and 'F'. As the escape sequence is invalid, "
                       u8"it cannot be decoded, and the function was terminated."
                     : u8"The 6th to 9th code units ([0x005C, 0x0078, 0x0046, "
                       u8"0x263A]) in the UTF-16 input (\"hello\\\\xF☺\") passed "
                       u8"to the function form the start of the escape sequence "
                       u8"'\\x', which must be followed by exactly two hexadecimal "
                       u8"digits. However, after one hexadecimal digit (\"F\") was "
                       u8"read, the next character, U+263A ('☺'), is not a "
                       u8"hexadecimal digit — hexadecimal digits must be "
                       u8"inclusively between '0' and '9', 'a' and 'f', or 'A' and "
                       u8"'F'. As the escape sequence is invalid, it cannot be "
                       u8"decoded, and the function was terminated.", true,
                 true, true,
                 true },
                { u"hello\\xFg",
                 mk_fmt_invalid_hex_digit(
                     5, U'g', 1, 2, "", input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th to 9th code units ([0x005C, 0x0078, 0x0046, "
                       u8"0x0067]) in the UTF-16 input (\"hello\\\\xFg\", encoded "
                       u8"using wchar_t) passed to the function form the start of "
                       u8"the escape sequence '\\x', which must be followed by "
                       u8"exactly two hexadecimal digits. However, after one "
                       u8"hexadecimal digit (\"F\") was read, the next character, "
                       u8"U+0067 ('g'), is not a hexadecimal digit — hexadecimal "
                       u8"digits must be inclusively between '0' and '9', 'a' and "
                       u8"'f', or 'A' and 'F'. As the escape sequence is invalid, "
                       u8"it cannot be decoded, and the function was terminated."
                     : u8"The 6th to 9th code units ([0x005C, 0x0078, 0x0046, "
                       u8"0x0067]) in the UTF-16 input (\"hello\\\\xFg\") passed "
                       u8"to the function form the start of the escape sequence "
                       u8"'\\x', which must be followed by exactly two hexadecimal "
                       u8"digits. However, after one hexadecimal digit (\"F\") was "
                       u8"read, the next character, U+0067 ('g'), is not a "
                       u8"hexadecimal digit — hexadecimal digits must be "
                       u8"inclusively between '0' and '9', 'a' and 'f', or 'A' and "
                       u8"'F'. As the escape sequence is invalid, it cannot be "
                       u8"decoded, and the function was terminated.", true,
                 true, true,
                 true },
                { u"hello\\U00110000",
                 mk_fmt_invalid_unicode_after_conversion(
                         5, 8,
                 static_cast<char32_t>(0x11'0000),
                 "00110000", input_type,
                 output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th to 15th code units ([0x005C, 0x0055, 0x0030, "
                       u8"0x0030, 0x0031, 0x0031, 0x0030, 0x0030, 0x0030, 0x0030]) "
                       u8"in the UTF-16 input (\"hello\\\\U00110000\", encoded "
                       u8"using wchar_t) passed to the function form the escape "
                       u8"sequence '\\U00110000', which encodes the value "
                       u8"U+110000. However, the output type is UTF-8, which can "
                       u8"only encode values inclusively between U+0000 and "
                       u8"U+10FFFF. As U+110000 falls outside this range, it "
                       u8"cannot be encoded as UTF-8, and the function was "
                       u8"terminated."
                     : u8"The 6th to 15th code units ([0x005C, 0x0055, 0x0030, "
                       u8"0x0030, 0x0031, 0x0031, 0x0030, 0x0030, 0x0030, 0x0030]) "
                       u8"in the UTF-16 input (\"hello\\\\U00110000\") passed to "
                       u8"the function form the escape sequence '\\U00110000', "
                       u8"which encodes the value U+110000. However, the output "
                       u8"type is UTF-8, which can only encode values inclusively "
                       u8"between U+0000 and U+10FFFF. As U+110000 falls outside "
                       u8"this range, it cannot be encoded as UTF-8, and the "
                       u8"function was terminated.", false,
                 true, false,
                 false },
                { u"hello\\U00110000",
                 mk_fmt_invalid_unicode_after_conversion(
                         5, 8,
                 static_cast<char32_t>(0x11'0000),
                 "00110000", input_type,
                 output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? (output_type == character_type_enum::utf16
                            ? u8"The 6th to 15th code units ([0x005C, 0x0055, "
                              u8"0x0030, 0x0030, 0x0031, 0x0031, 0x0030, 0x0030, "
                              u8"0x0030, 0x0030]) in the UTF-16 input "
                              u8"(\"hello\\\\U00110000\", encoded using wchar_t) "
                              u8"passed to the function form the escape sequence "
                              u8"'\\U00110000', which encodes the value U+110000. "
                              u8"However, the output type is UTF-16, which can "
                              u8"only encode values inclusively between U+0000 "
                              u8"and U+10FFFF. As U+110000 falls outside this "
                              u8"range, it cannot be encoded as UTF-16, and the "
                              u8"function was terminated."
                            : u8"The 6th to 15th code units ([0x005C, 0x0055, "
                              u8"0x0030, 0x0030, 0x0031, 0x0031, 0x0030, 0x0030, "
                              u8"0x0030, 0x0030]) in the UTF-16 input "
                              u8"(\"hello\\\\U00110000\", encoded using wchar_t) "
                              u8"passed to the function form the escape sequence "
                              u8"'\\U00110000', which encodes the value U+110000. "
                              u8"However, the output type is UTF-16 (encoded as "
                              u8"wchar_t), which can only encode values "
                              u8"inclusively between U+0000 and U+10FFFF. As "
                              u8"U+110000 falls outside this range, it cannot be "
                              u8"encoded as UTF-16, and the function was "
                              u8"terminated.")
                     : (output_type == character_type_enum::utf16
                            ? u8"The 6th to 15th code units ([0x005C, 0x0055, "
                              u8"0x0030, 0x0030, 0x0031, 0x0031, 0x0030, 0x0030, "
                              u8"0x0030, 0x0030]) in the UTF-16 input "
                              u8"(\"hello\\\\U00110000\") passed to the function "
                              u8"form the escape sequence '\\U00110000', which "
                              u8"encodes the value U+110000. However, the output "
                              u8"type is UTF-16, which can only encode values "
                              u8"inclusively between U+0000 and U+10FFFF. As "
                              u8"U+110000 falls outside this range, it cannot be "
                              u8"encoded as UTF-16, and the function was "
                              u8"terminated."
                            : u8"The 6th to 15th code units ([0x005C, 0x0055, "
                              u8"0x0030, 0x0030, 0x0031, 0x0031, 0x0030, 0x0030, "
                              u8"0x0030, 0x0030]) in the UTF-16 input "
                              u8"(\"hello\\\\U00110000\") passed to the function "
                              u8"form the escape sequence '\\U00110000', which "
                              u8"encodes the value U+110000. However, the output "
                              u8"type is UTF-16 (encoded as wchar_t), which can "
                              u8"only encode values inclusively between U+0000 "
                              u8"and U+10FFFF. As U+110000 falls outside this "
                              u8"range, it cannot be encoded as UTF-16, and the "
                              u8"function was terminated."),
                 false, false,
                 true, false },
        };
        initializer_list<tuple<
            u32string,
            from_formatted_string_error,
            u8string,
            bool,
            bool,
            bool,
            bool>>
            input_output_pairs_u32 = {
                { U"hello" + mk_unicode<char32_t>({ 0x11'0000 }),
                 mk_fmt_invalid_unicode_char(
                     5, mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0x11'0000), is_wchar
                     ), output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th code unit (0x110000) in the UTF-32 input "
                       u8"(\"hello\\U00110000\", encoded using wchar_t) passed to "
                       u8"the function decodes to "
                       u8"U+110000. However, U+110000 falls outside the valid "
                       u8"Unicode "
                       u8"range — valid Unicode scalar values must be inclusively "
                       u8"between U+0000 and U+10FFFF, excluding the surrogate "
                       u8"range "
                       u8"U+D800 to U+DFFF. As U+110000 exceeds the maximum valid "
                       u8"codepoint, it cannot represent a valid Unicode scalar "
                       u8"value, "
                       u8"and the function was terminated."
                     : u8"The 6th code unit (0x110000) in the UTF-32 input "
                       u8"(\"hello\\U00110000\") passed to the function decodes to "
                       u8"U+110000. However, U+110000 falls outside the valid "
                       u8"Unicode "
                       u8"range — valid Unicode scalar values must be inclusively "
                       u8"between U+0000 and U+10FFFF, excluding the surrogate "
                       u8"range "
                       u8"U+D800 to U+DFFF. As U+110000 exceeds the maximum valid "
                       u8"codepoint, it cannot represent a valid Unicode scalar "
                       u8"value, "
                       u8"and the function was terminated.", true,
                 true, true,
                 true },
                { U"hello☺",
                 mk_fmt_ascii_out_of_range(
                     5, U'☺', input_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th code unit (0x0000263A) in the UTF-32 input "
                       u8"(\"hello☺\", encoded using wchar_t) passed to the "
                       u8"function "
                       u8"encodes the Unicode "
                       u8"scalar value U+263A ('☺'). However, the output type can "
                       u8"only "
                       u8"encode valid ASCII values — valid ASCII values are "
                       u8"inclusively between U+0000 and U+007F. As U+263A falls "
                       u8"outside this range, it cannot be encoded as ASCII, and "
                       u8"the "
                       u8"function was terminated."
                     : u8"The 6th code unit (0x0000263A) in the UTF-32 input "
                       u8"(\"hello☺\") passed to the function encodes the Unicode "
                       u8"scalar value U+263A ('☺'). However, the output type can "
                       u8"only "
                       u8"encode valid ASCII values — valid ASCII values are "
                       u8"inclusively between U+0000 and U+007F. As U+263A falls "
                       u8"outside this range, it cannot be encoded as ASCII, and "
                       u8"the "
                       u8"function was terminated.", true,
                 false, false,
                 false },
                { U"hello\\" + mk_unicode<char32_t>({ 0x11'0000 }),
                 mk_fmt_escape_char_then_unable_to_extract_unicode(
                         5, mk_invalid_utf32_code_point(
                                 static_cast<char32_t>(0x11'0000), is_wchar
                             ), output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th code unit is a backslash, which begins an escape "
                       u8"sequence. However, the character immediately following "
                       u8"it "
                       u8"could not be decoded. The 7th code unit (0x110000) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\\\U00110000\", encoded using "
                       u8"wchar_t) passed to the "
                       u8"function "
                       u8"decodes to U+110000. However, U+110000 falls outside the "
                       u8"valid Unicode range — valid Unicode scalar values must "
                       u8"be "
                       u8"inclusively between U+0000 and U+10FFFF, excluding the "
                       u8"surrogate range U+D800 to U+DFFF. As U+110000 exceeds "
                       u8"the "
                       u8"maximum valid codepoint, it cannot represent a valid "
                       u8"Unicode "
                       u8"scalar value, and the function was terminated."
                     : u8"The 6th code unit is a backslash, which begins an escape "
                       u8"sequence. However, the character immediately following "
                       u8"it "
                       u8"could not be decoded. The 7th code unit (0x110000) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\\\U00110000\") passed to the "
                       u8"function "
                       u8"decodes to U+110000. However, U+110000 falls outside the "
                       u8"valid Unicode range — valid Unicode scalar values must "
                       u8"be "
                       u8"inclusively between U+0000 and U+10FFFF, excluding the "
                       u8"surrogate range U+D800 to U+DFFF. As U+110000 exceeds "
                       u8"the "
                       u8"maximum valid codepoint, it cannot represent a valid "
                       u8"Unicode "
                       u8"scalar value, and the function was terminated.", true,
                 true, true,
                 true },
                { U"hello\\",
                 mk_fmt_escape_char_then_end_of_input(
                     5, input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th code unit (0x0000005C) in the UTF-32 input "
                       u8"(\"hello\\\\\", encoded using wchar_t) passed to the "
                       u8"function is a backslash, "
                       u8"indicating the start of an escape sequence. However, the "
                       u8"input "
                       u8"ended before the escape sequence could be completed. "
                       u8"When the "
                       u8"output type is ASCII, the recognised escape sequences "
                       u8"are "
                       u8"'\\0', '\\a', '\\b', '\\t', '\\n', '\\v', '\\f', '\\r', "
                       u8"'\\\"', "
                       u8"'\\'', '\\\\' and '\\x' (the last of which must be "
                       u8"followed by "
                       u8"exactly two hexadecimal digits). As the escape sequence "
                       u8"is "
                       u8"incomplete, it cannot be decoded, and the function was "
                       u8"terminated."
                     : u8"The 6th code unit (0x0000005C) in the UTF-32 input "
                       u8"(\"hello\\\\\") passed to the function is a backslash, "
                       u8"indicating the start of an escape sequence. However, the "
                       u8"input "
                       u8"ended before the escape sequence could be completed. "
                       u8"When the "
                       u8"output type is ASCII, the recognised escape sequences "
                       u8"are "
                       u8"'\\0', '\\a', '\\b', '\\t', '\\n', '\\v', '\\f', '\\r', "
                       u8"'\\\"', "
                       u8"'\\'', '\\\\' and '\\x' (the last of which must be "
                       u8"followed by "
                       u8"exactly two hexadecimal digits). As the escape sequence "
                       u8"is "
                       u8"incomplete, it cannot be decoded, and the function was "
                       u8"terminated.", true,
                 false, false,
                 false },
                { U"hello\\",
                 mk_fmt_escape_char_then_end_of_input(
                     5, input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th code unit (0x0000005C) in the UTF-32 input "
                       u8"(\"hello\\\\\", encoded using wchar_t) passed to the "
                       u8"function is a backslash, "
                       u8"indicating the start of an escape sequence. However, the "
                       u8"input "
                       u8"ended before the escape sequence could be completed. "
                       u8"When the "
                       u8"output type is a Unicode type, the recognised escape "
                       u8"sequences "
                       u8"are '\\0', '\\a', '\\b', '\\t', '\\n', '\\v', '\\f', "
                       u8"'\\r', "
                       u8"'\\\"', '\\'', '\\\\', '\\x', '\\u' and '\\U' (the last "
                       u8"three "
                       u8"of which must be followed by exactly two, four and eight "
                       u8"hexadecimal digits, respectively). As the escape "
                       u8"sequence is "
                       u8"incomplete, it cannot be decoded, and the function was "
                       u8"terminated."
                     : u8"The 6th code unit (0x0000005C) in the UTF-32 input "
                       u8"(\"hello\\\\\") passed to the function is a backslash, "
                       u8"indicating the start of an escape sequence. However, the "
                       u8"input "
                       u8"ended before the escape sequence could be completed. "
                       u8"When the "
                       u8"output type is a Unicode type, the recognised escape "
                       u8"sequences "
                       u8"are '\\0', '\\a', '\\b', '\\t', '\\n', '\\v', '\\f', "
                       u8"'\\r', "
                       u8"'\\\"', '\\'', '\\\\', '\\x', '\\u' and '\\U' (the last "
                       u8"three "
                       u8"of which must be followed by exactly two, four and eight "
                       u8"hexadecimal digits, respectively). As the escape "
                       u8"sequence is "
                       u8"incomplete, it cannot be decoded, and the function was "
                       u8"terminated.", false,
                 true, true,
                 true },
                { U"hello\\u",
                 mk_fmt_unrecognised_escape_char(
                     5, U'u', input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th and 7th code units ([0x0000005C, 0x00000075]) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\u\", encoded using wchar_t) "
                       u8"passed "
                       u8"to the function "
                       u8"form an "
                       u8"escape sequence: a backslash followed by U+0075 ('u'). "
                       u8"However, this escape sequence is only recognised when "
                       u8"the "
                       u8"output type is a Unicode type. When the output type is "
                       u8"ASCII, "
                       u8"the recognised escape sequences are '\\0', '\\a', '\\b', "
                       u8"'\\t', '\\n', '\\v', '\\f', '\\r', '\\\"', '\\'', '\\\\' "
                       u8"and "
                       u8"'\\x' (the last of which must be followed by exactly two "
                       u8"hexadecimal digits). As this escape sequence is not "
                       u8"recognised for this output type, it cannot be decoded, "
                       u8"and "
                       u8"the function was terminated."
                     : u8"The 6th and 7th code units ([0x0000005C, 0x00000075]) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\u\") passed to the function "
                       u8"form an "
                       u8"escape sequence: a backslash followed by U+0075 ('u'). "
                       u8"However, this escape sequence is only recognised when "
                       u8"the "
                       u8"output type is a Unicode type. When the output type is "
                       u8"ASCII, "
                       u8"the recognised escape sequences are '\\0', '\\a', '\\b', "
                       u8"'\\t', '\\n', '\\v', '\\f', '\\r', '\\\"', '\\'', '\\\\' "
                       u8"and "
                       u8"'\\x' (the last of which must be followed by exactly two "
                       u8"hexadecimal digits). As this escape sequence is not "
                       u8"recognised for this output type, it cannot be decoded, "
                       u8"and "
                       u8"the function was terminated.", true,
                 false, false,
                 false },
                { U"hello\\;",
                 mk_fmt_unrecognised_escape_char(
                     5, U';', input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th and 7th code units ([0x0000005C, 0x0000003B]) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\;\", encoded using wchar_t) "
                       u8"passed "
                       u8"to the function "
                       u8"form an "
                       u8"escape sequence: a backslash followed by U+003B (';'). "
                       u8"However, this is not a recognised escape sequence. When "
                       u8"the "
                       u8"output type is a Unicode type, the recognised escape "
                       u8"sequences are '\\0', '\\a', '\\b', '\\t', '\\n', '\\v', "
                       u8"'\\f', "
                       u8"'\\r', '\\\"', '\\'', '\\\\', '\\x', '\\u' and '\\U' "
                       u8"(the last "
                       u8"three of which must be followed by exactly two, four and "
                       u8"eight hexadecimal digits, respectively). As this escape "
                       u8"sequence is not recognised for this output type, it "
                       u8"cannot be "
                       u8"decoded, and the function was terminated."
                     : u8"The 6th and 7th code units ([0x0000005C, 0x0000003B]) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\;\") passed to the function "
                       u8"form an "
                       u8"escape sequence: a backslash followed by U+003B (';'). "
                       u8"However, this is not a recognised escape sequence. When "
                       u8"the "
                       u8"output type is a Unicode type, the recognised escape "
                       u8"sequences are '\\0', '\\a', '\\b', '\\t', '\\n', '\\v', "
                       u8"'\\f', "
                       u8"'\\r', '\\\"', '\\'', '\\\\', '\\x', '\\u' and '\\U' "
                       u8"(the last "
                       u8"three of which must be followed by exactly two, four and "
                       u8"eight hexadecimal digits, respectively). As this escape "
                       u8"sequence is not recognised for this output type, it "
                       u8"cannot be "
                       u8"decoded, and the function was terminated.", false,
                 true, true,
                 true },
                { U"hello\\;",
                 mk_fmt_unrecognised_escape_char(
                     5, U';', input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th and 7th code units ([0x0000005C, 0x0000003B]) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\;\", encoded using wchar_t) "
                       u8"passed "
                       u8"to the function "
                       u8"form an "
                       u8"escape sequence: a backslash followed by U+003B (';'). "
                       u8"However, this is not a recognised escape sequence. When "
                       u8"the "
                       u8"output type is ASCII, the recognised escape sequences "
                       u8"are "
                       u8"'\\0', '\\a', '\\b', '\\t', '\\n', '\\v', '\\f', '\\r', "
                       u8"'\\\"', "
                       u8"'\\'', '\\\\' and '\\x' (the last of which must be "
                       u8"followed by "
                       u8"exactly two hexadecimal digits). As this escape sequence "
                       u8"is "
                       u8"not recognised for this output type, it cannot be "
                       u8"decoded, "
                       u8"and the function was terminated."
                     : u8"The 6th and 7th code units ([0x0000005C, 0x0000003B]) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\;\") passed to the function "
                       u8"form an "
                       u8"escape sequence: a backslash followed by U+003B (';'). "
                       u8"However, this is not a recognised escape sequence. When "
                       u8"the "
                       u8"output type is ASCII, the recognised escape sequences "
                       u8"are "
                       u8"'\\0', '\\a', '\\b', '\\t', '\\n', '\\v', '\\f', '\\r', "
                       u8"'\\\"', "
                       u8"'\\'', '\\\\' and '\\x' (the last of which must be "
                       u8"followed by "
                       u8"exactly two hexadecimal digits). As this escape sequence "
                       u8"is "
                       u8"not recognised for this output type, it cannot be "
                       u8"decoded, "
                       u8"and the function was terminated.", true,
                 false, false,
                 false },
                { U"hello\\xF" + mk_unicode<char32_t>({ 0x11'0000 }),
                 mk_fmt_reading_hex_unable_to_extract_unicode(
                         5, mk_invalid_utf32_code_point(
                                 static_cast<char32_t>(0x11'0000), is_wchar
                             ), "F",
                 1, 2,
                 output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The escape sequence '\\x' beginning at the 6th code unit "
                       u8"must "
                       u8"be followed by exactly two hexadecimal digits. However, "
                       u8"after "
                       u8"one hexadecimal digit (\"F\") was read, the next "
                       u8"character "
                       u8"could not be decoded. The 9th code unit (0x110000) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\xF\\U00110000\", encoded using "
                       u8"wchar_t) passed to the "
                       u8"function decodes to U+110000. However, U+110000 falls "
                       u8"outside "
                       u8"the valid Unicode range — valid Unicode scalar values "
                       u8"must be "
                       u8"inclusively between U+0000 and U+10FFFF, excluding the "
                       u8"surrogate range U+D800 to U+DFFF. As U+110000 exceeds "
                       u8"the "
                       u8"maximum valid codepoint, it cannot represent a valid "
                       u8"Unicode "
                       u8"scalar value, and the function was terminated."
                     : u8"The escape sequence '\\x' beginning at the 6th code unit "
                       u8"must "
                       u8"be followed by exactly two hexadecimal digits. However, "
                       u8"after "
                       u8"one hexadecimal digit (\"F\") was read, the next "
                       u8"character "
                       u8"could not be decoded. The 9th code unit (0x110000) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\xF\\U00110000\") passed to the "
                       u8"function decodes to U+110000. However, U+110000 falls "
                       u8"outside "
                       u8"the valid Unicode range — valid Unicode scalar values "
                       u8"must be "
                       u8"inclusively between U+0000 and U+10FFFF, excluding the "
                       u8"surrogate range U+D800 to U+DFFF. As U+110000 exceeds "
                       u8"the "
                       u8"maximum valid codepoint, it cannot represent a valid "
                       u8"Unicode "
                       u8"scalar value, and the function was terminated.", true,
                 true, true,
                 true },
                { U"hello\\x",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 0, 2, "", input_type, output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th and 7th code units ([0x0000005C, 0x00000078]) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\x\", encoded using wchar_t) "
                       u8"passed "
                       u8"to the function "
                       u8"form the "
                       u8"start of the escape sequence '\\x', which must be "
                       u8"followed by "
                       u8"exactly two hexadecimal digits. However, the input ended "
                       u8"before any hexadecimal digits were read. As the escape "
                       u8"sequence is incomplete, it cannot be decoded, and the "
                       u8"function "
                       u8"was terminated."
                     : u8"The 6th and 7th code units ([0x0000005C, 0x00000078]) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\x\") passed to the function "
                       u8"form the "
                       u8"start of the escape sequence '\\x', which must be "
                       u8"followed by "
                       u8"exactly two hexadecimal digits. However, the input ended "
                       u8"before any hexadecimal digits were read. As the escape "
                       u8"sequence is incomplete, it cannot be decoded, and the "
                       u8"function "
                       u8"was terminated.", true,
                 true, true,
                 true },
                { U"hello\\u",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 0, 4, "", input_type, output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th and 7th code units ([0x0000005C, 0x00000075]) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\u\", encoded using wchar_t) "
                       u8"passed "
                       u8"to the function "
                       u8"form the "
                       u8"start of the escape sequence '\\u', which must be "
                       u8"followed by "
                       u8"exactly four hexadecimal digits. However, the input "
                       u8"ended "
                       u8"before any hexadecimal digits were read. As the escape "
                       u8"sequence is incomplete, it cannot be decoded, and the "
                       u8"function "
                       u8"was terminated."
                     : u8"The 6th and 7th code units ([0x0000005C, 0x00000075]) in "
                       u8"the "
                       u8"UTF-32 input (\"hello\\\\u\") passed to the function "
                       u8"form the "
                       u8"start of the escape sequence '\\u', which must be "
                       u8"followed by "
                       u8"exactly four hexadecimal digits. However, the input "
                       u8"ended "
                       u8"before any hexadecimal digits were read. As the escape "
                       u8"sequence is incomplete, it cannot be decoded, and the "
                       u8"function "
                       u8"was terminated.", false,
                 true, true,
                 true },
                { U"hello\\xF",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 1, 2, "F", input_type, output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th to 8th code units ([0x0000005C, 0x00000078, "
                       u8"0x00000046]) in the UTF-32 input (\"hello\\\\xF\", "
                       u8"encoded using wchar_t) "
                       u8"passed to "
                       u8"the function form the start of the escape sequence "
                       u8"'\\x', "
                       u8"which must be followed by exactly two hexadecimal "
                       u8"digits. "
                       u8"However, the input ended after only one hexadecimal "
                       u8"digit "
                       u8"(\"F\") was read. As the escape sequence is incomplete, "
                       u8"it "
                       u8"cannot be decoded, and the function was terminated."
                     : u8"The 6th to 8th code units ([0x0000005C, 0x00000078, "
                       u8"0x00000046]) in the UTF-32 input (\"hello\\\\xF\") "
                       u8"passed to "
                       u8"the function form the start of the escape sequence "
                       u8"'\\x', "
                       u8"which must be followed by exactly two hexadecimal "
                       u8"digits. "
                       u8"However, the input ended after only one hexadecimal "
                       u8"digit "
                       u8"(\"F\") was read. As the escape sequence is incomplete, "
                       u8"it "
                       u8"cannot be decoded, and the function was terminated.", true,
                 true, true,
                 true },
                { U"hello\\U0000F",
                 mk_fmt_reading_hex_end_of_input_found(
                         5, 5, 8, "0000F", input_type, output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th to 12th code units ([0x0000005C, 0x00000055, "
                       u8"0x00000030, 0x00000030, 0x00000030, 0x00000030, "
                       u8"0x00000046]) "
                       u8"in the UTF-32 input (\"hello\\\\U0000F\", encoded using "
                       u8"wchar_t) passed to the "
                       u8"function form the start of the escape sequence '\\U', "
                       u8"which "
                       u8"must be followed by exactly eight hexadecimal digits. "
                       u8"However, "
                       u8"the input ended after only five hexadecimal digits "
                       u8"(\"0000F\") "
                       u8"were read. As the escape sequence is incomplete, it "
                       u8"cannot be "
                       u8"decoded, and the function was terminated."
                     : u8"The 6th to 12th code units ([0x0000005C, 0x00000055, "
                       u8"0x00000030, 0x00000030, 0x00000030, 0x00000030, "
                       u8"0x00000046]) "
                       u8"in the UTF-32 input (\"hello\\\\U0000F\") passed to the "
                       u8"function form the start of the escape sequence '\\U', "
                       u8"which "
                       u8"must be followed by exactly eight hexadecimal digits. "
                       u8"However, "
                       u8"the input ended after only five hexadecimal digits "
                       u8"(\"0000F\") "
                       u8"were read. As the escape sequence is incomplete, it "
                       u8"cannot be "
                       u8"decoded, and the function was terminated.", false,
                 true, true,
                 true },
                { U"hello\\xF☺",
                 mk_fmt_invalid_hex_digit(
                     5, U'☺', 1, 2, "", input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th to 9th code units ([0x0000005C, 0x00000078, "
                       u8"0x00000046, 0x0000263A]) in the UTF-32 input "
                       u8"(\"hello\\\\xF☺\", encoded using wchar_t) passed to the "
                       u8"function form the start "
                       u8"of "
                       u8"the escape sequence '\\x', which must be followed by "
                       u8"exactly "
                       u8"two hexadecimal digits. However, after one hexadecimal "
                       u8"digit "
                       u8"(\"F\") was read, the next character, U+263A ('☺'), is "
                       u8"not a "
                       u8"hexadecimal digit — hexadecimal digits must be "
                       u8"inclusively "
                       u8"between '0' and '9', 'a' and 'f', or 'A' and 'F'. As the "
                       u8"escape sequence is invalid, it cannot be decoded, and "
                       u8"the "
                       u8"function was terminated."
                     : u8"The 6th to 9th code units ([0x0000005C, 0x00000078, "
                       u8"0x00000046, 0x0000263A]) in the UTF-32 input "
                       u8"(\"hello\\\\xF☺\") passed to the function form the start "
                       u8"of "
                       u8"the escape sequence '\\x', which must be followed by "
                       u8"exactly "
                       u8"two hexadecimal digits. However, after one hexadecimal "
                       u8"digit "
                       u8"(\"F\") was read, the next character, U+263A ('☺'), is "
                       u8"not a "
                       u8"hexadecimal digit — hexadecimal digits must be "
                       u8"inclusively "
                       u8"between '0' and '9', 'a' and 'f', or 'A' and 'F'. As the "
                       u8"escape sequence is invalid, it cannot be decoded, and "
                       u8"the "
                       u8"function was terminated.", true,
                 true, true,
                 true },
                { U"hello\\xFg",
                 mk_fmt_invalid_hex_digit(
                     5, U'g', 1, 2, "", input_type, output_type
                 ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th to 9th code units ([0x0000005C, 0x00000078, "
                       u8"0x00000046, 0x00000067]) in the UTF-32 input "
                       u8"(\"hello\\\\xFg\", encoded using wchar_t) passed to the "
                       u8"function form the start "
                       u8"of "
                       u8"the escape sequence '\\x', which must be followed by "
                       u8"exactly "
                       u8"two hexadecimal digits. However, after one hexadecimal "
                       u8"digit "
                       u8"(\"F\") was read, the next character, U+0067 ('g'), is "
                       u8"not a "
                       u8"hexadecimal digit — hexadecimal digits must be "
                       u8"inclusively "
                       u8"between '0' and '9', 'a' and 'f', or 'A' and 'F'. As the "
                       u8"escape sequence is invalid, it cannot be decoded, and "
                       u8"the "
                       u8"function was terminated."
                     : u8"The 6th to 9th code units ([0x0000005C, 0x00000078, "
                       u8"0x00000046, 0x00000067]) in the UTF-32 input "
                       u8"(\"hello\\\\xFg\") passed to the function form the start "
                       u8"of "
                       u8"the escape sequence '\\x', which must be followed by "
                       u8"exactly "
                       u8"two hexadecimal digits. However, after one hexadecimal "
                       u8"digit "
                       u8"(\"F\") was read, the next character, U+0067 ('g'), is "
                       u8"not a "
                       u8"hexadecimal digit — hexadecimal digits must be "
                       u8"inclusively "
                       u8"between '0' and '9', 'a' and 'f', or 'A' and 'F'. As the "
                       u8"escape sequence is invalid, it cannot be decoded, and "
                       u8"the "
                       u8"function was terminated.", true,
                 true, true,
                 true },
                { U"hello\\U00110000",
                 mk_fmt_invalid_unicode_after_conversion(
                         5, 8,
                 static_cast<char32_t>(0x11'0000),
                 "00110000", input_type,
                 output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? u8"The 6th to 15th code units ([0x0000005C, 0x00000055, "
                       u8"0x00000030, 0x00000030, 0x00000031, 0x00000031, "
                       u8"0x00000030, "
                       u8"0x00000030, 0x00000030, 0x00000030]) in the UTF-32 input "
                       u8"(\"hello\\\\U00110000\", encoded using wchar_t) passed "
                       u8"to "
                       u8"the function form the "
                       u8"escape sequence '\\U00110000', which encodes the value "
                       u8"U+110000. However, the output type is UTF-8, which can "
                       u8"only "
                       u8"encode values inclusively between U+0000 and U+10FFFF. "
                       u8"As "
                       u8"U+110000 falls outside this range, it cannot be encoded "
                       u8"as "
                       u8"UTF-8, and the function was terminated."
                     : u8"The 6th to 15th code units ([0x0000005C, 0x00000055, "
                       u8"0x00000030, 0x00000030, 0x00000031, 0x00000031, "
                       u8"0x00000030, "
                       u8"0x00000030, 0x00000030, 0x00000030]) in the UTF-32 input "
                       u8"(\"hello\\\\U00110000\") passed to the function form the "
                       u8"escape sequence '\\U00110000', which encodes the value "
                       u8"U+110000. However, the output type is UTF-8, which can "
                       u8"only "
                       u8"encode values inclusively between U+0000 and U+10FFFF. "
                       u8"As "
                       u8"U+110000 falls outside this range, it cannot be encoded "
                       u8"as "
                       u8"UTF-8, and the function was terminated.", false,
                 true, false,
                 false },
                { U"hello\\U00110000",
                 mk_fmt_invalid_unicode_after_conversion(
                         5, 8,
                 static_cast<char32_t>(0x11'0000),
                 "00110000", input_type,
                 output_type
                     ), (same_as<wchar_t, InputChar>)
                     ? output_type == character_type_enum::utf16
                           ? u8"The 6th to 15th code units ([0x0000005C, "
                             u8"0x00000055, "
                             u8"0x00000030, 0x00000030, 0x00000031, 0x00000031, "
                             u8"0x00000030, 0x00000030, 0x00000030, 0x00000030]) "
                             u8"in the "
                             u8"UTF-32 input (\"hello\\\\U00110000\", encoded "
                             u8"using "
                             u8"wchar_t) passed to the "
                             u8"function form the escape sequence '\\U00110000', "
                             u8"which "
                             u8"encodes the value U+110000. However, the output "
                             u8"type is "
                             u8"UTF-16, which can only encode values inclusively "
                             u8"between "
                             u8"U+0000 and U+10FFFF. As U+110000 falls outside "
                             u8"this "
                             u8"range, it cannot be encoded as UTF-16, and the "
                             u8"function "
                             u8"was terminated."
                           : u8"The 6th to 15th code units ([0x0000005C, "
                             u8"0x00000055, "
                             u8"0x00000030, 0x00000030, 0x00000031, 0x00000031, "
                             u8"0x00000030, 0x00000030, 0x00000030, 0x00000030]) "
                             u8"in the "
                             u8"UTF-32 input (\"hello\\\\U00110000\", encoded "
                             u8"using "
                             u8"wchar_t) passed to "
                             u8"the "
                             u8"function form the escape sequence '\\U00110000', "
                             u8"which "
                             u8"encodes the value U+110000. However, the output "
                             u8"type is "
                             u8"UTF-16 (encoded as wchar_t), which can only encode "
                             u8"values inclusively between U+0000 and U+10FFFF. As "
                             u8"U+110000 falls outside this range, it cannot be "
                             u8"encoded "
                             u8"as UTF-16, and the function was terminated."
                 : output_type == character_type_enum::utf16
                     ? u8"The 6th to 15th code units ([0x0000005C, 0x00000055, "
                       u8"0x00000030, 0x00000030, 0x00000031, 0x00000031, "
                       u8"0x00000030, 0x00000030, 0x00000030, 0x00000030]) in the "
                       u8"UTF-32 input (\"hello\\\\U00110000\") passed to the "
                       u8"function form the escape sequence '\\U00110000', which "
                       u8"encodes the value U+110000. However, the output type is "
                       u8"UTF-16, which can only encode values inclusively between "
                       u8"U+0000 and U+10FFFF. As U+110000 falls outside this "
                       u8"range, it cannot be encoded as UTF-16, and the function "
                       u8"was terminated."
                     : u8"The 6th to 15th code units ([0x0000005C, 0x00000055, "
                       u8"0x00000030, 0x00000030, 0x00000031, 0x00000031, "
                       u8"0x00000030, 0x00000030, 0x00000030, 0x00000030]) in the "
                       u8"UTF-32 input (\"hello\\\\U00110000\") passed to the "
                       u8"function form the escape sequence '\\U00110000', which "
                       u8"encodes the value U+110000. However, the output type is "
                       u8"UTF-16 (encoded as wchar_t), which can only encode "
                       u8"values inclusively between U+0000 and U+10FFFF. As "
                       u8"U+110000 falls outside this range, it cannot be encoded "
                       u8"as UTF-16, and the function was terminated.", false,
                 false, true,
                 false },
        };
        vector<tuple<
            basic_string<InputChar>,
            from_formatted_string_error,
            u8string,
            bool,
            bool,
            bool,
            bool>>
            rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [unicode_str, error_obj, u8str, is_ascii, is_char8, is_char16, is_char32] :
                list_arg)
            {
                rv.push_back(make_tuple(
                    spl_convert<InputChar>(unicode_str),
                    error_obj,
                    u8str,
                    is_ascii,
                    is_char8,
                    is_char16,
                    is_char32
                ));
            }
        };
        if constexpr (same_as<char8_t, InputChar>)
        {
            fill_vector_func(input_output_pairs_u8);
        }
        else if constexpr (same_as<char16_t, InputChar>)
        {
            fill_vector_func(input_output_pairs_u16);
        }
        else if constexpr (same_as<char32_t, InputChar>)
        {
            fill_vector_func(input_output_pairs_u32);
        }
        else if constexpr (same_as<wchar_t, InputChar>)
        {
            if constexpr (sizeof(InputChar) == 2)
            {
                fill_vector_func(input_output_pairs_u16);
            }
            else if constexpr (sizeof(InputChar) == 4)
            {
                fill_vector_func(input_output_pairs_u32);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "from_formatted_unicode_string correct for incorrect char8_t arguments",
    "[from_formatted_unicode_string]"
)
{
    using namespace unicode_bridge;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    test_from_formatted_errors<char8_t>(
        get_invalid_from_formatted_unicode_string_data<char8_t, char8_t>()
    );
    test_from_formatted_errors<char16_t>(
        get_invalid_from_formatted_unicode_string_data<char8_t, char16_t>()
    );
    test_from_formatted_errors<char32_t>(
        get_invalid_from_formatted_unicode_string_data<char8_t, char32_t>()
    );
    test_from_formatted_errors<wchar_t>(
        get_invalid_from_formatted_unicode_string_data<char8_t, wchar_t>()
    );
    test_from_formatted_errors<char>(
        get_invalid_from_formatted_unicode_string_data<char8_t, char>()
    );
}

TEST_CASE(
    "from_formatted_unicode_string correct for incorrect char16_t arguments",
    "[from_formatted_unicode_string]"
)
{
    using namespace unicode_bridge;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    test_from_formatted_errors<char8_t>(
        get_invalid_from_formatted_unicode_string_data<char16_t, char8_t>()
    );
    test_from_formatted_errors<char16_t>(
        get_invalid_from_formatted_unicode_string_data<char16_t, char16_t>()
    );
    test_from_formatted_errors<char32_t>(
        get_invalid_from_formatted_unicode_string_data<char16_t, char32_t>()
    );
    test_from_formatted_errors<wchar_t>(
        get_invalid_from_formatted_unicode_string_data<char16_t, wchar_t>()
    );
    test_from_formatted_errors<char>(
        get_invalid_from_formatted_unicode_string_data<char16_t, char>()
    );
}

TEST_CASE(
    "from_formatted_unicode_string correct for incorrect char32_t arguments",
    "[from_formatted_unicode_string]"
)
{
    using namespace unicode_bridge;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    test_from_formatted_errors<char8_t>(
        get_invalid_from_formatted_unicode_string_data<char32_t, char8_t>()
    );
    test_from_formatted_errors<char16_t>(
        get_invalid_from_formatted_unicode_string_data<char32_t, char16_t>()
    );
    test_from_formatted_errors<char32_t>(
        get_invalid_from_formatted_unicode_string_data<char32_t, char32_t>()
    );
    test_from_formatted_errors<wchar_t>(
        get_invalid_from_formatted_unicode_string_data<char32_t, wchar_t>()
    );
    test_from_formatted_errors<char>(
        get_invalid_from_formatted_unicode_string_data<char32_t, char>()
    );
}

TEST_CASE(
    "from_formatted_unicode_string correct for incorrect wchar_t arguments",
    "[from_formatted_unicode_string]"
)
{
    using namespace unicode_bridge;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    test_from_formatted_errors<char8_t>(
        get_invalid_from_formatted_unicode_string_data<wchar_t, char8_t>()
    );
    test_from_formatted_errors<char16_t>(
        get_invalid_from_formatted_unicode_string_data<wchar_t, char16_t>()
    );
    test_from_formatted_errors<char32_t>(
        get_invalid_from_formatted_unicode_string_data<wchar_t, char32_t>()
    );
    test_from_formatted_errors<wchar_t>(
        get_invalid_from_formatted_unicode_string_data<wchar_t, wchar_t>()
    );
    test_from_formatted_errors<char>(
        get_invalid_from_formatted_unicode_string_data<wchar_t, char>()
    );
}

TEST_CASE(
    "next_formatted_unicode_char reports end_of_input for an empty range",
    "[next_formatted_unicode_char]"
)
{
    using namespace unicode_bridge;
    using namespace std;
    const string expected = unchecked_ascii_cast<char>(
        u8"The current iterator passed to the function was equal to the end "
        u8"iterator — signifying that there were no more code units to read, "
        u8"and the function was terminated."
    );

    auto check
        = [&]<typename OutputChar, typename CharT>(
            const basic_string<CharT>&input_arg, const size_t offset_arg
            )
    {
        INFO(
            "CharT = " << typeid(CharT).name()
            << ", OutputChar = " << typeid(OutputChar).name()
            << ", offset = " << offset_arg
        );
        const basic_string_view<CharT> sv(input_arg);
        const auto                     it = sv.begin() + offset_arg;

        // Error-returning version.
        auto res = next_formatted_unicode_char<OutputChar>(it, sv.end());
        REQUIRE_FALSE(res.has_value());
        CHECK(
            res.error().error_code
            == from_formatted_string_error::error_code_enum::end_of_input
        );
        CHECK(unchecked_ascii_cast<char>(res.error().message()) == expected);
        CHECK(unchecked_ascii_cast<char>(res.error().message(it, sv.end())) == expected);

        // Optional-returning version agrees.
        CHECK_FALSE(
            to_optional(next_formatted_unicode_char<OutputChar>(it, sv.end()))
            .has_value()
        );
    };

    // Empty input, and an iterator already at the end of a non-empty input.
    auto check_all_outputs
        = [&]<typename CharT>(
            const basic_string<CharT>&input_arg, const size_t offset_arg
            )
    {
        check.template operator() < char > (input_arg, offset_arg);
        check.template operator() < char8_t > (input_arg, offset_arg);
        check.template operator() < char16_t > (input_arg, offset_arg);
        check.template operator() < char32_t > (input_arg, offset_arg);
        check.template operator() < wchar_t > (input_arg, offset_arg);
    };
    check_all_outputs(u8string(), 0);
    check_all_outputs(u8string(u8"hello"), 5);
    check_all_outputs(u16string(), 0);
    check_all_outputs(u16string(u"hello"), 5);
    check_all_outputs(u32string(), 0);
    check_all_outputs(u32string(U"hello"), 5);
}

namespace unicode_bridge_testing
{
    template <typename T, typename U, typename V>
    inline void
        test_errors(
            const std::vector<std::tuple<
            T,
            std::basic_string<U>,
            std::optional<std::basic_string<V>>>>&input_output_pairs_arg
        )
    {
        using namespace std;
        for (auto&& [error, expected_msg, input_msg] : input_output_pairs_arg)
        {
            const optional<basic_string_view<V>> vi = input_msg;
            u8string                             result
                = vi.has_value() ? error.message(vi.value()) : error.message();
            if (result != expected_msg)
            {
                INFO(
                    "error.message() = \""
                    << convert_unicode_to_string(result) << "\", expected_msg = \""
                    << convert_unicode_to_string(expected_msg) << "\""
                );
                REQUIRE(result == expected_msg);
            }
            REQUIRE(result == expected_msg);
        }
    }
} // namespace unicode_bridge_testing

namespace unicode_bridge_test_cases
{
    template <typename CharT>
    std::vector<std::tuple<
        unicode_bridge::unicode_conversion_error,
        std::u8string,
        std::optional<std::basic_string<CharT>>>>
        get_unicode_conversion_error_message()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge::internal;
        using namespace unicode_bridge_testing;
        vector<tuple<unicode_conversion_error, u8string, optional<u8string>>>
            u8_input_output_pairs = {
                { unicode_conversion_error{ .detail = mk_invalid_leading_byte(char8_t(0xF8)), .character_index = 10, .partial_output_size = 0 }, u8"The 11th code unit (0xF8) in the UTF-8 input "
                 u8"passed to the function was found to be an invalid leading "
                 u8"byte. A valid leading "
                 u8"byte must "
                 u8"be inclusively within one of the following ranges: 0x00 to "
                 u8"0x7F "
                 u8"(single-byte sequence), 0xC0 to 0xDF (two-byte sequence), "
                 u8"0xE0 "
                 u8"to 0xEF (three-byte sequence), or 0xF0 to 0xF7 (four-byte "
                 u8"sequence). As 0xF8 falls outside all of these ranges, it "
                 u8"cannot "
                 u8"begin a sequence representing a valid Unicode scalar "
                 u8"value, and the function was terminated.", std::nullopt },
                { unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xC2), u8'\0', u8'\0', u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_2_found_1
                     ), .character_index = 0, .partial_output_size = 0 }, u8"The 1st code unit (0xC2) in the UTF-8 input (\"A very "
                 u8"lo...\") "
                 u8"passed to "
                 u8"the function was found to be a valid "
                 u8"leading byte, indicating the "
                 u8"start of a two-byte "
                 u8"sequence. However, the input "
                 u8"ended after the first code unit "
                 u8"— one continuation byte was "
                 u8"expected but was not present. As "
                 u8"the sequence is incomplete, it cannot represent a valid "
                 u8"Unicode "
                 u8"scalar value, and the function was terminated.", u8"A very long string that will be cut off at the end" },
                { unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xE2), u8'\0', u8'\0', u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_3_found_1
                     ), .character_index = 17, .partial_output_size = 0 }, u8"The 18th code unit (0xE2) in the UTF-8 input (\"... the "
                 u8"start\") "
                 u8"passed to "
                 u8"the function was found to be a valid "
                 u8"leading byte, indicating the start of a three-byte "
                 u8"sequence. However, the input ended after the first code "
                 u8"unit — "
                 u8"two "
                 u8"continuation bytes were expected but none were present. As "
                 u8"the "
                 u8"sequence is incomplete, it cannot represent a valid "
                 u8"Unicode "
                 u8"scalar "
                 u8"value, and the function was terminated.", u8"Cutoff at the start" },
                { unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xE2), u8'\0', u8'\0', u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_4_found_1
                     ), .character_index = 14, .partial_output_size = 0 }, u8"The 15th code unit (0xE2) in the UTF-8 input (\"...    in "
                 u8"the "
                 u8"middle...\") "
                 u8"passed to "
                 u8"the function was found to be a valid "
                 u8"leading byte, indicating the start of a four-byte "
                 u8"sequence. However, the input ended after the first code "
                 u8"unit — "
                 u8"three "
                 u8"continuation bytes were expected but none were present. As "
                 u8"the "
                 u8"sequence is incomplete, it cannot represent a valid "
                 u8"Unicode "
                 u8"scalar "
                 u8"value, and the function was terminated.", u8"Cutoff    in the middle       but nowhere else" },
                { unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x80),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_3_found_2
                     ), .character_index = 8, .partial_output_size = 0 }, u8"The 9th and 10th code units ([0xE2, 0x80]) in the UTF-8 "
                 u8"input "
                 u8"(\"maximum size12345\") "
                 u8"passed to the function form the start of a "
                 u8"three-byte sequence. However, the input ended after the "
                 u8"second "
                 u8"code unit — one further continuation byte was expected but "
                 u8"was "
                 u8"not "
                 u8"present. As the sequence is incomplete, it cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"maximum size12345" },
                { unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          u8'\0',
                          u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_4_found_2
                     ), .character_index = 8, .partial_output_size = 0 }, u8"The 9th and 10th code units ([0xF0, 0x90]) in the UTF-8 "
                 u8"input "
                 u8"(\"maximum sizé12345\") "
                 u8"passed to the function form the start of a "
                 u8"four-byte sequence. However, the input ended after the "
                 u8"second "
                 u8"code unit — two further continuation bytes were expected "
                 u8"but "
                 u8"none "
                 u8"were present. As the sequence is incomplete, it cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"maximum sizé12345" },
                { unicode_conversion_error{ .detail = mk_truncated_sequence(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x90),
                          static_cast<char8_t>(0x80),
                          u8'\0' },
                 forward_scan_unicode_error::truncated_sequence_sub_error::
                             expected_4_found_3
                     ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 13th code units ([0xF0, 0x90, 0x80]) in the "
                 u8"UTF-8 input (\"éééééééééééééé...\") passed to the function "
                 u8"form the start of a four-byte sequence. However, the input "
                 u8"ended after the third code unit — one further continuation "
                 u8"byte was expected but was not present. As the sequence is "
                 u8"incomplete, it cannot represent a valid Unicode scalar "
                 u8"value, "
                 u8"and the function was terminated.", u8"ééééééééééééééffff" },
            // For above case: 10-12 is 3 bytes. the 1 byte after that is
            // the 1st element, then 7 chars after.
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xC2),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x00),
                      u8'\0' },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_2_invalid_indexes_1
                 ), .character_index = 20, .partial_output_size = 0 }, u8"The 21st and 22nd code units ([0xC2, 0x20]) in the UTF-8 "
             u8"input "
             u8"(\"...ééééééééééééééééé...\") "
             u8"passed to the function form the start of a "
             u8"two-byte sequence. The second code unit (0x20) was "
             u8"expected to "
             u8"be "
             u8"a continuation byte, but was not — a valid continuation "
             u8"byte "
             u8"must "
             u8"be inclusively between 0x80 and 0xBF. As 0x20 falls "
             u8"outside "
             u8"this "
             u8"range, the sequence cannot represent a valid Unicode "
             u8"scalar "
             u8"value, and the function was terminated.", u8"éééééééééééééééééééééééééé" },
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xE2),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x80),
                      u8'\0' },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_3_invalid_indexes_1
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 13th code units ([0xE2, 0x20, 0x80]) in the "
             u8"UTF-8 input "
             u8"(\"... \\xE2\\x80 \\xE2\\x80 hello\") passed "
             u8"to the function form "
             u8"the start of a three-byte sequence. The second code unit "
             u8"(0x20) "
             u8"was expected to be a continuation byte, but was not — a "
             u8"valid "
             u8"continuation byte must be inclusively between 0x80 and "
             u8"0xBF. "
             u8"As "
             u8"0x20 falls outside this range, the sequence cannot "
             u8"represent a "
             u8"valid Unicode scalar value, and the function was "
             u8"terminated.", mk_unicode<char8_t>(
                 { 0xE2, 0x80, 0x20, 0xE2, 0x80, 0x20, 0xE2, 0x80, 0x20 },
             u8"hello"
             ) },
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xE2),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x20),
                      u8'\0' },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_3_invalid_indexes_2
                 ), .character_index = 0, .partial_output_size = 0 }, u8"The 1st to 3rd code units ([0xE2, 0x80, 0x20]) in the "
             u8"UTF-8 input (\"hello\\xE2\\x80 \\xE2\\x80 ...\") passed to "
             u8"the "
             u8"function form "
             u8"the start of a three-byte sequence. The third code unit "
             u8"(0x20) "
             u8"was "
             u8"expected to be a continuation byte, but was not — a valid "
             u8"continuation byte must be inclusively between 0x80 and "
             u8"0xBF. "
             u8"As "
             u8"0x20 falls outside this range, the sequence cannot "
             u8"represent a "
             u8"valid Unicode scalar value, and the function was "
             u8"terminated.", u8string(u8"hello")
                 + mk_unicode<char8_t>(
                     { 0xE2, 0x80, 0x20, 0xE2, 0x80, 0x20, 0xE2, 0x80, 0x20 }
                 ) },
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xE2),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x21),
                      u8'\0' },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_3_invalid_indexes_1_2
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 13th code units ([0xE2, 0x20, 0x21]) in the "
             u8"UTF-8 input (\"...\\xC3 superb owls hello\") passed to the "
             u8"function form "
             u8"the start of a three-byte sequence. The second and third "
             u8"code "
             u8"units (0x20 and 0x21) were expected to be continuation "
             u8"bytes, "
             u8"but "
             u8"were not — a valid "
             u8"continuation byte must be inclusively between 0x80 and "
             u8"0xBF. "
             u8"As "
             u8"both are outside this range, the sequence cannot represent "
             u8"a "
             u8"valid "
             u8"Unicode scalar value, and the function was terminated.", mk_unicode<char8_t>(
                 { 0xC3, 0x20, 0xC3, 0x20 }, u8"superb owls hello"
             ) },
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_1
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF0, 0x20, 0x80, "
             u8"0x80]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form the start of a four-byte sequence. The "
             u8"second "
             u8"code "
             u8"unit (0x20) was expected to be a continuation byte, but "
             u8"was "
             u8"not — "
             u8"a valid "
             u8"continuation byte must be inclusively between 0x80 and "
             u8"0xBF. "
             u8"As "
             u8"0x20 falls outside this range, the sequence cannot "
             u8"represent a "
             u8"valid Unicode scalar value, and the function was "
             u8"terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x90),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x80) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_2
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF0, 0x90, 0x20, "
             u8"0x80]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form the start of a four-byte sequence. The third "
             u8"code "
             u8"unit (0x20) was expected to be a continuation byte, but "
             u8"was "
             u8"not — "
             u8"a valid "
             u8"continuation byte must be inclusively between 0x80 and "
             u8"0xBF. "
             u8"As "
             u8"0x20 falls outside this range, the sequence cannot "
             u8"represent a "
             u8"valid Unicode scalar value, and the function was "
             u8"terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x90),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x20) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_3
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF0, 0x90, 0x80, "
             u8"0x20]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form the start of a four-byte sequence. The "
             u8"fourth "
             u8"code "
             u8"unit (0x20) was expected to be a continuation byte, but "
             u8"was "
             u8"not — "
             u8"a valid continuation byte must be inclusively between 0x80 "
             u8"and "
             u8"0xBF. As 0x20 falls outside this range, the sequence "
             u8"cannot "
             u8"represent a valid Unicode scalar value, and the function "
             u8"was "
             u8"terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x21),
                      static_cast<char8_t>(0x80) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_1_2
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF0, 0x20, 0x21, "
             u8"0x80]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form the start of a four-byte sequence. The "
             u8"second "
             u8"and "
             u8"third code units (0x20 and 0x21) were expected to be "
             u8"continuation "
             u8"bytes, but were not — a valid "
             u8"continuation byte must be inclusively between 0x80 and "
             u8"0xBF. "
             u8"As "
             u8"both are outside this range, the sequence cannot represent "
             u8"a "
             u8"valid "
             u8"Unicode scalar value, and the function was terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x90),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x21) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_2_3
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF0, 0x90, 0x20, "
             u8"0x21]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form the start of a four-byte sequence. The third "
             u8"and "
             u8"fourth code units (0x20 and 0x21) were expected to be "
             u8"continuation "
             u8"bytes, but were not — a valid "
             u8"continuation byte must be inclusively between 0x80 and "
             u8"0xBF. "
             u8"As "
             u8"both are outside this range, the sequence cannot represent "
             u8"a "
             u8"valid "
             u8"Unicode scalar value, and the function was terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x21) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_1_3
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF0, 0x20, 0x80, "
             u8"0x21]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form the start of a four-byte sequence. The "
             u8"second "
             u8"and "
             u8"fourth code units (0x20 and 0x21) were expected to be "
             u8"continuation "
             u8"bytes, but were not — a valid "
             u8"continuation byte must be inclusively between 0x80 and "
             u8"0xBF. "
             u8"As "
             u8"both are outside this range, the sequence cannot represent "
             u8"a "
             u8"valid "
             u8"Unicode scalar value, and the function was terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_invalid_continuation_byte(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x20),
                      static_cast<char8_t>(0x21),
                      static_cast<char8_t>(0x22) },
             forward_scan_unicode_error::
                         invalid_continuation_byte_sub_error::
                             size_4_invalid_indexes_1_2_3
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF0, 0x20, 0x21, "
             u8"0x22]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form the start of a four-byte sequence. The "
             u8"second, "
             u8"third and fourth code units (0x20, 0x21 and 0x22) were "
             u8"expected to "
             u8"be continuation bytes, but were not — a valid "
             u8"continuation byte must be inclusively between 0x80 and "
             u8"0xBF. "
             u8"As "
             u8"all three are "
             u8"outside "
             u8"this range, the sequence cannot represent a valid Unicode "
             u8"scalar "
             u8"value, and the function was terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_overlong_encoding(
                     { static_cast<char8_t>(0xC0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
             2, static_cast<char32_t>(0x0)
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th and 12th code units ([0xC0, 0x80]) in the UTF-8 "
             u8"input "
             u8"(\"<string>\") "
             u8"passed to the function form a two-byte "
             u8"sequence encoding U+0000. This is an overlong encoding — "
             u8"U+0000 can be represented using a single byte (0x00), "
             u8"which is "
             u8"the "
             u8"shortest valid UTF-8 representation. The UTF-8 standard "
             u8"requires "
             u8"that code points are always encoded using the shortest "
             u8"possible "
             u8"sequence. As this requirement is not met, the sequence "
             u8"does "
             u8"not "
             u8"represent a valid Unicode scalar value, and the function "
             u8"was "
             u8"terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_overlong_encoding(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
             3, static_cast<char32_t>(0x0)
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 13th code units ([0xE0, 0x80, 0x80]) in the "
             u8"UTF-8 input (\"<string>\") passed to the function form a "
             u8"three-byte sequence encoding U+0000. This is an overlong "
             u8"encoding — U+0000 can be represented using a single byte "
             u8"(0x00), "
             u8"which is the shortest valid UTF-8 representation. The "
             u8"UTF-8 "
             u8"standard requires that code points are always encoded "
             u8"using "
             u8"the "
             u8"shortest possible sequence. As this requirement is not "
             u8"met, "
             u8"the "
             u8"sequence does not represent a valid Unicode scalar "
             u8"value, and the function was terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_overlong_encoding(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x9F),
                      static_cast<char8_t>(0xBF),
                      static_cast<char8_t>(0x00) },
             3, static_cast<char32_t>(0x7FF)
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 13th code units ([0xE0, 0x9F, 0xBF]) in the "
             u8"UTF"
             u8"-8 input (\"<string>\") passed to the function form a "
             u8"three-byte sequence encoding U+07FF. This is an overlong "
             u8"encoding — U+07FF can be represented using two bytes "
             u8"([0xDF, "
             u8"0xBF]), which is the shortest valid UTF-8 representation. "
             u8"The "
             u8"UTF"
             u8"-8 standard requires that code points are always encoded "
             u8"using "
             u8"the shortest possible sequence. As this requirement is not "
             u8"met, "
             u8"the sequence does not represent a valid Unicode scalar "
             u8"value, and the function was terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_overlong_encoding(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
             4, static_cast<char32_t>(0x0)
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF0, 0x80, 0x80, "
             u8"0x80]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form a four-byte sequence encoding U+0000. This "
             u8"is an overlong encoding — U+0000 can be represented using "
             u8"a "
             u8"single "
             u8"byte (0x00), which is the shortest valid UTF-8 "
             u8"representation. "
             u8"The "
             u8"UTF-8 standard requires that code points are always "
             u8"encoded "
             u8"using "
             u8"the shortest possible sequence. As this requirement is not "
             u8"met, "
             u8"the sequence does not represent a valid Unicode scalar "
             u8"value, and the function was terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_overlong_encoding(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0xBF) },
             4, static_cast<char32_t>(0x3F)
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF0, 0x80, 0x80, "
             u8"0xBF]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form a four-byte sequence encoding U+003F. This "
             u8"is an overlong encoding — U+003F can be represented using "
             u8"a "
             u8"single "
             u8"byte (0x3F), which is the shortest valid UTF-8 "
             u8"representation. "
             u8"The "
             u8"UTF-8 standard requires that code points are always "
             u8"encoded "
             u8"using "
             u8"the shortest possible sequence. As this requirement is not "
             u8"met, "
             u8"the sequence does not represent a valid Unicode scalar "
             u8"value, and the function was terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_overlong_encoding(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0xBF),
                      static_cast<char8_t>(0xBF) },
             4, static_cast<char32_t>(0x0FFF)
                 ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF0, 0x80, 0xBF, "
             u8"0xBF]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form a four-byte sequence encoding U+0FFF. "
             u8"This is an overlong encoding — U+0FFF can be represented "
             u8"using "
             u8"three bytes ([0xE0, 0xBF, 0xBF]), which is the shortest "
             u8"valid "
             u8"UTF-8 representation. The UTF-8 standard requires that "
             u8"code "
             u8"points "
             u8"are always encoded using the shortest possible sequence. "
             u8"As "
             u8"this "
             u8"requirement is not met, the sequence does not represent a "
             u8"valid "
             u8"Unicode scalar value, and the function was terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xED),
                          static_cast<char8_t>(0xA0),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x00) },
             3, static_cast<char32_t>(0xD800)
                     ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 13th code units ([0xED, 0xA0, 0x80]) in the "
             u8"UTF-8 input (\"<string>\") passed to the function form a "
             u8"three-byte sequence encoding U+D800. However, U+D800 falls "
             u8"outside "
             u8"the valid Unicode range — valid Unicode scalar values must "
             u8"be "
             u8"inclusively between U+0000 and U+10FFFF, excluding the "
             u8"surrogate "
             u8"range U+D800 to U+DFFF. As U+D800 falls within the "
             u8"surrogate "
             u8"range, it cannot represent a valid Unicode scalar value, "
             u8"and "
             u8"the "
             u8"function was terminated.", u8"<string>" },
            { unicode_conversion_error{ .detail = mk_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xF4),
                          static_cast<char8_t>(0x90),
                          static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x80) },
             4, static_cast<char32_t>(0x11'0000)
                     ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th to 14th code units ([0xF4, 0x90, 0x80, "
             u8"0x80]) in the UTF-8 input (\"<string>\") passed to the "
             u8"function form a four-byte sequence encoding U+110000. "
             u8"However, U+110000 falls outside the valid Unicode range — "
             u8"valid "
             u8"Unicode scalar values must be inclusively between U+0000 "
             u8"and "
             u8"U+10FFFF, excluding the surrogate range U+D800 to U+DFFF. "
             u8"As "
             u8"U+110000 exceeds the maximum valid codepoint, it cannot "
             u8"represent "
             u8"a valid Unicode scalar value, and the function was "
             u8"terminated.", u8"<string>" },
        };
        vector<tuple<unicode_conversion_error, u8string, optional<u16string>>>
            u16_input_output_pairs = {
                { unicode_conversion_error{ .detail = mk_high_surrogate_then_end_of_stream(
                             static_cast<char16_t>(0xD800), false
                         ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th code unit (0xD800) in the UTF-16 input "
                 u8"(\"hello\") "
                 u8"passed to the function is a high surrogate, "
                 u8"indicating the start of a surrogate pair. However, the "
                 u8"input "
                 u8"ended "
                 u8"after this code unit — a low surrogate was expected to "
                 u8"follow "
                 u8"but "
                 u8"was not present. As the surrogate pair is incomplete, it "
                 u8"cannot "
                 u8"represent a valid Unicode scalar value, and the function "
                 u8"was "
                 u8"terminated.", u"hello" },
                { unicode_conversion_error{ .detail = mk_high_surrogate_then_end_of_stream(
                             static_cast<char16_t>(0xD800), true
                         ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th code unit (0xD800) in the UTF-16 input (encoded "
                 u8"using "
                 u8"wchar_t) passed to the function is a high surrogate, "
                 u8"indicating the start of a surrogate pair. However, the "
                 u8"input "
                 u8"ended "
                 u8"after this code unit — a low surrogate was expected to "
                 u8"follow "
                 u8"but "
                 u8"was not present. As the surrogate pair is incomplete, it "
                 u8"cannot "
                 u8"represent a valid Unicode scalar value, and the function "
                 u8"was "
                 u8"terminated.", std::nullopt },
                { unicode_conversion_error{ .detail = mk_high_surrogate_not_followed_by_low_surrogate(
                             static_cast<char16_t>(0xDBFF),
                 static_cast<char16_t>(0xD800),
                 false
                         ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th and 12th code units ([0xDBFF, 0xD800]) in the "
                 u8"UTF-16 "
                 u8"input (\"\\uD800\") passed to the function form the "
                 u8"start of a surrogate pair. The first code unit (0xDBFF) is "
                 u8"a "
                 u8"high "
                 u8"surrogate, which must be followed by a low surrogate "
                 u8"inclusively "
                 u8"between 0xDC00 and 0xDFFF. However, the second code unit "
                 u8"(0xD800) "
                 u8"falls outside this range, and therefore the two code units "
                 u8"cannot "
                 u8"represent a valid Unicode scalar value, and the function "
                 u8"was "
                 u8"terminated.", mk_unicode<char16_t>({ 0xD800 }) },
                { unicode_conversion_error{ .detail = mk_high_surrogate_not_followed_by_low_surrogate(
                             static_cast<char16_t>(0xDBFF),
                 static_cast<char16_t>(0xD800),
                 true
                         ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th and 12th code units ([0xDBFF, 0xD800]) in the "
                 u8"UTF-16 "
                 u8"input (\"<string>\", encoded using wchar_t) passed to "
                 u8"the "
                 u8"function form the "
                 u8"start of a surrogate pair. The first code unit (0xDBFF) is "
                 u8"a "
                 u8"high "
                 u8"surrogate, which must be followed by a low surrogate "
                 u8"inclusively "
                 u8"between 0xDC00 and 0xDFFF. However, the second code unit "
                 u8"(0xD800) "
                 u8"falls outside this range, and therefore the two code units "
                 u8"cannot "
                 u8"represent a valid Unicode scalar value, and the function "
                 u8"was "
                 u8"terminated.", u"<string>" },
                { unicode_conversion_error{ .detail = mk_unexpected_low_surrogate(
                         static_cast<char16_t>(0xDC00), false
                     ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th code unit (0xDC00) in the UTF-16 input (\"<"
                 u8"string>\") passed to "
                 u8"the function is a low surrogate. Low "
                 u8"surrogates must always be preceded by a high surrogate "
                 u8"(inclusively between 0xD800 and 0xDBFF) as the second part "
                 u8"of "
                 u8"a "
                 u8"surrogate pair. As this low surrogate appears without a "
                 u8"preceding "
                 u8"high surrogate, it cannot represent a valid Unicode scalar "
                 u8"value, and the function was terminated.", u"<string>" },
                { unicode_conversion_error{ .detail = mk_unexpected_low_surrogate(
                         static_cast<char16_t>(0xDC00), true
                     ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th code unit (0xDC00) in the UTF-16 input (\"<"
                 u8"string>\", encoded using "
                 u8"wchar_t) passed to the function is a low "
                 u8"surrogate. Low surrogates must always be preceded by a "
                 u8"high "
                 u8"surrogate (inclusively between 0xD800 and 0xDBFF) as the "
                 u8"second "
                 u8"part of a surrogate pair. As this low surrogate appears "
                 u8"without a "
                 u8"preceding high surrogate, it cannot represent a valid "
                 u8"Unicode "
                 u8"scalar value, and the function was terminated.", u"<string>" },
        };
        vector<tuple<unicode_conversion_error, u8string, optional<u32string>>>
            u32_input_output_pairs = {
                { unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0xD800),    false
                     ), .character_index = 10, .partial_output_size = 0 },    u8"The 11th code unit (0xD800) in the UTF-32 input "
                 u8"(\"\\uD800\") "
                 u8"passed to "
                 u8"the function decodes to U+D800. However, "
                 u8"U+D800 falls outside the valid Unicode range — valid "
                 u8"Unicode "
                 u8"scalar "
                 u8"values must be inclusively between U+0000 and U+10FFFF, "
                 u8"excluding "
                 u8"the surrogate range U+D800 to U+DFFF. As U+D800 falls "
                 u8"within "
                 u8"the "
                 u8"surrogate range, it cannot represent a valid Unicode "
                 u8"scalar "
                 u8"value, and the function was terminated.",        mk_unicode<char32_t>({ 0xD800 }) },
                { unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0x11'0000), false
                     ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th code unit (0x110000) in the UTF-32 input (\"<"
                 u8"string>\") passed to "
                 u8"the function decodes to U+110000. However, "
                 u8"U+110000 falls outside the valid Unicode range — valid "
                 u8"Unicode "
                 u8"scalar "
                 u8"values must be inclusively between U+0000 and U+10FFFF, "
                 u8"excluding "
                 u8"the surrogate range U+D800 to U+DFFF. As U+110000 exceeds "
                 u8"the "
                 u8"maximum valid codepoint, it cannot represent a valid "
                 u8"Unicode "
                 u8"scalar "
                 u8"value, and the function was terminated.",     U"<string>" },
                { unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0xD800),    true
                     ), .character_index = 10, .partial_output_size = 0 },    u8"The 11th code unit (0xD800) in the UTF-32 input (\"<"
                 u8"string>\", encoded using "
                 u8"wchar_t) passed to the function decodes to "
                 u8"U+D800. However, U+D800 falls outside the valid Unicode "
                 u8"range "
                 u8"— "
                 u8"valid Unicode scalar values must be inclusively between "
                 u8"U+0000 "
                 u8"and "
                 u8"U+10FFFF, excluding the surrogate range U+D800 to U+DFFF. "
                 u8"As "
                 u8"U+D800 "
                 u8"falls within the surrogate range, it cannot represent a "
                 u8"valid "
                 u8"Unicode "
                 u8"scalar value, and the function was terminated.", U"<string>" },
                { unicode_conversion_error{ .detail = mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0x11'0000), true
                     ), .character_index = 10, .partial_output_size = 0 }, u8"The 11th code unit (0x110000) in the UTF-32 input (\"<"
                 u8"string>\", encoded using "
                 u8"wchar_t) passed to the function decodes to "
                 u8"U+110000. However, U+110000 falls outside the valid "
                 u8"Unicode "
                 u8"range "
                 u8"— "
                 u8"valid Unicode scalar values must be inclusively between "
                 u8"U+0000 "
                 u8"and "
                 u8"U+10FFFF, excluding the surrogate range U+D800 to U+DFFF. "
                 u8"As "
                 u8"U+110000 exceeds the maximum valid codepoint, it cannot "
                 u8"represent "
                 u8"a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.",                                 U"<string>" },
        };
        vector<tuple<
            unicode_conversion_error,
            u8string,
            optional<basic_string<CharT>>>>
            rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [error, output_str, opt_original_str] : list_arg)
            {
                if (opt_original_str.has_value())
                {
                    rv.push_back(make_tuple(
                        error,
                        output_str,
                        make_optional(spl_convert<CharT>(opt_original_str.value()))
                    ));
                }
                else
                {
                    rv.push_back(make_tuple(error, output_str, std::nullopt));
                }
            }
        };
        if constexpr (same_as<char8_t, CharT>)
        {
            fill_vector_func(u8_input_output_pairs);
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            fill_vector_func(u16_input_output_pairs);
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            fill_vector_func(u32_input_output_pairs);
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                fill_vector_func(u16_input_output_pairs);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                fill_vector_func(u32_input_output_pairs);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "unicode_conversion error message tests",
    "[unicode_conversion]"
)
{
    using namespace unicode_bridge;
    using namespace unicode_bridge::internal;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    auto ki = get_unicode_conversion_error_message<char8_t>();
    test_errors(ki);
    auto k2 = get_unicode_conversion_error_message<char16_t>();
    test_errors(k2);
    auto k3 = get_unicode_conversion_error_message<char32_t>();
    test_errors(k3);
    auto k4 = get_unicode_conversion_error_message<wchar_t>();
    test_errors(k4);
}

TEST_CASE(
    "ascii_to_unicode_error error message tests",
    "[ascii_to_unicode_error]"
)
{
    using namespace unicode_bridge;
    using namespace unicode_bridge::internal;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    vector<tuple<ascii_to_unicode_error, u8string, std::optional<std::string>>>
        ki = {
            { ascii_to_unicode_error{ .character = '\x80', .index = 0 },
             u8"The 1st character (0x80) in the ASCII input (\"The world...\") "
             u8"passed to the function was found to be invalid ASCII. "
             u8"This function can only convert ASCII to Unicode — that is, "
             u8"character values inclusively between 0x00 and 0x7F. As 0x80 "
             u8"falls outside this "
             u8"range, it cannot be converted to Unicode, and the function "
             u8"was terminated.", "The world is not enough" },
            { ascii_to_unicode_error{ .character = '\x80', .index = 0 },
             u8"The 1st character (0x80) in the ASCII input (\"\\x80The "
             u8"worl...\") "
             u8"passed to the function was found to be invalid ASCII. "
             u8"This function can only convert ASCII to Unicode — that is, "
             u8"character values inclusively between 0x00 and 0x7F. As 0x80 "
             u8"falls outside this "
             u8"range, it cannot be converted to Unicode, and the function "
             u8"was terminated.", string(1, '\x80') + "The world is not enough" },
            { ascii_to_unicode_error{ .character = '\x80', .index = 0 },
             u8"The 1st character (0x80) in the ASCII input "
             u8"passed to the function was found to be invalid ASCII. "
             u8"This function can only convert ASCII to Unicode — that is, "
             u8"character values inclusively between 0x00 and 0x7F. As 0x80 "
             u8"falls outside this "
             u8"range, it cannot be converted to Unicode, and the function "
             u8"was terminated.", std::nullopt }
    };
    test_errors(ki);
}

namespace unicode_bridge_test_cases
{
    template <typename CharT>
    std::vector<std::tuple<
        unicode_bridge::unicode_to_ascii_error,
        std::u8string,
        std::optional<std::basic_string<CharT>>>>
        get_unicode_to_ascii_error_message()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge::internal;
        using namespace unicode_bridge_testing;
        vector<tuple<unicode_to_ascii_error, u8string, optional<u8string>>>
            u8_input_output_pairs = {
                { mk_to_ascii_invalid_unicode_character(
                     15, mk_invalid_continuation_byte(
                         { static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x20),
                          static_cast<char8_t>(0x21),
                          static_cast<char8_t>(0x22) },
                 forward_scan_unicode_error::
                             invalid_continuation_byte_sub_error::
                                 size_4_invalid_indexes_1_2_3
                     ), 0
                 ), u8"The 16th to 19th code units ([0xF0, 0x20, 0x21, "
                 u8"0x22]) in the UTF-8 input (\"...Welcome to the large...\") "
                 u8"passed to the "
                 u8"function form the start of a four-byte sequence. The "
                 u8"second, "
                 u8"third and fourth code units (0x20, 0x21 and 0x22) were "
                 u8"expected to "
                 u8"be continuation bytes, but were not — a valid "
                 u8"continuation byte must be inclusively between 0x80 and "
                 u8"0xBF. "
                 u8"As "
                 u8"all three are "
                 u8"outside "
                 u8"this range, the sequence cannot represent a valid Unicode "
                 u8"scalar "
                 u8"value, and the function was terminated.", u8"       Welcome to the largest    " },
                { mk_to_ascii_non_ascii_character_found_from_utf8(
                         U'𝄞',{ static_cast<char8_t>(0xF0),
                          static_cast<char8_t>(0x9D),
                          static_cast<char8_t>(0x84),
                          static_cast<char8_t>(0x9E) },
                 16, 4,
                 0
                     ), u8"The 17th to 20th code units ([0xF0, 0x9D, 0x84, "
                 u8"0x9E]) "
                 u8"in the UTF-8 input (\"...Welcome to the large...\") passed "
                 u8"to "
                 u8"the "
                 u8"function encode the Unicode scalar "
                 u8"value "
                 u8"U+1D11E ('𝄞'). However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+1D11E falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.", u8"        Welcome to the largest    " },
                { mk_to_ascii_non_ascii_character_found_from_utf8(
                         U'€',{ static_cast<char8_t>(0xE2),
                          static_cast<char8_t>(0x82),
                          static_cast<char8_t>(0xAC),
                          static_cast<char8_t>(0x00) },
                 16, 3,
                 0
                     ), u8"The 17th to 19th code units ([0xE2, 0x82, 0xAC]) "
                 u8"in the UTF-8 input (\"...Welcome to the larg...\") passed "
                 u8"to "
                 u8"the "
                 u8"function encode the Unicode scalar "
                 u8"value "
                 u8"U+20AC ('€'). However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+20AC falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.", u8"        Welcome to the largest    " },
                { mk_to_ascii_non_ascii_character_found_from_utf8(
                         U'é',{ static_cast<char8_t>(0xC3),
                          static_cast<char8_t>(0xA9),
                          static_cast<char8_t>(0x00),
                          static_cast<char8_t>(0x00) },
                 16, 2,
                 0
                     ), u8"The 17th and 18th code units ([0xC3, 0xA9]) "
                 u8"in the UTF-8 input (\"...Welcome to the lar...\") passed "
                 u8"to "
                 u8"the "
                 u8"function encode the Unicode scalar "
                 u8"value "
                 u8"U+00E9 ('é'). However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+00E9 falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.", u8"        Welcome to the largest    " },
                { mk_to_ascii_non_ascii_character_found_from_utf8(
                         static_cast<char32_t>(0xFFFD),
                 { static_cast<char8_t>(0xEF),
                          static_cast<char8_t>(0xBF),
                          static_cast<char8_t>(0xBD),
                          static_cast<char8_t>(0x00) },
                 16, 3,
                 0
                     ), u8"The 17th to 19th code units ([0xEF, 0xBF, 0xBD]) "
                 u8"in the UTF-8 input (\"...Welcome to the larg...\") passed "
                 u8"to "
                 u8"the "
                 u8"function encode the Unicode scalar "
                 u8"value "
                 u8"U+FFFD. However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+FFFD falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.", u8"        Welcome to the largest    " },
        };
        vector<tuple<unicode_to_ascii_error, u8string, optional<u16string>>>
            u16_input_output_pairs = {
                { mk_to_ascii_non_ascii_character_found_from_utf16(
                         U'é',{ static_cast<char16_t>(0x00E9), static_cast<char16_t>(0x0)
                         },                                16,
                 1,                                                                                      false,
                 0
                     ),                   u8"The 17th code unit (0x00E9) "
                 u8"in the UTF-16 input (\"...Welcome to the la...\") passed "
                 u8"to "
                 u8"the "
                 u8"function encodes the Unicode scalar "
                 u8"value "
                 u8"U+00E9 ('é'). However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+00E9 falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.",                   u"        Welcome to the largest    " },
                { mk_to_ascii_non_ascii_character_found_from_utf16(
                         static_cast<char32_t>(0x00A0),
                 { static_cast<char16_t>(0x00A0), static_cast<char16_t>(0x0)
                         },                                                                       16,
                 1,                                                                                      false,
                 0
                     ),                   u8"The 17th code unit (0x00A0) "
                 u8"in the UTF-16 input (\"...Welcome to the la...\") passed "
                 u8"to "
                 u8"the "
                 u8"function encodes the Unicode scalar "
                 u8"value "
                 u8"U+00A0. However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+00A0 falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.",                   u"        Welcome to the largest    " },
                { mk_to_ascii_non_ascii_character_found_from_utf16(
                         U'😂',{ static_cast<char16_t>(0xD83D),
                          static_cast<char16_t>(0xDE02) },
                 16,                                                                                  2,
                 true,                                                                                          0
                     ), u8"The 17th and 18th code units ([0xD83D, 0xDE02]) "
                 u8"in the UTF-16 input (encoded using wchar_t) passed to "
                 u8"the "
                 u8"function encode the Unicode scalar "
                 u8"value "
                 u8"U+1F602 ('😂'). However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+1F602 falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.", std::nullopt },
                { mk_to_ascii_non_ascii_character_found_from_utf16(
                         U'😂',{ static_cast<char16_t>(0xD83D),
                          static_cast<char16_t>(0xDE02) },
                 16,                                                                                  2,
                 true,                                                                                          0
                     ), u8"The 17th and 18th code units ([0xD83D, 0xDE02]) "
                 u8"in the UTF-16 input (\"... to the largest   ...\", encoded "
                 u8"using wchar_t) passed to "
                 u8"the "
                 u8"function encode the Unicode scalar "
                 u8"value "
                 u8"U+1F602 ('😂'). However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+1F602 falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.", u" Welcome to the largest    " },
        };
        vector<tuple<unicode_to_ascii_error, u8string, optional<u32string>>>
            u32_input_output_pairs = {
                { mk_to_ascii_non_ascii_character_found_from_utf32(U'é',  16, false, 0),
                 u8"The 17th code unit (0x000000E9) "
                 u8"in the UTF-32 input (\"...Welcome to the la...\") passed "
                 u8"to "
                 u8"the "
                 u8"function encodes the Unicode scalar "
                 u8"value "
                 u8"U+00E9 ('é'). However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+00E9 falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.",                                                                                                        U"        Welcome to the largest    " },
                { mk_to_ascii_non_ascii_character_found_from_utf32(
                         static_cast<char32_t>(0x00A0),          16, false, 0
                     ), u8"The 17th code unit (0x000000A0) "
                 u8"in the UTF-32 input (\"...Welcome to the la...\") "
                 u8"passed to "
                 u8"the "
                 u8"function encodes the Unicode scalar "
                 u8"value "
                 u8"U+00A0. However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+00A0 falls outside this range, it cannot be "
                 u8"represented as "
                 u8"ASCII, "
                 u8"and the function was terminated.", U"        Welcome to the largest    " },
                { mk_to_ascii_non_ascii_character_found_from_utf32(U'😂', 16, true,  0),
                 u8"The 17th code unit (0x0001F602) "
                 u8"in the UTF-32 input (encoded using wchar_t) passed to "
                 u8"the "
                 u8"function encodes the Unicode scalar "
                 u8"value "
                 u8"U+1F602 ('😂'). However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+1F602 falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.",                                                                                                        std::nullopt },
                { mk_to_ascii_non_ascii_character_found_from_utf32(U'😂', 16, true,  0),
                 u8"The 17th code unit (0x0001F602) "
                 u8"in the UTF-32 input (\"...Welcome to the la...\", encoded "
                 u8"using wchar_t) passed to "
                 u8"the "
                 u8"function encodes the Unicode scalar "
                 u8"value "
                 u8"U+1F602 ('😂'). However, this function converts Unicode to "
                 u8"ASCII — "
                 u8"valid ASCII values are inclusively between U+0000 and "
                 u8"U+007F. "
                 u8"As "
                 u8"U+1F602 falls outside this range, it cannot be represented "
                 u8"as "
                 u8"ASCII, "
                 u8"and the function was terminated.",                                                                                                        U"        Welcome to the largest    " },
        };
        vector<
            tuple<unicode_to_ascii_error, u8string, optional<basic_string<CharT>>>>
            rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [error, output_str, opt_original_str] : list_arg)
            {
                if (opt_original_str.has_value())
                {
                    rv.push_back(make_tuple(
                        error,
                        output_str,
                        make_optional(spl_convert<CharT>(opt_original_str.value()))
                    ));
                }
                else
                {
                    rv.push_back(make_tuple(error, output_str, std::nullopt));
                }
            }
        };
        if constexpr (same_as<char8_t, CharT>)
        {
            fill_vector_func(u8_input_output_pairs);
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            fill_vector_func(u16_input_output_pairs);
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            fill_vector_func(u32_input_output_pairs);
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                fill_vector_func(u16_input_output_pairs);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                fill_vector_func(u32_input_output_pairs);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "unicode_to_ascii error message tests",
    "[unicode_to_ascii]"
)
{
    using namespace unicode_bridge;
    using namespace unicode_bridge::internal;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    auto ki = get_unicode_to_ascii_error_message<char8_t>();
    test_errors(ki);
    auto k2 = get_unicode_to_ascii_error_message<char16_t>();
    test_errors(k2);
    auto k3 = get_unicode_to_ascii_error_message<char32_t>();
    test_errors(k3);
    auto k4 = get_unicode_to_ascii_error_message<wchar_t>();
    test_errors(k4);
}

namespace unicode_bridge_test_cases
{
    template <typename CharT>
    std::vector<std::tuple<
        unicode_bridge::next_char32_error,
        std::u8string,
        std::optional<std::basic_string<CharT>>>>
        get_next_char32_error_message()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge::internal;
        using namespace unicode_bridge_testing;
        vector<tuple<next_char32_error, u8string, optional<u8string>>>
            u8_input_output_pairs = {
                { mk_next_forward_error(
                     mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0x11'0000), true
                     )
                 ), u8"The code unit at the current iterator position (0x110000) "
                 u8"of "
                 u8"the UTF-32 input (\"<"
                 u8"string>\", encoded using "
                 u8"wchar_t) passed to the function decodes to "
                 u8"U+110000. However, U+110000 falls outside the valid "
                 u8"Unicode "
                 u8"range "
                 u8"— "
                 u8"valid Unicode scalar values must be inclusively between "
                 u8"U+0000 "
                 u8"and "
                 u8"U+10FFFF, excluding the surrogate range U+D800 to U+DFFF. "
                 u8"As "
                 u8"U+110000 exceeds the maximum valid codepoint, it cannot "
                 u8"represent "
                 u8"a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"<string>" },
                { mk_next_forward_error(
                     mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0x11'0000), true
                     )
                 ), u8"The code unit at the current iterator position (0x110000) "
                 u8"of "
                 u8"the UTF-32 input (encoded "
                 u8"using "
                 u8"wchar_t) passed to the function decodes to "
                 u8"U+110000. However, U+110000 falls outside the valid "
                 u8"Unicode "
                 u8"range "
                 u8"— "
                 u8"valid Unicode scalar values must be inclusively between "
                 u8"U+0000 "
                 u8"and "
                 u8"U+10FFFF, excluding the surrogate range U+D800 to U+DFFF. "
                 u8"As "
                 u8"U+110000 exceeds the maximum valid codepoint, it cannot "
                 u8"represent "
                 u8"a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", std::nullopt },
                { mk_next_iterator_exhausted(),
                 u8"The current iterator passed to the function was equal to "
                 u8"the "
                 u8"end iterator — "
                 u8"signifying that there were no more code units to read, and "
                 u8"the "
                 u8"function was terminated.", std::nullopt },
                { mk_next_iterator_exhausted(),
                 u8"The current iterator passed to the function was equal to "
                 u8"the "
                 u8"end iterator — "
                 u8"signifying that there were no more code units to read, and "
                 u8"the "
                 u8"function was terminated.", u8"strings!" },
        };
        vector<tuple<next_char32_error, u8string, optional<u16string>>>
            u16_input_output_pairs = {
                { mk_next_forward_error(
                     mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0x11'0000), true
                     )
                 ), u8"The code unit at the current iterator position (0x110000) "
                 u8"of "
                 u8"the UTF-32 input (\"<"
                 u8"string>\", encoded using "
                 u8"wchar_t) passed to the function decodes to "
                 u8"U+110000. However, U+110000 falls outside the valid "
                 u8"Unicode "
                 u8"range "
                 u8"— "
                 u8"valid Unicode scalar values must be inclusively between "
                 u8"U+0000 "
                 u8"and "
                 u8"U+10FFFF, excluding the surrogate range U+D800 to U+DFFF. "
                 u8"As "
                 u8"U+110000 exceeds the maximum valid codepoint, it cannot "
                 u8"represent "
                 u8"a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u"<string>" },
                { mk_next_forward_error(
                     mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0x11'0000), true
                     )
                 ), u8"The code unit at the current iterator position (0x110000) "
                 u8"of "
                 u8"the UTF-32 input (encoded using "
                 u8"wchar_t) passed to the function decodes to "
                 u8"U+110000. However, U+110000 falls outside the valid "
                 u8"Unicode range — "
                 u8"valid Unicode scalar values must be inclusively between "
                 u8"U+0000 and "
                 u8"U+10FFFF, excluding the surrogate range U+D800 to U+DFFF. "
                 u8"As "
                 u8"U+110000 exceeds the maximum valid codepoint, it cannot "
                 u8"represent "
                 u8"a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", std::nullopt },
                { mk_next_iterator_exhausted(),
                 u8"The current iterator passed to the function was equal to "
                 u8"the "
                 u8"end iterator — "
                 u8"signifying that there were no more code units to read, and "
                 u8"the "
                 u8"function was terminated.", std::nullopt },
                { mk_next_iterator_exhausted(),
                 u8"The current iterator passed to the function was equal to "
                 u8"the "
                 u8"end iterator — "
                 u8"signifying that there were no more code units to read, and "
                 u8"the "
                 u8"function was terminated.", u"strings!" },
        };
        vector<tuple<next_char32_error, u8string, optional<u32string>>>
            u32_input_output_pairs = {
                { mk_next_forward_error(
                     mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0x11'0000), true
                     )
                 ), u8"The code unit at the "
                 u8"current iterator position (0x110000) of the UTF-32 input "
                 u8"(\"<"
                 u8"string>\", encoded using "
                 u8"wchar_t) passed to the function decodes to "
                 u8"U+110000. However, U+110000 falls outside the valid "
                 u8"Unicode "
                 u8"range "
                 u8"— "
                 u8"valid Unicode scalar values must be inclusively between "
                 u8"U+0000 "
                 u8"and "
                 u8"U+10FFFF, excluding the surrogate range U+D800 to U+DFFF. "
                 u8"As "
                 u8"U+110000 exceeds the maximum valid codepoint, it cannot "
                 u8"represent "
                 u8"a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", U"<string>" },
                { mk_next_forward_error(
                     mk_invalid_utf32_code_point(
                         static_cast<char32_t>(0x11'0000), true
                     )
                 ), u8"The code unit at the current iterator position (0x110000) "
                 u8"of "
                 u8"the UTF-32 input (encoded "
                 u8"using "
                 u8"wchar_t) passed to the function decodes to "
                 u8"U+110000. However, U+110000 falls outside the valid "
                 u8"Unicode "
                 u8"range "
                 u8"— "
                 u8"valid Unicode scalar values must be inclusively between "
                 u8"U+0000 "
                 u8"and "
                 u8"U+10FFFF, excluding the surrogate range U+D800 to U+DFFF. "
                 u8"As "
                 u8"U+110000 exceeds the maximum valid codepoint, it cannot "
                 u8"represent "
                 u8"a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", std::nullopt },
                { mk_next_iterator_exhausted(),
                 u8"The current iterator passed to the function was equal to "
                 u8"the "
                 u8"end iterator — "
                 u8"signifying that there were no more code units to read, and "
                 u8"the "
                 u8"function was terminated.", std::nullopt },
                { mk_next_iterator_exhausted(),
                 u8"The current iterator passed to the function was equal to "
                 u8"the "
                 u8"end iterator — "
                 u8"signifying that there were no more code units to read, and "
                 u8"the "
                 u8"function was terminated.", U"strings!" },
        };

        vector<tuple<next_char32_error, u8string, optional<basic_string<CharT>>>>
            rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [error, output_str, opt_original_str] : list_arg)
            {
                if (opt_original_str.has_value())
                {
                    rv.push_back(make_tuple(
                        error,
                        output_str,
                        make_optional(spl_convert<CharT>(opt_original_str.value()))
                    ));
                }
                else
                {
                    rv.push_back(make_tuple(error, output_str, std::nullopt));
                }
            }
        };
        if constexpr (same_as<char8_t, CharT>)
        {
            fill_vector_func(u8_input_output_pairs);
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            fill_vector_func(u16_input_output_pairs);
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            fill_vector_func(u32_input_output_pairs);
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                fill_vector_func(u16_input_output_pairs);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                fill_vector_func(u32_input_output_pairs);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "next_char32_error error message tests",
    "[next_char32]"
)
{
    using namespace unicode_bridge;
    using namespace unicode_bridge::internal;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    auto local_test_errors = [](auto& input_output_pairs_arg)
        {
            using namespace std;
            for (auto&& [error, expected_msg, input_msg] : input_output_pairs_arg)
            {
                auto     opt = input_msg;
                u8string result;
                if (opt.has_value())
                {
                    auto sv_start = std::begin(opt.value());
                    auto sv_end = std::end(opt.value());
                    result = error.message(sv_start, sv_end);
                }
                else
                {
                    result = error.message();
                }
                if (result != expected_msg)
                {
                    INFO(
                        "error.message() = \""
                        << convert_unicode_to_string(result)
                        << "\", expected_msg = \""
                        << convert_unicode_to_string(expected_msg) << "\""
                    );
                    result = error.message();
                    REQUIRE(result == expected_msg);
                }
                REQUIRE(result == expected_msg);
            }
        };
    auto ki = get_next_char32_error_message<char8_t>();
    local_test_errors(ki);
    auto k2 = get_next_char32_error_message<char16_t>();
    local_test_errors(k2);
    auto k3 = get_next_char32_error_message<char32_t>();
    local_test_errors(k3);
    auto k4 = get_next_char32_error_message<wchar_t>();
    local_test_errors(k4);
}

namespace unicode_bridge_test_cases
{
    template <typename CharT>
    std::vector<std::tuple<
        unicode_bridge::prev_char32_error,
        std::u8string,
        std::optional<std::basic_string<CharT>>>>
        get_prev_char32_error_message()
    {
        using namespace std;
        using namespace unicode_bridge;
        using namespace unicode_bridge::internal;
        using namespace unicode_bridge_testing;
        vector<tuple<prev_char32_error, u8string, optional<u8string>>>
            u8_input_output_pairs = {
                { mk_prev_no_valid_leading_byte_found(
                     { static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0xA9),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0xBF) }
                 ), u8"The four code units immediately preceding the current "
                 u8"iterator "
                 u8"position ([0x80, 0xA9, 0x80, 0xBF], shown in their "
                 u8"original "
                 u8"left-to-right order) of the UTF-8 input "
                 u8"(\"...context     \") passed to the function, "
                 u8"were scanned backwards. No valid leading byte was found — "
                 u8"a "
                 u8"valid "
                 u8"UTF-8 leading byte must be in one of the following ranges: "
                 u8"0x00 to "
                 u8"0x7F (single-byte), 0xC0 to 0xDF (two-byte), 0xE0 to 0xEF "
                 u8"(three-byte), or 0xF0 to 0xF7 (four-byte). As none of the "
                 u8"four "
                 u8"code units fall within any of these ranges, and the "
                 u8"maximum "
                 u8"number "
                 u8"of continuation bytes was scanned, it was determined that "
                 u8"these "
                 u8"code units cannot represent a valid Unicode scalar value, "
                 u8"and "
                 u8"the "
                 u8"function was terminated.", u8" context     " },
                { mk_prev_no_valid_leading_byte_found(
                     { static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0xA9),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0xBF) }
                 ), u8"The four code units immediately preceding the current "
                 u8"iterator "
                 u8"position ([0x80, 0xA9, 0x80, 0xBF], shown in their "
                 u8"original "
                 u8"left-to-right order) of the UTF-8 input passed to the "
                 u8"function, "
                 u8"were scanned backwards. No valid leading byte was found — "
                 u8"a "
                 u8"valid "
                 u8"UTF-8 leading byte must be in one of the following ranges: "
                 u8"0x00 to "
                 u8"0x7F (single-byte), 0xC0 to 0xDF (two-byte), 0xE0 to 0xEF "
                 u8"(three-byte), or 0xF0 to 0xF7 (four-byte). As none of the "
                 u8"four "
                 u8"code units fall within any of these ranges, and the "
                 u8"maximum "
                 u8"number "
                 u8"of continuation bytes was scanned, it was determined that "
                 u8"these "
                 u8"code units cannot represent a valid Unicode scalar value, "
                 u8"and "
                 u8"the "
                 u8"function was terminated.", std::nullopt },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0x41),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 1
                 ), u8"The two code units immediately preceding the current "
                 u8"iterator "
                 u8"position ([0x41, 0x80], shown in their original "
                 u8"left-to-right "
                 u8"order) of the UTF-8 input (\"...          \") "
                 u8"passed to the function, "
                 u8"form an invalid "
                 u8"sequence. The first code unit is a single-byte ASCII "
                 u8"character and should not be succeeded by any continuation "
                 u8"bytes — however, one continuation "
                 u8"byte was found succeeding it. As a single-byte character "
                 u8"cannot "
                 u8"be part of a multi-byte sequence, these code units cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0x41),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ), u8"The three code units immediately preceding the current "
                 u8"iterator "
                 u8"position ([0x41, 0x80, 0x80], shown in their original "
                 u8"left-to-right order) of the UTF-8 input (\"...           "
                 u8"\") "
                 u8"passed to the function, form an invalid "
                 u8"sequence. The first code unit is a single-byte ASCII "
                 u8"character and should not be succeeded by any continuation "
                 u8"bytes — however, two continuation "
                 u8"bytes were found succeeding it. As a single-byte character "
                 u8"cannot "
                 u8"be part of a multi-byte sequence, these code units cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0x41),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
                 3
                 ), u8"The four code units immediately preceding the current "
                 u8"iterator "
                 u8"position ([0x41, 0x80, 0x80, 0x80], shown in their "
                 u8"original "
                 u8"left-to-right order) of the UTF-8 input (\"...            "
                 u8"\") "
                 u8"passed to the function, "
                 u8"form an invalid "
                 u8"sequence. The first code unit is a single-byte ASCII "
                 u8"character and should not be succeeded by any continuation "
                 u8"bytes — however, three continuation "
                 u8"bytes were found succeeding it. As a single-byte character "
                 u8"cannot "
                 u8"be part of a multi-byte sequence, these code units cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xC3),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 0
                 ), u8"The code unit immediately preceding the current "
                 u8"iterator position (0xC3) of the UTF-8 input (\"...         "
                 u8"\") "
                 u8"passed to the function, "
                 u8"is invalid. The code unit is a valid leading byte "
                 u8"indicating the start of a two-byte sequence, requiring "
                 u8"exactly "
                 u8"one continuation byte to succeed the leading byte. "
                 u8"However, "
                 u8"no continuation bytes were found. "
                 u8"Therefore, this code unit cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xC3),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ), u8"The three code units immediately preceding the current "
                 u8"iterator position ([0xC3, 0x80, 0x80], shown in their "
                 u8"original "
                 u8"left-to-right order) of the UTF-8 input (\"...           "
                 u8"\") "
                 u8"passed to the function, "
                 u8"form an invalid "
                 u8"sequence. The first code unit is a valid leading byte "
                 u8"indicating the start of a two-byte sequence, requiring "
                 u8"exactly "
                 u8"one continuation byte to succeed the leading byte. "
                 u8"However, "
                 u8"two continuation bytes were found. "
                 u8"Therefore, these code units cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xC3),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
                 3
                 ), u8"The four code units immediately preceding the current "
                 u8"iterator position ([0xC3, 0x80, 0x80, 0x80], shown in "
                 u8"their "
                 u8"original left-to-right order) of the UTF-8 input (\"...    "
                 u8"    "
                 u8"    \") "
                 u8"passed to the function, "
                 u8"form an invalid "
                 u8"sequence. The first code unit is a valid leading byte "
                 u8"indicating the start of a two-byte sequence, requiring "
                 u8"exactly "
                 u8"one continuation byte to succeed the leading byte. "
                 u8"However, "
                 u8"three continuation bytes were found. "
                 u8"Therefore, these code units cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 0
                 ), u8"The code unit immediately preceding the current "
                 u8"iterator position (0xE0) of the UTF-8 input (\"...         "
                 u8"\") "
                 u8"passed to the function, "
                 u8"is invalid. The code unit is a valid leading byte "
                 u8"indicating the start of a three-byte sequence, requiring "
                 u8"exactly "
                 u8"two continuation bytes to succeed the leading byte. "
                 u8"However, "
                 u8"no continuation bytes were found. "
                 u8"Therefore, this code unit cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 1
                 ), u8"The two code units immediately preceding the current "
                 u8"iterator position ([0xE0, 0x80], shown in their original "
                 u8"left-to-right order) of the UTF-8 input (\"...          "
                 u8"\") "
                 u8"passed to the function, "
                 u8"form an invalid "
                 u8"sequence. The first code unit is a valid leading byte "
                 u8"indicating the start of a three-byte sequence, requiring "
                 u8"exactly "
                 u8"two continuation bytes to succeed the leading byte. "
                 u8"However, "
                 u8"only one continuation byte was found. "
                 u8"Therefore, these code units cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xE0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80) },
                 3
                 ), u8"The four code units immediately preceding the current "
                 u8"iterator position ([0xE0, 0x80, 0x80, 0x80], shown in "
                 u8"their "
                 u8"original left-to-right order) of the UTF-8 input (\"...    "
                 u8"    "
                 u8"    \") "
                 u8"passed to the function, "
                 u8"form an invalid "
                 u8"sequence. The first code unit is a valid leading byte "
                 u8"indicating the start of a three-byte sequence, requiring "
                 u8"exactly "
                 u8"two continuation bytes to succeed the leading byte. "
                 u8"However, "
                 u8"three continuation bytes were found. "
                 u8"Therefore, these code units cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 0
                 ), u8"The code unit immediately preceding the current "
                 u8"iterator position (0xF0) of the UTF-8 input (\"...         "
                 u8"\") "
                 u8"passed to the function, "
                 u8"is invalid. The code unit is a valid leading byte "
                 u8"indicating the start of a four-byte sequence, requiring "
                 u8"exactly "
                 u8"three continuation bytes to succeed the leading byte. "
                 u8"However, "
                 u8"no continuation bytes were found. "
                 u8"Therefore, this code unit cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 1
                 ), u8"The two code units immediately preceding the current "
                 u8"iterator position ([0xF0, 0x80], shown in their original "
                 u8"left-to-right order) of the UTF-8 input (\"...          "
                 u8"\") "
                 u8"passed to the function, "
                 u8"form an invalid "
                 u8"sequence. The first code unit is a valid leading byte "
                 u8"indicating the start of a four-byte sequence, requiring "
                 u8"exactly "
                 u8"three continuation bytes to succeed the leading byte. "
                 u8"However, "
                 u8"only one continuation byte was found. "
                 u8"Therefore, these code units cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_leading_byte_sequence_length_mismatch(
                     { static_cast<char8_t>(0xF0),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ), u8"The three code units immediately preceding the current "
                 u8"iterator position ([0xF0, 0x80, 0x80], shown in their "
                 u8"original "
                 u8"left-to-right order) of the UTF-8 input (\"...           "
                 u8"\") "
                 u8"passed to the function, "
                 u8"form an invalid "
                 u8"sequence. The first code unit is a valid leading byte "
                 u8"indicating the start of a four-byte sequence, requiring "
                 u8"exactly "
                 u8"three continuation bytes to succeed the leading byte. "
                 u8"However, "
                 u8"only two continuation bytes were found. "
                 u8"Therefore, these code units cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_invalid_utf8_byte(
                     { static_cast<char8_t>(0xFF),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 0
                 ), u8"The code unit immediately preceding the current iterator "
                 u8"position (0xFF) of the UTF-8 input (\"...         \") "
                 u8"passed to the function, "
                 u8"was found to be invalid — a valid UTF-8 byte must be in "
                 u8"one "
                 u8"of the following ranges: 0x00 to 0x7F (single-byte leading "
                 u8"byte), "
                 u8"0x80 to 0xBF (continuation byte), 0xC0 to 0xDF (two-byte "
                 u8"leading "
                 u8"byte), 0xE0 to 0xEF (three-byte leading byte), or 0xF0 to "
                 u8"0xF7 "
                 u8"(four-byte leading byte). As 0xFF falls outside all of "
                 u8"these "
                 u8"ranges, "
                 u8"it cannot appear in a valid UTF-8 sequence, and the "
                 u8"function "
                 u8"was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_invalid_utf8_byte(
                     { static_cast<char8_t>(0xFF),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00) },
                 2
                 ), u8"The three code units immediately preceding the current "
                 u8"iterator position ([0xFF, 0x80, 0x80], shown in their "
                 u8"original "
                 u8"left-to-right order) of the UTF-8 input (\"...           "
                 u8"\") "
                 u8"passed to the function, were "
                 u8"found to be invalid. After finding two continuation bytes, "
                 u8"the "
                 u8"next code unit "
                 u8"(0xFF) was found to be invalid — a valid UTF-8 byte must "
                 u8"be in "
                 u8"one "
                 u8"of the following ranges: 0x00 to 0x7F (single-byte leading "
                 u8"byte), "
                 u8"0x80 to 0xBF (continuation byte), 0xC0 to 0xDF (two-byte "
                 u8"leading "
                 u8"byte), 0xE0 to 0xEF (three-byte leading byte), or 0xF0 to "
                 u8"0xF7 "
                 u8"(four-byte leading byte). As 0xFF falls outside all of "
                 u8"these "
                 u8"ranges, "
                 u8"it cannot appear in a valid UTF-8 sequence, and the "
                 u8"function "
                 u8"was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_invalid_utf8_byte(
                     { static_cast<char8_t>(0xFF),
                      static_cast<char8_t>(0x80),
                      static_cast<char8_t>(0x00),
                      static_cast<char8_t>(0x00) },
                 1
                 ), u8"The two code units immediately preceding the current "
                 u8"iterator position ([0xFF, 0x80], shown in their original "
                 u8"left-to-right order) of the UTF-8 input (\"...          "
                 u8"\") "
                 u8"passed to the function, were "
                 u8"found to be invalid. After finding one continuation byte, "
                 u8"the "
                 u8"next code "
                 u8"unit "
                 u8"(0xFF) was found to be invalid — a valid UTF-8 byte must "
                 u8"be "
                 u8"in one "
                 u8"of the following ranges: 0x00 to 0x7F (single-byte leading "
                 u8"byte), "
                 u8"0x80 to 0xBF (continuation byte), 0xC0 to 0xDF (two-byte "
                 u8"leading "
                 u8"byte), 0xE0 to 0xEF (three-byte leading byte), or 0xF0 to "
                 u8"0xF7 "
                 u8"(four-byte leading byte). As 0xFF falls outside all of "
                 u8"these "
                 u8"ranges, "
                 u8"it cannot appear in a valid UTF-8 sequence, and the "
                 u8"function "
                 u8"was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_invalid_utf32_code_point_after_utf8_conversion(
                         { static_cast<char8_t>(0xED),
                          static_cast<char8_t>(0xA0),
                          static_cast<char8_t>(0x80),
                          u8'\0' },
                 3, U'\xD800'
                     ), u8"The three code units immediately preceding the current "
                 u8"iterator position ([0xED, 0xA0, "
                 u8"0x80], shown in their original left-to-right order) of the "
                 u8"UTF-8 input (\"...           \") passed to the "
                 u8"function, form a three-byte sequence encoding U+D800. "
                 u8"However, U+D800 falls outside the valid Unicode range — "
                 u8"valid "
                 u8"Unicode scalar values must be inclusively between U+0000 "
                 u8"and "
                 u8"U+10FFFF, excluding the surrogate range U+D800 to U+DFFF. "
                 u8"As "
                 u8"U+D800 falls within the surrogate range, it cannot "
                 u8"represent "
                 u8"a valid Unicode scalar value, and the function was "
                 u8"terminated.", u8"           context              " },
                { mk_prev_iterator_begin_reached_before_leading_byte(
                         { static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0x00),
                          static_cast<char8_t>(0x00),
                          static_cast<char8_t>(0x00) },
                 1
                     ), u8"The code unit immediately preceding the current iterator "
                 u8"position (0x80) of the UTF-8 input passed to the function, "
                 u8"was "
                 u8"scanned "
                 u8"backwards. It is a continuation byte, but the beginning of "
                 u8"the "
                 u8"input was reached before a valid leading byte was found. A "
                 u8"valid "
                 u8"UTF-8 leading byte must be in one of the following ranges: "
                 u8"0x00 to "
                 u8"0x7F (single-byte), 0xC0 to 0xDF (two-byte), 0xE0 to 0xEF "
                 u8"(three-byte), or 0xF0 to 0xF7 (four-byte). As the input "
                 u8"ends "
                 u8"before such a byte is found, this code unit cannot "
                 u8"represent a "
                 u8"valid Unicode scalar value, and the function was "
                 u8"terminated.", std::nullopt },
                { mk_prev_iterator_begin_reached_before_leading_byte(
                         { static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0xA0),
                          static_cast<char8_t>(0xBF),
                          static_cast<char8_t>(0x00) },
                 3
                     ), u8"The three code units immediately preceding the current "
                 u8"iterator "
                 u8"position ([0x80, 0xA0, 0xBF], shown in their original "
                 u8"left-to-right order) of the UTF-8 input (\"...e bad "
                 u8"bytes\") "
                 u8"passed to the function, were scanned backwards. They are "
                 u8"continuation bytes, but the beginning of the input was "
                 u8"reached "
                 u8"before a valid leading byte was found. A valid UTF-8 "
                 u8"leading "
                 u8"byte "
                 u8"must be in one of the following ranges: 0x00 to 0x7F "
                 u8"(single-byte), "
                 u8"0xC0 to 0xDF (two-byte), 0xE0 to 0xEF (three-byte), or "
                 u8"0xF0 to "
                 u8"0xF7 "
                 u8"(four-byte). As the input ends before such a byte is "
                 u8"found, "
                 u8"these "
                 u8"code units cannot represent a valid Unicode scalar value, "
                 u8"and "
                 u8"the "
                 u8"function was terminated.", u8"context follows after the bad bytes" },
                { mk_prev_iterator_begin_reached_before_leading_byte(
                         { static_cast<char8_t>(0x80),
                          static_cast<char8_t>(0xBF),
                          static_cast<char8_t>(0x00),
                          static_cast<char8_t>(0x00) },
                 2
                     ), u8"The two code units immediately preceding the current "
                 u8"iterator "
                 u8"position ([0x80, 0xBF], shown in their original "
                 u8"left-to-right "
                 u8"order) of the UTF-8 input (\"hi there\") passed "
                 u8"to the function, were scanned backwards. They are "
                 u8"continuation "
                 u8"bytes, but the beginning of the input was reached before a "
                 u8"valid "
                 u8"leading byte was found. A valid UTF-8 leading byte must be "
                 u8"in "
                 u8"one "
                 u8"of the following ranges: 0x00 to 0x7F (single-byte), 0xC0 "
                 u8"to "
                 u8"0xDF "
                 u8"(two-byte), 0xE0 to 0xEF (three-byte), or 0xF0 to 0xF7 "
                 u8"(four-byte). "
                 u8"As the input ends before such a byte is found, these code "
                 u8"units "
                 u8"cannot represent a valid Unicode scalar value, and the "
                 u8"function "
                 u8"was terminated.", u8"hi there" },
        };

        vector<tuple<prev_char32_error, u8string, optional<u16string>>>
            u16_input_output_pairs = {
                { mk_prev_low_surrogate_then_start_of_stream(
                     static_cast<char16_t>(0xDC00), true
                 ), u8"The code unit immediately preceding the current iterator "
                 u8"position (0xDC00) "
                 u8"of "
                 u8"the UTF-16 input (\"...t        \", encoded using wchar_t) "
                 u8"passed to the function, is a low surrogate. Low "
                 u8"surrogates must always be preceded by a high surrogate "
                 u8"(inclusively "
                 u8"between 0xD800 and 0xDBFF) as the second part of a "
                 u8"surrogate "
                 u8"pair. "
                 u8"However, this low surrogate was found at the start of the "
                 u8"stream — "
                 u8"no preceding code unit exists. As it cannot be the second "
                 u8"part "
                 u8"of a "
                 u8"surrogate pair, it cannot represent a valid Unicode scalar "
                 u8"value, and the function was terminated.", u"context        " },
                { mk_prev_low_surrogate_not_preceded_by_high_surrogate(
                         static_cast<char16_t>(0x0041),
                 static_cast<char16_t>(0xDC00),
                 false
                     ), "The two code units immediately preceding the current "
                 "iterator "
                 u8"position ([0x0041, 0xDC00], shown in their original "
                 u8"left-to-right order) of the UTF-16 input "
                 u8"(\"...ABCDEFGHIJ\") "
                 u8"passed to the function, form the end of a surrogate pair. "
                 u8"The "
                 u8"second "
                 u8"code unit (0xDC00) is a low surrogate, which must be "
                 u8"preceded "
                 u8"by a "
                 u8"high surrogate inclusively between 0xD800 and 0xDBFF. "
                 u8"However, "
                 u8"the "
                 u8"first code unit (0x0041) falls outside this range, and "
                 u8"therefore "
                 u8"the "
                 u8"two code units cannot represent a valid Unicode scalar "
                 u8"value, "
                 u8"and "
                 u8"the "
                 u8"function was terminated.", u"123456789ABCDEFGHIJ" },
                { mk_prev_unexpected_high_surrogate(
                     static_cast<char16_t>(0xD800), false
                 ), u8"The code unit immediately preceding the current iterator "
                 u8"position (0xD800) "
                 u8"of the "
                 u8"UTF-16 input (\"...BCDEFGHIJ\") passed to the function, "
                 u8"is a high "
                 u8"surrogate. When scanned forwards, high surrogates must "
                 u8"always "
                 u8"be followed by a low "
                 u8"surrogate (inclusively between 0xDC00 and 0xDFFF). This "
                 u8"high "
                 u8"surrogate was encountered "
                 u8"while scanning backwards, and no low surrogate was "
                 u8"previously "
                 u8"encountered. Therefore, "
                 u8"it is not part of a surrogate pair, and cannot represent a "
                 u8"valid Unicode scalar value, and the "
                 u8"function "
                 u8"was terminated.", u"123456789ABCDEFGHIJ" },
        };
        vector<tuple<prev_char32_error, u8string, optional<u32string>>>
            u32_input_output_pairs = {

        };

        vector<tuple<prev_char32_error, u8string, optional<basic_string<CharT>>>>
            rv;
        auto fill_vector_func = [&]<typename T>(T list_arg)
        {
            for (auto& [error, output_str, opt_original_str] : list_arg)
            {
                if (opt_original_str.has_value())
                {
                    rv.push_back(make_tuple(
                        error,
                        output_str,
                        make_optional(spl_convert<CharT>(opt_original_str.value()))
                    ));
                }
                else
                {
                    rv.push_back(make_tuple(error, output_str, std::nullopt));
                }
            }
        };
        if constexpr (same_as<char8_t, CharT>)
        {
            fill_vector_func(u8_input_output_pairs);
        }
        else if constexpr (same_as<char16_t, CharT>)
        {
            fill_vector_func(u16_input_output_pairs);
        }
        else if constexpr (same_as<char32_t, CharT>)
        {
            fill_vector_func(u32_input_output_pairs);
        }
        else if constexpr (same_as<wchar_t, CharT>)
        {
            if constexpr (sizeof(CharT) == 2)
            {
                fill_vector_func(u16_input_output_pairs);
            }
            else if constexpr (sizeof(CharT) == 4)
            {
                fill_vector_func(u32_input_output_pairs);
            }
        }
        return rv;
    }
} // namespace unicode_bridge_test_cases

TEST_CASE(
    "prev_char32_error error message tests",
    "[prev_char32_error]"
)
{
    using namespace unicode_bridge;
    using namespace unicode_bridge::internal;
    using namespace std;
    using namespace unicode_bridge_testing;
    using namespace unicode_bridge_test_cases;
    auto local_test_errors = [](auto& input_output_pairs_arg)
        {
            using namespace std;
            for (auto&& [error, expected_msg, input_msg] : input_output_pairs_arg)
            {
                auto     opt = input_msg;
                u8string result;
                if (opt.has_value())
                {
                    auto sv_start = std::begin(opt.value());
                    auto sv_end = std::end(opt.value());
                    result = error.message(sv_end, sv_start);
                }
                else
                {
                    result = error.message();
                }
                if (result != expected_msg)
                {
                    INFO(
                        "error.message() = \""
                        << convert_unicode_to_string(result)
                        << "\", expected_msg = \""
                        << convert_unicode_to_string(expected_msg) << "\""
                    );
                    REQUIRE(result == expected_msg);
                }
                REQUIRE(result == expected_msg);
            }
        };
    auto ki = get_prev_char32_error_message<char8_t>();
    local_test_errors(ki);
    auto k2 = get_prev_char32_error_message<char16_t>();
    local_test_errors(k2);
    auto k3 = get_prev_char32_error_message<char32_t>();
    local_test_errors(k3);
    auto k4 = get_prev_char32_error_message<wchar_t>();
    local_test_errors(k4);
}

int
main(
    int   argc,
    char* argv[]
)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    return Catch::Session().run(argc, argv);
}