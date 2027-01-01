#pragma once
/**
 * @file
 * @brief unicode_print: printing Unicode strings to a std::ostream.
 */
#include <algorithm>
#include <iterator>
#include <ostream>
#include <string>
#include "unicode_bridge/detail/codec.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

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
    /*!
     * @brief Writes the object's string_view to out, an output iterator that
     * can write `char`..
     *
     * Depending on `CharT`, this function works as follows. UTF-8 input is
     * copied through unchanged. For UTF-16, UTF-32 and wchar_t input, each
     * character is decoded and re-encoded as UTF-8. Values above U+10FFFF
     * cannot be encoded and are replaced with U+FFFD. Lone surrogates are
     * encoded as UTF-8 anyway, producing invalid UTF-8, rather than being
     * rejected.
     *
     * @tparam Out The output iterator's type.
     * @param out_arg The output iterator.
     * @return The output iterator, advanced past the written characters.
     */
    template <typename Out>
    requires std::output_iterator<Out, char>
    constexpr Out
        write_to(Out out_arg) const;
public:
    /*!
     * @brief Constructor.
     * @param str_arg The string to print. It is not copied, so it must outlive
     * this object.
     */
    [[nodiscard]]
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
    [[nodiscard]]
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
template <typename CharT>
requires char_type_is_unicode_c<CharT>
template <typename Out>
requires std::output_iterator<Out, char>
constexpr Out
    unicode_print<CharT>::write_to(
        Out out_arg
    ) const
{
    using namespace std;
    using namespace UB_NS_INTERNAL;
    using namespace UB_NS_CONST;
    auto emit = [&](char32_t cp)
    {
        if (cp > char32_limit<char32_t>)
        {
            cp = U'\uFFFD';
        }
        out_arg = encode_char32<char>(cp, out_arg);
    };

    constexpr bool same_encoding = sizeof(CharT) == sizeof(char);
    if constexpr (same_encoding)
    {
        return ranges::transform(
                   _str,
                   out_arg,
                   [](const CharT c)
                   {
                       return static_cast<char>(c);
                   }
        ).out;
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
    write_to(std::back_inserter(rv));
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
    const auto iterator_var
        = u_print_arg.write_to(std::ostreambuf_iterator<char>(ostream_arg));
    if (iterator_var.failed())
    {
        ostream_arg.setstate(std::ios_base::badbit);
    }
    return ostream_arg;
}

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
