#pragma once
#include "tables/fadt.h"
#include "tables/dsdt.h"
#include "tables/madt.h"
#include "tables/ssdt.h"
#include "acpitypes.h"

namespace ACPI
{
	void Initialize();
	void CleanUp();

	void listRootEntries();

	void DisplayRootNamespace();

	bool GetPCIRoutingTable(PCIInterruptTable& routTable);
	bool PCIInterruptLinkDevice_GetPossibleSettings(void* PCIlinkDevice, ResourceBuffer& res);
	bool PCIInterruptLinkDevice_GetCurrentSettings(void* PCIlinkDevice, ResourceBuffer& res);

	void DevTmp();
}