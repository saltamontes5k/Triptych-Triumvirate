#include "housing_inventory_bridge.h"
#include <mutex>
#include <stdexcept>
#include <thread>
namespace Housing::InventoryBridge {
namespace {
std::mutex thread_mutex;
std::thread::id zone_thread;
bool registered = false;
}
bool IsRegisteredZoneThread() noexcept {
	std::lock_guard<std::mutex> lock(thread_mutex);
	return registered && std::this_thread::get_id() == zone_thread;
}
void RegisterZoneThreadAtSafeStartup() {
	std::lock_guard<std::mutex> lock(thread_mutex);
	if (registered && zone_thread != std::this_thread::get_id())
		throw std::logic_error("Housing zone thread already bound");
	zone_thread = std::this_thread::get_id();
	registered = true;
}
}
