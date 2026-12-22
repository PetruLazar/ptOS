#pragma once
#include <string.h>

namespace ACPI
{
	void InitializeSSDT();

	void DumpSSDT(const std::string16& destPath);
}