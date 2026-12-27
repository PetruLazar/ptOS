#pragma once
#include <string.h>

namespace ACPI
{
	namespace SSDT
	{
		void Initialize();
	
		void Dump(const std::string16& destPath);
	}
}