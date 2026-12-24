#pragma once
// H1: only the zone-thread registration used by ZoneReservation. The full
// Housing::InventoryBridge lands with the housing runtime port.
namespace Housing::InventoryBridge {
void RegisterZoneThreadAtSafeStartup();
bool IsRegisteredZoneThread() noexcept;
}
