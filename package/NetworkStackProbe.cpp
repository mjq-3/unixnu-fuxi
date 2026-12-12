// SPDX-License-Identifier: BSD-2-Clause-Patent
// Keeps the netstack counters and the probe entry point that LegacyDisplayProbe.cpp
// uses for its [fuxi-snap-io] telemetry.
//
// package/WifiNet.cpp already registers IONetworkStack and IONetworkStackUserClient in
// full, so defining them here as well produced duplicate symbols for the classes, their
// metaclasses and their operators. fuxi_network_stack_probe() below takes the same
// early-exit path it always did: it looks the classes up by name first, finds WifiNet's
// registrations, sets fuxi_netstack_state = 2 and returns.
#include <IOKit/IOLib.h>
#include <IOKit/IOService.h>
#include <libkern/c++/OSMetaClass.h>

extern "C" volatile int fuxi_netstack_state = 0;
extern "C" volatile uint32_t fuxi_netstack_opens = 0, fuxi_netstack_props = 0;

extern "C" void fuxi_network_stack_probe(void) {
    if (fuxi_netstack_state == 1) return;
    static const char *const kNames[2] = {"IONetworkStack", "IONetworkStackUserClient"};
    for (const char *name : kNames) {
        const OSSymbol *sym = OSSymbol::withCString(name);
        const bool exists = sym && OSMetaClass::getMetaClassWithName(sym);
        OSSafeReleaseNULL(sym);
        if (exists) {
            fuxi_netstack_state = 2;
            printf("fuxi-netstack: %s already registered\n", name);
            return;
        }
    }
    // Nothing to load: WifiNet owns the classes.
    fuxi_netstack_state = 2;
}