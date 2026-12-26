# Guard against rebuilding by accident.
if(NOT DEFINED UNICODE_BRIDGE_DOCS_INCLUDED)
  set(UNICODE_BRIDGE_DOCS_INCLUDED TRUE)

  # Asked for explicitly (the option is off by default), so a missing Doxygen
  # is an error rather than a skip.
  find_package(Doxygen REQUIRED)

  # Every DOXYGEN_<NAME> variable becomes <NAME> in the Doxyfile that
  # doxygen_add_docs writes, so there is no Doxyfile in the repository.
  # Variables are directory-scoped: these stay in docs/.
  set(DOXYGEN_PROJECT_NAME "unicode_bridge")
  set(DOXYGEN_PROJECT_NUMBER ${PROJECT_VERSION})
  set(DOXYGEN_PROJECT_BRIEF "A C++ library for Unicode conversion and validation.")
  set(DOXYGEN_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
  set(DOXYGEN_USE_MDFILE_AS_MAINPAGE ${PROJECT_SOURCE_DIR}/README.md)
  set(DOXYGEN_GENERATE_HTML YES)
  set(DOXYGEN_GENERATE_LATEX NO)
  # Will ensure that warnings (e.g. unwritten docs for functions) cause a build failure.
  set(DOXYGEN_WARN_AS_ERROR FAIL_ON_WARNINGS)
  # If a parameter is missing, emit a warning.
  set(DOXYGEN_WARN_NO_PARAMDOC YES)
  # The internal namespace is not part of the documented API.
  set(DOXYGEN_EXCLUDE_SYMBOLS "unicode_bridge::internal")

  # The namespace macros: without these Doxygen sees no namespaces, and
  # everything lands in the global one. Only the macros listed here are
  # expanded; the rest are left as written.
  set(DOXYGEN_ENABLE_PREPROCESSING YES)
  set(DOXYGEN_MACRO_EXPANSION YES)
  set(DOXYGEN_EXPAND_ONLY_PREDEF YES)
  set(DOXYGEN_PREDEFINED
    "UNICODE_BRIDGE_NS_BEGIN=namespace unicode_bridge {"
    "UNICODE_BRIDGE_NS_END=}"
    "UNICODE_BRIDGE_INTERNAL_NS_BEGIN=namespace internal {"
    "UNICODE_BRIDGE_INTERNAL_NS_END=}"
    "UNICODE_BRIDGE_NAMESPACE=unicode_bridge"
    "UNICODE_BRIDGE_NAMESPACE_INTERNAL=internal"
    "UNICODE_BRIDGE_STATIC_ASSERT(type_arg,msg_arg)="
  )

  # Report what is missing documentation; set WARN_AS_ERROR to YES to make
  # the docs target fail on it.
  set(DOXYGEN_WARN_IF_UNDOCUMENTED YES)

  # A target of its own, not part of ALL: build it when you want the docs.
  doxygen_add_docs(unicode_bridge_docs
    ${PROJECT_SOURCE_DIR}/library/include
    ${PROJECT_SOURCE_DIR}/README.md
    ${PROJECT_SOURCE_DIR}/docs/design.dox
    ${PROJECT_SOURCE_DIR}/docs/groups.dox
    COMMENT "Generating unicode_bridge documentation"
  )
endif()
