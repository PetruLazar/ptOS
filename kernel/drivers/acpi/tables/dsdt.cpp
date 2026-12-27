#include "dsdt.h"

#include "../acpiinternal.h"
#include "../aml/aml.h"
#include "../../../core/filesystem/filesystem.h" // temporary inclusion

namespace ACPI
{
	namespace DSDT
	{
		class DSDT : public DefinitionBlockSDT { };
		
		const DSDT* dsdt = nullptr;

		void Initialize()
		{
			// DSDT is taken from FADT, but it could also be pointed to directly by the RSDT
			dsdt = (const DSDT*)FADT::GetDSDT();
			if (dsdt != nullptr)
			{
				AML::LoadDefinitionBlock(dsdt);
			}
		}

		void Dump(const std::string16& destPath)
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


}