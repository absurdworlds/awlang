#ifndef aw_script_utility_location_guard_h
#define aw_script_utility_location_guard_h

#include <aw/script/utility/location.h>

#include <utility>

namespace aw::script {

//! Changes the current location, and restores the previous one at the end of the scope
struct [[nodiscard]] location_guard {
	location_guard(location& current, location loc)
		: current(current), previous(std::exchange(current, loc))
	{}

	~location_guard() { current = previous; }

	location_guard(const location_guard&) = delete;
	location_guard& operator=(const location_guard&) = delete;

private:
	location& current;
	location previous;
};

} // namespace aw::script

#endif // aw_script_utility_location_guard_h
