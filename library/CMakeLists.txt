# Guard against rebuilding by accident.
if(NOT DEFINED UNICODE_BRIDGE_LIBRARY_INCLUDED)
  set(UNICODE_BRIDGE_LIBRARY_INCLUDED TRUE)
  # Set library name so that, if we change it, we only have to change this line
  set(UNICODE_BRIDGE_LIBRARY_NAME unicode_bridge)
  set(UNICODE_BRIDGE_NESTED_LIBRARY_NAME unicode_bridge::unicode_bridge)

  # Set the header files variable. This is a list of all the header files.
  set(UNICODE_BRIDGE_INTERNAL_HEADERS
  # Contains everything the library exposes. Most users will use this.
    include/unicode_bridge.hpp
  # Macro files. One at the start of each file, one at the end.
    include/unicode_bridge/detail/define_macros.hpp
    include/unicode_bridge/detail/undefine_macros.hpp
  # Contains the concepts exposed by unicode_bridge.
    include/unicode_bridge/concepts.hpp
  # Contains the constants exposed by unicode_bridge.
    include/unicode_bridge/constants.hpp
  # Contains the unchecked ASCII casts, and char8_t to char views.
    include/unicode_bridge/cast.hpp
  # Contains the error types, their messages, the exceptions and
  # value_or_throw.
    include/unicode_bridge/errors.hpp
  # Contains the conversions to and from formatted (escaped) strings, and
  # focused_string.
    include/unicode_bridge/formatted_unicode.hpp
  # Contains Unicode and ASCII conversion, and next_char32/prev_char32.
    include/unicode_bridge/conversion.hpp
  # Contains the Unicode and ASCII validation functions, and count_chars.
    include/unicode_bridge/validation.hpp
  # Contains character properties, such as is_whitespace.
    include/unicode_bridge/properties.hpp
  # Contains unicode_print.
    include/unicode_bridge/unicode_print.hpp
  # Internal: the error types, with message() declared only.
    include/unicode_bridge/detail/error_types.hpp
  # Internal: encoding and decoding of UTF-8, UTF-16 and UTF-32.
    include/unicode_bridge/detail/codec.hpp
  # Internal: the code behind formatted_unicode.hpp.
    include/unicode_bridge/detail/formatted_unicode.hpp
  # Internal: helpers used to build the error messages.
    include/unicode_bridge/detail/message_text.hpp
  )
  
  source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/.. FILES
    ${UNICODE_BRIDGE_INTERNAL_HEADERS}
  )
  
  # Header-only: an INTERFACE library has nothing to compile or link, so CMake
  # never needs to know a linker language. Every property must be INTERFACE.
  add_library(${UNICODE_BRIDGE_LIBRARY_NAME} INTERFACE)
  add_library(${UNICODE_BRIDGE_NESTED_LIBRARY_NAME} ALIAS ${UNICODE_BRIDGE_LIBRARY_NAME})
  
  target_sources(${UNICODE_BRIDGE_LIBRARY_NAME}
    PUBLIC
      FILE_SET public_headers TYPE HEADERS
      BASE_DIRS include
      FILES ${UNICODE_BRIDGE_INTERNAL_HEADERS}
  )

  target_compile_features(${UNICODE_BRIDGE_LIBRARY_NAME} INTERFACE cxx_std_23)
endif()