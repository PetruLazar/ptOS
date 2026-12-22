#pragma once
#include <string.h>

namespace ACPI
{
	void InitializeDSDT();
	void DisplayDSDT();

	void DumpDSDT(const std::string16& destPath);
}