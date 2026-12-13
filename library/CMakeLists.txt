# Guard against rebuilding by accident.
if(NOT DEFINED UNICODE_BRIDGE_LIBRARY_INCLUDED)
  set(UNICODE_BRIDGE_LIBRARY_INCLUDED TRUE)
  # Set library name so that, if we change it, we only have to change this line
  set(UNICODE_BRIDGE_LIBRARY_NAME unicode_bridge)
  set(UNICODE_BRIDGE_NESTED_LIBRARY_NAME unicode_bridge::unicode_bridge)

  # Set the header files variable. This is a list of all the header files.
  set(UNICODE_BRIDGE_INTERNAL_HEADERS
  # Contains everything the library exposes. Most will use this.
    include/unicode_bridge.hpp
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