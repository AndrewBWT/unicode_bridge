// No include guard: included at the start of each unicode_bridge header, after
// its other includes, and undone by undefine_macros.hpp at its end.

// ---- Macros ----

/*!
 * @brief Macro for name of unicode_bridge's main namespace.
 */
#define UNICODE_BRIDGE_NAMESPACE          unicode_bridge
/*!
 * Macro for the name of unicode_bridge's constant namespace.
 */
#define UNICODE_BRIDGE_CONST_NAMESPACE    constants
/// @cond
/*!
 * @brief Macro identifying the name of unicode_bridge's internal namespace.
 */
#define UNICODE_BRIDGE_NAMESPACE_INTERNAL internal
/*!
 * @brief Complete namespace for the internal namespace.
 */
#define UB_NS_INTERNAL \
    UNICODE_BRIDGE_NAMESPACE::UNICODE_BRIDGE_NAMESPACE_INTERNAL
/*!
 * @brief Complete namespace for the constant namespace.
 */
#define UB_NS_CONST UNICODE_BRIDGE_NAMESPACE::UNICODE_BRIDGE_CONST_NAMESPACE
/*!
 * @brief Macro that opens unicode_bridge's main namespace.
 */
#define UNICODE_BRIDGE_NS_BEGIN        \
    namespace UNICODE_BRIDGE_NAMESPACE \
    {
/*!
 * @brief Macro that closes unicode_bridge's main namespace.
 */
#define UNICODE_BRIDGE_NS_END }
/*!
 * @brief Macro that opens unicode_bridge's constants namespace.
 */
#define UNICODE_BRIDGE_CONSTANTS_NS_BEGIN    \
    namespace UNICODE_BRIDGE_CONST_NAMESPACE \
    {
/*!
 * @brief Macro that closes unicode_bridge's constants namespace.
 */
#define UNICODE_BRIDGE_CONSTANTS_NS_END }
/*!
 * @brief Macro that opens unicode_bridge's internal namespace.
 */
#define UNICODE_BRIDGE_INTERNAL_NS_BEGIN        \
    namespace UNICODE_BRIDGE_NAMESPACE_INTERNAL \
    {
/*!
 * @brief Macro that closes unicode_bridge's internal namespace.
 */
#define UNICODE_BRIDGE_INTERNAL_NS_END }

/*!
 * @brief Macro used to call static_assert.
 *
 * Some compilers before C++23 would always compile a static_assert, even in if
 * constexpr code where it should not be compiled. This macro uses
 * dependent_false to ensure that its compilation is delayed.
 *
 * @param type_arg A template parameter used for dependent_false, to ensure
 * its compilation is delayed.
 * @param msg_arg The message the static_assert shows.
 */
#define UNICODE_BRIDGE_STATIC_ASSERT(type_arg, msg_arg) \
    static_assert(::UB_NS_INTERNAL::dependent_false<type_arg>, msg_arg)
/// @endcond
