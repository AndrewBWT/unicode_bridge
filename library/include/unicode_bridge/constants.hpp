#pragma once
/**
 * @file
 * @brief Unicode constants (the constants namespace).
 */
#include "unicode_bridge/concepts.hpp"
#include "unicode_bridge/detail/define_macros.hpp"

UNICODE_BRIDGE_NS_BEGIN

UNICODE_BRIDGE_CONSTANTS_NS_BEGIN

/*!
 * @brief Variable template for the ASCII limit.
 * @tparam T The value's type parameter.
 */
template <typename T>
requires is_char_type_c<T> && (sizeof(T) >= 1)
inline constexpr T ascii_limit = 0x7F;
/*!
 * @brief Variable template for the highest value two UTF-8 characters can
 * represent.
 * @tparam T The value's type parameter.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
inline constexpr T two_char8_limit = 0x7FF;
/*!
 * @brief Variable template for the lower limit of the lower surrogate values.
 * @tparam T The value's type parameter.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
inline constexpr T low_surrogate_lower_value = 0xDC00;
/*!
 * @brief Variable template for the upper limit of the lower surrogate values.
 * @tparam T The value's type parameter.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
inline constexpr T low_surrogate_upper_value = 0xDFFF;
/*!
 * @brief Variable template for the lower limit of the higher surrogate values.
 * @tparam T The value's type parameter.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
inline constexpr T high_surrogate_lower_value = 0xD800;
/*!
 * @brief Variable template for the upper limit of the higher surrogate values.
 * @tparam T The value's type parameter.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
inline constexpr T high_surrogate_upper_value = 0xDBFF;
/*!
 * @brief Variable template for the highest value a UTF-16 character can
 * represent, also the highest value three UTF-8 characters can represent.
 * @tparam T The value's type parameter.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 2)
inline constexpr T single_char16_limit_and_three_char8_limit = 0xFFFF;
/*!
 * @brief Variable template for the offset value used when converting UTF-16 to
 * UTF-32.
 * @tparam T The value's type parameter.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 4)
inline constexpr T char16_offset_for_char32_conversion = 0x1'0000;
/*!
 * @brief Variable template for the the Unicode character limit constant.
 * @tparam T The value's type parameter.
 */
template <typename T>
requires char_type_is_unicode_c<T> && (sizeof(T) >= 4)
inline constexpr T char32_limit = 0x10'FFFF;

UNICODE_BRIDGE_CONSTANTS_NS_END

UNICODE_BRIDGE_NS_END

#include "unicode_bridge/detail/undefine_macros.hpp"
