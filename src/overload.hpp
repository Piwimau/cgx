#ifndef CGX_OVERLOAD_HPP
#define CGX_OVERLOAD_HPP

namespace cgx {

/**
 * @brief A helper to simplify overloading using lambdas.
 *
 * @tparam ...Ts The types being overloaded on.
 */
template<typename... Ts>
struct Overload : Ts... {
    using Ts::operator()...;
};

}

#endif
