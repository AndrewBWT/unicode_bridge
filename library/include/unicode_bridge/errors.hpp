#pragma once
/**
 * @file
 * @brief The error types, and their messages.
 */
#include "unicode_bridge/detail/error_types.hpp"
#include "unicode_bridge/detail/message_text.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

template <UB_NS_INTERNAL::position_style Position, typename String_Type>
requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
constexpr std::u8string
    basic_unicode_error::internal_message(
        const std::size_t  character_index_arg,
        const String_Type& string_arg
    ) const noexcept
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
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
            is_surrogate(char32_character)
                ? u8" falls within the surrogate range"
                : u8" exceeds the maximum valid codepoint"
        );
        msg.append(u8", it ");
        msg.append(ending_msg());
    };
    const u8string codepoint_as_hex
        = make_hex_from_char<hex_padding::min_four, str_prefix::unicode_plus>(
            char32_character
        );
    auto begin_str
        = [&](const u8string& chars_as_hex, const size_t n_code_units)
    {
        msg.append(generic_begin_str<Position>(
            character_index_arg,
            chars_as_hex,
            n_code_units,
            character_type,
            string_arg
        ));
    };
    using enum basic_unicode_error::basic_unicode_error_code;
    switch (error_code)
    {
    case invalid_utf32_code_point:
    {
        begin_str(
            make_hex_from_char<hex_padding::min_four, str_prefix::zero_x>(
                char32_character
            ),
            1
        );
        msg.append(u8" decodes to ");
        msg.append(codepoint_as_hex);
        msg.append(u8". However, ");
        utf32_invalid(codepoint_as_hex);
        break;
    }
    case overlong_encoding:
    {
        u8string char_as_u8;
        add_char_to_unicode_string(char32_character, char_as_u8);
        begin_str(chars_to_hex(u8_code_points, auxiliary_data), auxiliary_data);
        msg.append(u8" form a ");
        msg.append(small_number_as_string(auxiliary_data));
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
        begin_str(chars_to_hex(u8_code_points, auxiliary_data), auxiliary_data);
        msg.append(u8" form a ");
        msg.append(small_number_as_string(auxiliary_data));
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

template <UB_NS_INTERNAL::position_style Position, typename String_Type>
requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
constexpr std::u8string
    forward_scan_unicode_error::message(
        const std::size_t  character_index_arg,
        const String_Type& string_arg
    ) const noexcept
{
    using enum forward_scan_unicode_error_code;
    using namespace std;
    using namespace UB_NS_INTERNAL;
    u8string msg;
    auto     begin_str
        = [&](const u8string& chars_as_hex, const size_t n_code_units)
    {
        msg.append(generic_begin_str<Position>(
            character_index_arg,
            chars_as_hex,
            n_code_units,
            detail.character_type,
            string_arg
        ));
    };
    const auto& u8_code_points{detail.u8_code_points};
    switch (error_code)
    {
    case invalid_leading_byte:
    {
        begin_str(chars_to_hex(u8_code_points, 1), 1);
        msg.append(u8" was found to be an invalid leading byte. A valid UTF-8 "
                   u8"leading byte must be in one of the following ranges: ");
        msg.append(leading_byte_ranges_msg());
        msg.append(u8". As ");
        msg.append(
            make_hex_from_char<hex_padding::full_width, str_prefix::zero_x>(
                u8_code_points[0]
            )
        );
        msg.append(u8" falls outside all of these ranges, it cannot begin a "
                   u8"sequence representing a valid Unicode scalar value, and "
                   u8"the function was terminated.");
    }
    break;
    case truncated_sequence:
    {
        // auxiliary_data is the number of bytes found; the leading byte gives
        // the number expected.
        const size_t found    = detail.auxiliary_data;
        const size_t expected = utf8_sequence_length(u8_code_points[0]);
        const size_t missing  = expected - found;
        begin_str(chars_to_hex(u8_code_points, found), found);
        msg.append(
            found == 1 ? u8" was found to be a valid leading byte, indicating "
                         u8"the start of a "
                       : u8" form the start of a "
        );
        msg.append(small_number_as_string(expected));
        msg.append(u8"-byte sequence. However, the input ended after the ");
        msg.append(small_ordinal_as_string(found));
        msg.append(u8" code unit — ");
        msg.append(small_number_as_string(missing));
        msg.append(found == 1 ? u8"" : u8" further");
        msg.append(
            missing == 1 ? u8" continuation byte was expected but was not "
                           u8"present."
                         : u8" continuation bytes were expected but none were "
                           u8"present."
        );
        msg.append(u8" As the sequence is incomplete, it ");
        msg.append(ending_msg());
    }
    break;
    case invalid_continuation_byte:
    {
        // auxiliary_data is the sequence's length. Every byte after the
        // leading byte that is not a continuation byte is invalid.
        const size_t     sequence_size = detail.auxiliary_data;
        array<size_t, 3> invalid_indexes{};
        size_t           n_invalid{0};
        for (size_t idx{1}; idx < sequence_size; ++idx)
        {
            if (not is_utf8_continuation_byte(u8_code_points[idx]))
            {
                invalid_indexes[n_invalid++] = idx;
            }
        }
        u8string invalid_positions;
        u8string invalid_code_points;
        for (size_t idx{0}; idx < n_invalid; ++idx)
        {
            invalid_positions.append(list_separator(idx, n_invalid));
            invalid_code_points.append(list_separator(idx, n_invalid));
            invalid_positions.append(
                small_ordinal_as_string(invalid_indexes[idx] + 1)
            );
            invalid_code_points.append(
                make_hex_from_char<hex_padding::full_width, str_prefix::zero_x>(
                    u8_code_points[invalid_indexes[idx]]
                )
            );
        }
        begin_str(chars_to_hex(u8_code_points, sequence_size), sequence_size);
        msg.append(u8" form the start of a ");
        msg.append(small_number_as_string(sequence_size));
        msg.append(u8"-byte sequence. The ");
        msg.append(invalid_positions);
        msg.append(n_invalid == 1 ? u8" code unit (" : u8" code units (");
        msg.append(invalid_code_points);
        msg.append(
            n_invalid == 1
                ? u8") was expected to be a continuation byte, but was not — "
                : u8") were expected to be continuation bytes, but were not — "
        );
        msg.append(u8"a valid continuation byte must be inclusively between "
                   u8"0x80 and 0xBF. As ");
        if (n_invalid == 1)
        {
            msg.append(invalid_code_points);
            msg.append(u8" falls");
        }
        else
        {
            msg.append(n_invalid == 2 ? u8"both are" : u8"all three are");
        }
        msg.append(u8" outside this range, the sequence ");
        msg.append(ending_msg());
    }
    break;
    case high_surrogate_then_end_of_stream:
    {
        begin_str(chars_to_hex(detail.u16_code_points, 1), 1);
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
        begin_str(chars_to_hex(detail.u16_code_points, 2), 2);
        msg.append(
            u8" form the start of a surrogate pair. The first code unit ("
        );
        msg.append(
            make_hex_from_char<hex_padding::min_four, str_prefix::zero_x>(
                detail.u16_code_points[0]
            )
        );
        msg.append(u8") is a high surrogate, which must be followed by a low "
                   u8"surrogate inclusively between 0xDC00 and 0xDFFF. "
                   u8"However, the second code unit (");
        msg.append(
            make_hex_from_char<hex_padding::min_four, str_prefix::zero_x>(
                detail.u16_code_points[1]
            )
        );
        msg.append(u8") falls outside this range, and therefore the two code "
                   u8"units ");
        msg.append(ending_msg());
    }
    break;
    case unexpected_low_surrogate:
    {
        begin_str(chars_to_hex(detail.u16_code_points, 1), 1);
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
        msg.append(
            detail.internal_message<Position>(character_index_arg, string_arg)
        );
        break;
    case generic_error:
        // The wrapping error writes its own message.
        break;
    }
    return msg;
}

template <UB_NS_INTERNAL::position_style Position, typename String_Type>
requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
constexpr std::u8string
    unicode_conversion_error::message(
        const String_Type& str_arg
    ) const noexcept
{
    using namespace UB_NS_INTERNAL;
    return detail.message<position_style::string>(character_index, str_arg);
}

constexpr std::u8string
    unicode_conversion_error::message() const noexcept
{
    using namespace UB_NS_INTERNAL;
    return message<position_style::string>(std::monostate{});
}

template <typename ArgType>
requires unicode_string_or_char_c<ArgType>
constexpr std::u8string
    unicode_conversion_error::message(
        ArgType str_arg
    ) const noexcept
{
    using namespace UB_NS_INTERNAL;
    return message<position_style::string>(as_string_view(str_arg));
}

template <UB_NS_INTERNAL::position_style Position, typename String_Type>
requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
constexpr std::u8string
    from_formatted_string_error::message_internal(
        const String_Type& string_type_arg
    ) const
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    using enum error_code_enum;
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
    const bool ascii_output
        = (character_output_type == character_type_enum::ascii);
    // Returns the escape letter and the anchor sequence for a hex escape error.
    auto hex_escape_anchor = [&](const std::size_t n_digits_required_arg,
                                 const std::size_t n_digits_read_arg)
    {
        auto       escapes   = get_hex_escape_sequences(ascii_output);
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
            sequence.push_back(static_cast<char32_t>(hex_digits[idx]));
        }
        return make_pair(escape_it->first, sequence);
    };
    auto append_digits_read = [&](u8string& msg_arg, const size_t n_arg)
    {
        msg_arg.append(small_number_as_string(n_arg));
        msg_arg.append(
            n_arg == 1 ? u8" hexadecimal digit (\""
                       : u8" hexadecimal digits (\""
        );
        unchecked_ascii_append(
            msg_arg, std::string_view(hex_digits.data(), n_arg)
        );
        msg_arg.append(n_arg == 1 ? u8"\") was read" : u8"\") were read");
    };
    // The start of the message, describing the code units of sequence_arg.
    auto begin_str = [&](const std::u32string_view sequence_arg)
    {
        const auto [units_as_hex, n_units] = u32string_as_code_units_hex(
            sequence_arg, detail.detail.character_type
        );
        return generic_begin_str<Position>(
            character_index,
            units_as_hex,
            n_units,
            detail.detail.character_type,
            string_type_arg
        );
    };
    auto& char32 = detail.detail.char32_character;
    switch (error_code)
    {
    case unrecognised_escape_char:
    {
        const char32_t sequence[] = {U'\\', char32};
        u8string msg = begin_str(u32string_view(sequence, std::size(sequence)));
        msg.append(u8" form an escape sequence: a backslash followed by ");
        msg.append(
            make_hex_from_char<hex_padding::min_four, str_prefix::unicode_plus>(
                char32
            )
        );
        append_quoted_char(msg, char32);
        msg.append(
            ascii_output && (char32 == U'u' || char32 == U'U')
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
        return u8string(end_iterator_msg());
    case reading_hex_end_of_input_found:
    {
        auto [letter, sequence] = hex_escape_anchor(
            this->n_hex_digits_required, this->n_hex_digits_read
        );
        // Anchor: backslash, letter, then every digit read.
        u8string msg = begin_str(sequence);
        msg.append(u8" form the start of the escape sequence '\\");
        msg.push_back(static_cast<char8_t>(letter));
        msg.append(u8"', which must be followed by exactly ");
        msg.append(small_number_as_string(this->n_hex_digits_required));
        msg.append(u8" hexadecimal digits. However, the input ended ");
        if (this->n_hex_digits_read == 0)
        {
            msg.append(u8"before any hexadecimal digits were read.");
        }
        else
        {
            msg.append(u8"after only ");
            append_digits_read(msg, this->n_hex_digits_read);
            msg.append(u8".");
        }
        msg.append(u8" As the escape sequence is incomplete, it cannot be "
                   u8"decoded, and the function was terminated.");
        return msg;
    }
    case escape_char_then_end_of_input:
    {
        u8string msg = begin_str(U"\\");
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
        const size_t n_digits_read     = this->n_hex_digits_read;
        const size_t n_digits_required = this->n_hex_digits_required;
        auto [letter, sequence]
            = hex_escape_anchor(n_digits_required, n_digits_read);
        sequence.push_back(char32); // include the offending character
        u8string msg = begin_str(sequence);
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
            append_digits_read(msg, n_digits_read);
            msg.append(u8", the next character, ");
        }
        msg.append(
            make_hex_from_char<hex_padding::min_four, str_prefix::unicode_plus>(
                char32
            )
        );
        append_quoted_char(msg, char32);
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
        const size_t n_digits           = this->n_hex_digits_required;
        const auto [letter, sequence]   = hex_escape_anchor(n_digits, n_digits);
        const u8string codepoint_as_hex = make_hex_from_char<
            hex_padding::min_four,
            str_prefix::unicode_plus>(char32);
        const u8string_view output_name = utf_standard(character_output_type);

        u8string            msg         = begin_str(sequence);
        msg.append(u8" form the escape sequence '\\");
        msg.push_back(static_cast<char8_t>(letter));
        unchecked_ascii_append(
            msg, std::string_view(hex_digits.data(), n_digits)
        );
        msg.append(u8"', which encodes the value ");
        msg.append(codepoint_as_hex);
        msg.append(u8". However, the output type is UTF-");
        msg.append(output_name);
        if (character_output_type == character_type_enum::utf16_wchar)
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
        const size_t n_digits_read     = this->n_hex_digits_read;
        const size_t n_digits_required = this->n_hex_digits_required;
        const size_t escape_pos        = character_index;
        const size_t bad_unit_pos      = escape_pos + 2 + n_digits_read;
        const auto [letter, sequence]
            = hex_escape_anchor(n_digits_required, n_digits_read);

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
            append_digits_read(msg, n_digits_read);
            msg.append(u8", the next character could not be decoded. ");
        }
        msg.append(
            detail.template message<Position>(bad_unit_pos, string_type_arg)
        );
        return msg;
    }
    case escape_char_then_unable_to_extract_unicode:
    {
        const size_t escape_pos   = character_index;
        const size_t bad_unit_pos = escape_pos + 1; // backslash is one unit

        u8string     msg          = u8"The ";
        msg.append(positive_integer_to_placement(escape_pos + 1));
        msg.append(
            u8" code unit is a backslash, which begins an escape "
            u8"sequence. However, the character immediately following it "
            u8"could not be decoded. "
        );
        msg.append(
            detail.template message<Position>(bad_unit_pos, string_type_arg)
        );
        return msg;
    }
    case invalid_unicode_char:
        return detail.template message<Position>(
            character_index, string_type_arg
        );
    case ascii_out_of_range:
    {
        const auto [units_as_hex, n_units] = u32string_as_code_units_hex(
            u32string_view(&char32, 1), detail.detail.character_type
        );
        const u8string codepoint_as_hex = make_hex_from_char<
            hex_padding::min_four,
            str_prefix::unicode_plus>(char32);

        u8string msg = generic_begin_str<Position>(
            character_index,
            units_as_hex,
            n_units,
            detail.detail.character_type,
            string_type_arg
        );
        msg.append(n_units == 1 ? u8" encodes" : u8" encode");
        msg.append(u8" the Unicode scalar value ");
        msg.append(codepoint_as_hex);
        append_quoted_char(msg, char32);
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

template <typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::contiguous_iterator<IteratorType>
constexpr std::u8string
    from_formatted_string_error::message(
        IteratorType itt_begin_arg,
        IteratorType itt_end_arg
    ) const
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    return message_internal<position_style::string>(
        basic_string_view(itt_begin_arg, itt_end_arg)
    );
}

constexpr std::u8string
    from_formatted_string_error::message() const
{
    using namespace UB_NS_INTERNAL;
    return message_internal<position_style::string>(std::monostate{});
}

template <typename ArgType>
requires unicode_string_or_char_c<ArgType>
constexpr std::u8string
    from_formatted_string_error::message(
        ArgType str_arg
    ) const noexcept
{
    using namespace UB_NS_INTERNAL;
    return message_internal<position_style::string>(as_string_view(str_arg));
}
template <UB_NS_INTERNAL::position_style Position, typename String_Type>
requires UB_NS_INTERNAL::is_complete_ascii_string_arg_type_c<String_Type>
constexpr std::u8string
    ascii_to_unicode_error::message(
        const String_Type& str_arg
    ) const
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    const u8string char_as_hex
        = make_hex_from_char<hex_padding::full_width, str_prefix::zero_x>(
            character
        );
    u8string msg;
    msg.append(u8"The ");
    msg.append(positive_integer_to_placement(index + 1));
    msg.append(u8" character (");
    msg.append(char_as_hex);
    msg.append(u8") in the ASCII input ");
    if constexpr (not std::same_as<String_Type, std::monostate>)
    {
        msg.append(u8"(\"");
        make_focused_string_info(str_arg, index, 1)
            .to_formatted_string_append(str_arg, msg);
        msg.append(u8"\") ");
    }
    msg.append(u8"passed to the function was found to be invalid ASCII. This "
               u8"function can only convert ASCII to Unicode — that is, "
               u8"character values inclusively between 0x00 and 0x7F. As ");
    msg.append(char_as_hex);
    msg.append(u8" falls outside this "
               u8"range, it cannot be converted to Unicode, and the function "
               u8"was terminated.");
    return msg;
}

template <typename ArgType>
requires ascii_string_or_char_c<ArgType>
constexpr std::u8string
    ascii_to_unicode_error::message(
        ArgType str_arg
    ) const noexcept
{
    using namespace UB_NS_INTERNAL;
    return message<position_style::string>(as_string_view(str_arg));
}

constexpr std::u8string
    ascii_to_unicode_error::message() const
{
    using namespace UB_NS_INTERNAL;
    return message<position_style::forward_iterator>(std::monostate{});
}

template <typename String_Type>
requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
constexpr std::u8string
    unicode_to_ascii_error::internal_message(
        String_Type str_arg
    ) const
{
    using enum unicode_to_ascii_error_code;
    using namespace std;
    using namespace UB_NS_INTERNAL;
    u8string msg;
    auto&    basic_error_data{detail.detail.detail};
    auto     print_func = [&]()
    {
        const u8string codepoint_as_hex = make_hex_from_char<
            hex_padding::min_four,
            str_prefix::unicode_plus>(basic_error_data.char32_character);
        msg.append(u8" encode");
        msg.append(basic_error_data.auxiliary_data == 1 ? u8"s" : u8"");
        msg.append(u8" the Unicode scalar value ");
        msg.append(codepoint_as_hex);
        append_quoted_char(msg, basic_error_data.char32_character);
        msg.append(
            u8". However, this function converts Unicode to ASCII — valid "
            u8"ASCII values are inclusively between U+0000 and U+007F. As "
        );
        msg.append(codepoint_as_hex);
        msg.append(u8" falls outside this range, it cannot be represented as "
                   u8"ASCII, and the function was terminated.");
    };
    switch (error_code)
    {
    case non_ascii_character_found:
    {
        const auto [units_as_hex, n_units] = u32string_as_code_units_hex(
            std::u32string_view(&basic_error_data.char32_character, 1),
            basic_error_data.character_type
        );
        msg.append(generic_begin_str<position_style::string>(
            detail.character_index,
            units_as_hex,
            n_units,
            basic_error_data.character_type,
            str_arg
        ));
        print_func();
        break;
    }
    case invalid_unicode_character:
        msg.append(detail.message<position_style::string>(str_arg));
        break;
    }
    return msg;
}

constexpr std::u8string
    unicode_to_ascii_error::message() const
{
    return internal_message(std::monostate{});
}

template <typename ArgType>
requires unicode_string_or_char_c<ArgType>
constexpr std::u8string
    unicode_to_ascii_error::message(
        ArgType str_arg
    ) const noexcept
{
    using namespace UB_NS_INTERNAL;
    return internal_message(as_string_view(str_arg));
}

template <UB_NS_INTERNAL::position_style Position, typename String_Type>
requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
constexpr std::u8string
    next_char32_error::message(
        const String_Type& str_arg
    ) const
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    using enum next_char32_error_code;
    switch (error_code)
    {
    case unicode_error:
        return detail.message<Position>(0, str_arg);
    case iterator_end:
        return u8string(end_iterator_msg());
    }
    return u8"";
}

template <typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::contiguous_iterator<IteratorType>
constexpr std::u8string
    next_char32_error::message(
        IteratorType itt_begin_arg,
        IteratorType itt_end_arg
    ) const
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    return message<position_style::forward_iterator>(
        basic_string_view(itt_begin_arg, itt_end_arg)
    );
}

constexpr std::u8string
    next_char32_error::message() const
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    return message<position_style::forward_iterator>(std::monostate{});
}

template <typename String_Type>
requires UB_NS_INTERNAL::is_complete_unicode_string_arg_type_c<String_Type>
constexpr std::u8string
    prev_char32_error::message(
        const String_Type& string_type_arg
    ) const
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    using enum prev_char32_error_code;
    u8string msg;
    auto     begin_str = [&](const auto& code_units_arg, const size_t n_arg)
    {
        msg.append(generic_begin_str<position_style::backward_iterator>(
            0,
            chars_to_hex(code_units_arg, n_arg),
            n_arg,
            detail.character_type,
            string_type_arg
        ));
    };
    switch (error_code)
    {
    case base_unicode_error:
    {
        msg.append(detail.internal_message<position_style::backward_iterator>(
            0, string_type_arg
        ));
        break;
    }
    case no_valid_leading_byte_found:
        begin_str(detail.u8_code_points, 4);
        msg.append(u8" were scanned backwards. No valid leading byte was "
                   u8"found — a valid UTF-8 leading byte must be in one of the "
                   u8"following ranges: ");
        msg.append(leading_byte_ranges_msg());
        msg.append(u8". As none of the four code units fall within any of "
                   u8"these ranges, and the maximum number of continuation "
                   u8"bytes was scanned, it was determined that these code "
                   u8"units ");
        msg.append(ending_msg());
        break;
    case leading_byte_sequence_length_mismatch:
    {
        const size_t  n_continuation_found{detail.auxiliary_data};
        const size_t  total_units{n_continuation_found + 1};
        const char8_t leading_byte{detail.u8_code_points[0]};
        const size_t expected_sequence_length{utf8_sequence_length(leading_byte)
        };
        const size_t expected_continuation{expected_sequence_length - 1};
        const bool   is_ascii{expected_sequence_length == 1};
        begin_str(detail.u8_code_points, total_units);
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
                n_continuation_found == 1 ? u8" continuation byte was"
                                          : u8" continuation bytes were"
            );
            msg.append(u8" found succeeding it. As a single-byte character "
                       u8"cannot be part of a multi-byte sequence, these code "
                       u8"units ");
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
        const size_t  n_continuation_found{detail.auxiliary_data};
        const size_t  total_units{n_continuation_found + 1};
        const char8_t invalid_byte{detail.u8_code_points[0]};
        begin_str(detail.u8_code_points, total_units);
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
            msg.append(
                make_hex_from_char<hex_padding::full_width, str_prefix::zero_x>(
                    invalid_byte
                )
            );
            msg.append(u8") was found to be invalid — ");
        }
        msg.append(
            u8"a valid UTF-8 byte must be in one of the following ranges: "
            u8"0x00 to 0x7F (single-byte leading byte), 0x80 to 0xBF "
            u8"(continuation byte), 0xC2 to 0xDF (two-byte leading byte), "
            u8"0xE0 to 0xEF (three-byte leading byte), or 0xF0 to 0xF4 "
            u8"(four-byte leading byte). As "
        );
        msg.append(
            make_hex_from_char<hex_padding::full_width, str_prefix::zero_x>(
                invalid_byte
            )
        );
        msg.append(
            u8" falls outside all of these ranges, it cannot appear in a "
            u8"valid UTF-8 sequence, and the function was terminated."
        );
    }
    break;
    case iterator_begin_reached_before_leading_byte:
    {
        const size_t n_continuation_found{detail.auxiliary_data};
        begin_str(detail.u8_code_points, n_continuation_found);
        msg.append(
            n_continuation_found == 1 ? u8" was scanned backwards. "
                                      : u8" were scanned backwards. "
        );
        msg.append(
            n_continuation_found == 1 ? u8"It is a continuation byte, but "
                                      : u8"They are continuation bytes, but "
        );
        msg.append(u8"the beginning of the input was reached before a valid "
                   u8"leading byte was found. A valid UTF-8 leading byte must "
                   u8"be in one of the following ranges: ");
        msg.append(leading_byte_ranges_msg());
        msg.append(u8". As the input ends before such a byte is found, ");
        msg.append(
            n_continuation_found == 1 ? u8"this code unit "
                                      : u8"these code units "
        );
        msg.append(ending_msg());
    }
    break;
    case low_surrogate_then_start_of_stream:
    {
        begin_str(detail.u16_code_points, 1);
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
        begin_str(detail.u16_code_points, 2);
        msg.append(u8" form the end of a surrogate "
                   u8"pair. The second code unit (");
        msg.append(
            make_hex_from_char<hex_padding::full_width, str_prefix::zero_x>(
                detail.u16_code_points[1]
            )
        );
        msg.append(u8") is a low surrogate, which must be preceded by a high "
                   u8"surrogate inclusively between 0xD800 and 0xDBFF. "
                   u8"However, the first code unit (");
        msg.append(
            make_hex_from_char<hex_padding::full_width, str_prefix::zero_x>(
                detail.u16_code_points[0]
            )
        );
        msg.append(u8") falls outside this range, and therefore the two code "
                   u8"units ");
        msg.append(ending_msg());
        break;
    }
    case unexpected_high_surrogate:
    {
        begin_str(detail.u16_code_points, 1);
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

template <typename IteratorType>
requires char_type_is_unicode_c<std::iter_value_t<IteratorType>>
         && std::contiguous_iterator<IteratorType>
constexpr std::u8string
    prev_char32_error::message(
        IteratorType itt_end_arg,
        IteratorType itt_begin_arg
    ) const
{
    using namespace std;
    return message(basic_string_view(itt_begin_arg, itt_end_arg));
}

constexpr std::u8string
    prev_char32_error::message() const
{
    return message(std::monostate{});
}

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
