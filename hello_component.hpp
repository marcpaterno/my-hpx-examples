#ifndef HELLO_COMPONENT_HPP
#define HELLO_COMPONENT_HPP

#include <hpx/include/actions.hpp>
#include <hpx/include/components.hpp>

/// @brief A simple HPX component that provides distributed computing
/// capability.
///
/// hello_component is an HPX component that demonstrates the basic pattern for
/// creating distributed objects in HPX. It provides remote actions that can be
/// invoked from any locality in the distributed system.
///
/// This component currently provides a simple calculation action that returns
/// the value 42, serving as a baseline for testing and learning HPX's component
/// model and action system.
///
/// Key features:
/// - Inherits from hpx::components::component_base for HPX component
/// functionality
/// - Provides the calculate action which can be invoked remotely
/// - Can be instantiated across multiple localities in a distributed setting
///
/// @sa hello_component::calculate The action type for performing calculations
class hello_component
  : public hpx::components::component_base<hello_component> {
public:
  /// @brief Default constructor. Components must have a default constructor
  /// so that they can be created by the HPX runtime.
  hello_component() = default;

  /// @brief Perform a calculation and return the result.
  ///
  /// This method serves as the implementation for the calculate action.
  /// In a real application, this would contain the actual computation logic.
  ///
  /// @return int64_t
  int64_t do_calculation() const;

  /// @brief Define the action for HPX runtime.
  ///
  /// This macro creates the hello_component::calculate action type that can
  /// be invoked remotely. The action wraps the do_calculation method and
  /// enables it to be called on remote objects.
  HPX_DEFINE_COMPONENT_ACTION(hello_component, do_calculation, calculate);
};

/// @brief Register the calculate action with HPX.
///
/// This macro registers the calculate action with the HPX runtime system,
/// enabling serialization and remote invocation. The registration name
/// hello_component_calculate follows HPX naming conventions.
HPX_REGISTER_ACTION_DECLARATION(hello_component::calculate,
                                hello_component_calculate);

#endif // HELLO_COMPONENT_HPP
