#include "hello_component.hpp"

int64_t
hello_component::do_calculation() const
{
  return 42;
}

HPX_REGISTER_COMPONENT(hpx::components::component<hello_component>,
                       hello_component);
HPX_REGISTER_ACTION(hello_component::calculate, hello_component_calculate);
