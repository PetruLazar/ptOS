#include "dsdt.h"
#include "fadt.h"
#include "../aml/aml.h"
#include <iostream.h>
#include "../../../core/filesystem/filesystem.h" // temporary inclusion

namespace ACPI
{
	class DSDT : public DefinitionBlockSDT { };

	DSDT* dsdt = nullptr;

	void InitializeDSDT()
	{
		// DSDT is taken from FADT, but it could also be pointed to directly by the RSDT
		volatile FADT* fadt = GetFADT();
		if (fadt != nullptr)
		{
			if (fadt->ContainsField(fadt->x_dsdt) && (void* volatile&)fadt->x_dsdt != nullptr)
			{
				dsdt = (DSDT*)(void* volatile&)fadt->x_dsdt;
			}
			else 
			{
				dsdt = (DSDT*)(ull)fadt->dsdt;
			}

			AML::LoadDefinitionBlock(dsdt);
		}
	}
	void DisplayDSDT()
	{
		if (dsdt == nullptr) return;

		AML::DisplayDefinitionBlock(dsdt);
	}

	void DumpDSDT(const std::string16& destPath)
	{
		// build the full path
		std::string16 path = destPath + u"/dsdt.bin";

		// exit if not DSDT was found
		if (dsdt == nullptr)
		{
			std::cout << "DSDT not found.\n";
			return;
		}

		// try to write the file
		Filesystem::result res = Filesystem::WriteFile(path, (byte*)dsdt, dsdt->header.length);

		// if file is not found, try to create it
		if (res == Filesystem::result::fileDoesNotExist)
			res = Filesystem::CreateFile(path, (byte*)dsdt, dsdt->header.length);

		// handle result
		if (res != Filesystem::result::success)
		{
			std::cout << "File write failed: " << Filesystem::resultAsString(res) << '\n';
		}
		else
		{
			std::cout << "File write finished.\n";
		}
	}
}