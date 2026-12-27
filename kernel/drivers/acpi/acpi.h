#pragma once
#include "tables/fadt.h"
#include "tables/dsdt.h"
#include "tables/madt.h"
#include "tables/ssdt.h"

namespace ACPI
{
	void Initialize();
	void CleanUp();

	void listRootEntries();

	void DisplayRootNamespace();

	void DevTmp();
}