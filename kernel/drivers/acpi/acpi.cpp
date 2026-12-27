#include "acpiinternal.h"
#include "aml/aml.h"
#include "../../debug/verbose.h"
#include "../../cpu/ports.h"
#include "../pci.h"

using namespace std;

namespace ACPI
{
	static constexpr char RSDPsignature[] = "RSD PTR ";
	static constexpr uint RSDPsignatureLen = 8;

	const word* const EBDAbaseAddressPtr = (word*)0xffffffff8000040e;
	static constexpr uint maxEBDAsearch = 1024;

	const char* const mainBIOSlower = (char*)0x000E0000;
	const char* const mainBIOSupper = (char*)0x000FFFFF;

	class RSDP
	{
	public:
		const char signature[8];
		byte checksum;
		const char OEMId[6];
		byte revision;
		dword rsdtAddr;

		// revision 2.0 fields
		dword tableLength;
		qword xsdtAddr;
		byte extChecksum;
		byte reserved[3];
		
		inline byte doChecksum() { return ACPI::doChecksum((byte*)this, 20); }
		inline byte doChecksumV2() { return ACPI::doChecksum((byte*)this, 36); }
	};
	class RSDT : public GenericSDT
	{
	public:
		uint tableEntries[0];

		inline qword getEntryCount() { return (header.length - sizeof(header)) / 4; }
		inline bool checkSignature() { return GenericSDT::checkSignature("RSDT"); }
	};
	class XSDT : public GenericSDT
	{
	public:
		UnalignedField<qword> tableEntries[0];

		inline qword getEntryCount() { return (header.length - sizeof(header)) / 8; }
		inline bool checkSignature() { return GenericSDT::checkSignature("XSDT"); }
	};

	RSDP* rsdp = nullptr;

	RSDT* rsdt = nullptr;
	XSDT* xsdt = nullptr;

	ACPINamedObject* rootScope;

	class PredefinedScope : public ACPINamedObject
	{
	public:
		PredefinedScope() : ACPINamedObject(predefinedScopeType) { }

		virtual void DisplayContents(string& indentation) override
		{
			cout << indentation << "Scope (" << GetSimpleName() << ") {\n";
			indentation += "  ";
			for (auto elem : children) elem->DisplayContents(indentation);
			indentation.erase(indentation.length() - 2, 2);
			cout << indentation << "}\n";
		}
	};

	void LocateRootTable()
	{
		// locate RSDP
		const char* ebda = (const char*)((ull)(*EBDAbaseAddressPtr) << 4);
		if (rsdp == nullptr)
		{
			// search in EBDA
			for (const char* iterator_rsdp = ebda; iterator_rsdp < ebda + maxEBDAsearch; iterator_rsdp += 16)
			{
				rsdp = (RSDP*)iterator_rsdp;
				for (int j = 0; j < RSDPsignatureLen; j++)
				{
					if (iterator_rsdp[j] != RSDPsignature[j])
					{
						rsdp = nullptr;
						break;
					}
				}
				if (rsdp != nullptr)
					break;
			}
		}

		if (rsdp == nullptr)
		{
			// search in main BIOS area
			for (const char* iterator_rsdp = mainBIOSlower; iterator_rsdp < mainBIOSupper; iterator_rsdp += 16)
			{
				rsdp = (RSDP*)iterator_rsdp;
				for (int j = 0; j < RSDPsignatureLen; j++)
				{
					if (iterator_rsdp[j] != RSDPsignature[j])
					{
						rsdp = nullptr;
						break;
					}
				}
				if (rsdp != nullptr)
					break;
			}
		}

		if (rsdp == nullptr)
		{
			VERBOSE_LOG("ACPI RSDP not found. Skipping...\n");
			return;
		}
		
		// RSDP located; do some validation
		bool valid = true;

		// for now, only support version 0 directly
		if (rsdp->doChecksum() != 0) valid = false;
		if (rsdp->revision >= 2)
		{
			if (rsdp->doChecksumV2() != 0) valid = false;
		}

		if (!valid)
		{
			rsdp = nullptr;
			VERBOSE_LOG("ACPI RSDP validation failed. Skipping...\n");
			return;
		}

		GenericSDT *sdt;
		if (rsdp->revision >= 2)
		{
			// use XSDT
			xsdt = (XSDT*)rsdp->xsdtAddr;
			sdt = xsdt;

			if (xsdt->checkSignature() == false)
				valid = false;
		}
		else
		{
			// use RSDT
			rsdt = (RSDT*)(qword)rsdp->rsdtAddr;
			sdt = rsdt;

			if (rsdt->checkSignature() == false)
				valid = false;
		}

		// validate root table
		if (!valid || sdt->doChecksum() != 0)
		{
			xsdt = nullptr;
			rsdt = nullptr;
			VERBOSE_LOG("ACPI root table validation failed. Skipping...\n");
			return;
		}
	}
	void CreateACPIRootNamespace()
	{
		rootScope = new PredefinedScope();
		rootScope->add("_GPE", new PredefinedScope());
		rootScope->add("_PR_", new PredefinedScope());
		rootScope->add("_SB_", new PredefinedScope());
		rootScope->add("_SI_", new PredefinedScope());
		rootScope->add("_TZ_", new PredefinedScope());
	}

	void Initialize() // RSDP will come from EFI bootloader in the future
	{
		// locate root table pointer
		LocateRootTable();

		CreateACPIRootNamespace();

		if (rsdt != nullptr || xsdt != nullptr)
		{
			FADT::Initialize();
			MADT::Initialize();
			DSDT::Initialize();
			SSDT::Initialize();
		}
	}
	ACPINamedObject* GetRootNamespace() { return rootScope; }
	void CleanUp()
	{
		delete rootScope;
	}

	void listRootEntries()
	{
		if (xsdt != nullptr)
		{
			// parse XSDT
			cout << "XSDT content:\n";
			ull count = xsdt->getEntryCount();
			for (ull i = 0; i < count; i++)
			{
				GenericSDT* table = (GenericSDT*)(qword)xsdt->tableEntries[i];

				cout << "\tLocated " << string(table->header.signature, 4);
				if (table->doChecksum() != 0) cout << " (checksum failed)";
				cout << '\n';
			}
		}
		else if (rsdt != nullptr)
		{
			// parse RSDT
			cout << "RSDT content:\n";
			ull count = rsdt->getEntryCount();
			for (ull i = 0; i < count; i++)
			{
				GenericSDT* table = (GenericSDT*)(qword)rsdt->tableEntries[i];

				cout << "\tLocated " << string(table->header.signature, 4);
				if (table->doChecksum() != 0) cout << " (checksum failed)";
				cout << '\n';
			}
		}
		else
		{
			cout << "No root ACPI table found or validation failed.\n";
		}
	}

	GenericSDT* getTable(const char tableId[4], int idx)
	{
		GenericSDT* retVal = nullptr;
		if (xsdt != nullptr)
		{
			// parse XSDT
			ull count = xsdt->getEntryCount();
			for (ull i = 0; i < count; i++)
			{
				GenericSDT* table = (GenericSDT*)(qword)xsdt->tableEntries[i];

				if (table->checkSignature(tableId) && idx-- == 0)
				{
					retVal = table;
					break;
				}
			}
		}
		else if (rsdt != nullptr)
		{
			// parse RSDT
			ull count = rsdt->getEntryCount();
			for (ull i = 0; i < count; i++)
			{
				GenericSDT* table = (GenericSDT*)(qword)rsdt->tableEntries[i];

				if (table->checkSignature(tableId) && idx-- == 0)
				{
					retVal = table;
					break;
				}
			}
		}

		if (retVal != nullptr && retVal->doChecksum() != 0)
			retVal = nullptr;

		return retVal;
	}

	void ACPIField::DisplayContents(std::string &indentation)
	{
		std::string opRegionPath;
		opRegion->getFullPath(opRegionPath);
		std::cout << indentation << "Field (" << GetSimpleName() << ", OpRegion \"" << opRegionPath << "\", bits " << bitOffset << '-' << (bitOffset + bitLen - 1);
		if (isBuffer) std::cout << ", buffer";
		std::cout << ")\n";
	}
	void ACPIOpRegion::access(ull bitOffset, uint bitLen, ACPIField::AccessType accessType, ACPIField::UpdateRule updateRule, bool write, int64_t &val)
	{
		ull width;
		switch (accessType)
		{
		case ACPIField::anyAcc:
		case ACPIField::byteAcc:
			width = 1;
			break;
		case ACPIField::wordAcc:
			width = 2;
			break;
		case ACPIField::dwordAcc:
			width = 4;
			break;
		case ACPIField::qwordAcc:
			width = 8;
			break;
		}

		if (regionSpace == SystemIO && width == 8)
			width = 4; // the IO address space does not support 64 bits single transfers
		else if (regionSpace == PCI_Config)
			width = 4;

		// check if that access width is enoough, up to a maximum of QWord; disabled for now
		// while (width < 8)
		// {
		// 	uint startThisWidth = bitOffset / (width * 8);
		// 	uint endThisWidth = (bitOffset + bitLen - 1) / (width * 8);

		// 	uint startNextWidth = bitOffset / (width * 8 * 2);
		// 	uint endNextWidth = (bitOffset + bitLen - 1) / (width * 8 * 2);

		// 	if (endNextWidth - startNextWidth + 1 < endThisWidth - startThisWidth + 1)
		// 	width *= 2;
		// }
		uint currentBit = 0;
		uint startUnit = bitOffset / (width * 8);
		uint endUnit = (bitOffset + bitLen - 1) / (width * 8);

		if (write)
		{
			for (uint i = startUnit; i <= endUnit; i++)
			{
				uint currOffset = bitOffset - i * width * 8;
				uint currBitLen = (i + 1) * width * 8 - bitOffset;
				if (currBitLen > bitLen) currBitLen = bitLen;

				ull buff = val & ((ull)(-1) << (64 - currBitLen) >> (64 - currBitLen));
				ull fieldMask = ((ull)(-1) << (64 - currBitLen) >> (64 - currBitLen - currOffset));
				switch (regionSpace)
				{
				case SystemMemory:
				{
					switch (width)
					{
						case 1:
						{
							byte writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								byte oldValue = ((volatile byte*)regionOffset)[i];
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							((volatile byte*)regionOffset)[i] = writeValue;
							break;
						}
						case 2:
						{
							word writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								word oldValue = ((volatile word*)regionOffset)[i];
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							((volatile word*)regionOffset)[i] = writeValue;
							break;
						}
						case 4:
						{
							dword writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								dword oldValue = ((volatile dword*)regionOffset)[i];
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							((volatile dword*)regionOffset)[i] = writeValue;
							break;
						}
						case 8:
						{
							qword writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								qword oldValue = ((volatile qword*)regionOffset)[i];
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							((volatile qword*)regionOffset)[i] = writeValue;
							break;
						}
					}
					break;
				}
				case SystemIO:
				{
					switch (width)
					{
						case 1:
						{
							byte writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								byte oldValue = inb(regionOffset + i * width);
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							outb(regionOffset + i * width, writeValue);
							break;
						}
						case 2:
						{
							word writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								word oldValue = inw(regionOffset + i * width);
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							outw(regionOffset + i * width, writeValue);
							break;
						}
						case 4:
						{
							dword writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								dword oldValue = indw(regionOffset + i * width);
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							outdw(regionOffset + i * width, writeValue);
							break;
						}
					}
					break;
				}
				case PCI_Config:
				{
					ACPIName* name = (ACPIName*)get("_ADR", nameType);

					if (name == nullptr || name->object.getType() != AML::integerType)
					{
						// do not write anything
						break;
					}

					ull addr = (ull)name->object.readInt64();

					dword writeValue = buff << currOffset;
					if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
					{
						dword oldValue = PCI::getConfigReg(0, addr >> 16, addr & 0xffff, regionOffset + i * width);
						writeValue |= (oldValue & ~fieldMask);
					}
					else if (updateRule == ACPIField::writeAsOnes)
					{
						writeValue |= ~fieldMask;
					}
					PCI::setConfigReg(0, addr >> 16, addr & 0xffff, regionOffset + i * width, writeValue);
					break;
				}
				case EmbeddedControl:
				case SMBus:
				case SystemCMOS:
				case PciBarTarget:
				case IPMI:
				case GeneralPurposeIO:
				case GenericSerialBus:
				case PCC:
				default:
					// not yet supported
					break;
				}
				
				val >>= currBitLen;
				bitOffset += currBitLen;
				bitLen -= currBitLen;
			}
		}
		else
		{
			ull v = 0;
			for (uint i = startUnit; i <= endUnit; i++)
			{
				ull buff;
				switch (regionSpace)
				{
				case SystemMemory:
				{
					switch (width)
					{
					case 1:
						buff = ((volatile byte*)regionOffset)[i];
						break;
					case 2:
						buff = ((volatile word*)regionOffset)[i];
						break;
					case 4:
						buff = ((volatile dword*)regionOffset)[i];
						break;
					case 8:
						buff = ((volatile qword*)regionOffset)[i];
						break;
					}
					break;
				}
				case SystemIO:
				{
					switch (width)
					{
					case 1:
						buff = inb(regionOffset + i * width);
						break;
					case 2:
						buff = inw(regionOffset + i * width);
						break;
					case 4:
						buff = indw(regionOffset + i * width);
						break;
					}
					break;
				}
				case PCI_Config:
				{
					// get _ADR of device
					ACPIName* name = (ACPIName*)get("_ADR", nameType);

					if (name == nullptr || name->object.getType() != AML::integerType)
					{
						buff = 0;
						break;
					}

					ull addr = (ull)name->object.readInt64();
					buff = PCI::getConfigReg(0, addr >> 16, addr & 0xffff, regionOffset + i * width);
					break;
				}
				case EmbeddedControl:
				case SMBus:
				case SystemCMOS:
				case PciBarTarget:
				case IPMI:
				case GeneralPurposeIO:
				case GenericSerialBus:
				case PCC:
				default:
					// not yet supported;
					buff = 0;
					break;
				}

				uint currBitLen = (i + 1) * width * 8 - bitOffset;
				if (currBitLen > bitLen) currBitLen = bitLen;

				buff >>= bitOffset - i * width * 8;
				buff <<= 64 - currBitLen;
				buff >>= 64 - currBitLen;

				v |= buff << currentBit;
				bitOffset += currBitLen;
				currentBit += currBitLen;
				bitLen -= currBitLen;
			}
			val = v;
		}
	}
	void ACPIBufferField::access(bool write, int64_t &val)
	{
		vector<byte> &vec = *buffer.readObject<vector<byte>>();

		// range check
		if ((bitOffset + bitLen - 1) / 8 >= vec.getSize())
		{
			if (!write)
				val = 0;

			return;
		}

		if (bitOffset % 8 == 0)
		{
			switch (bitLen)
			{
			case 8:
			{
				if (write)
				{
					vec[bitOffset / 8] = val;
				}
				else
				{
					val = vec[bitOffset / 8];
				}
				return;
			}
			case 16:
			{
				if (write)
				{
					(word&)vec[bitOffset / 8] = val;
				}
				else
				{
					val = (word&)vec[bitOffset / 8];
				}
				return;
			}
			case 32:
			{
				if (write)
				{
					(dword&)vec[bitOffset / 8] = val;
				}
				else
				{
					val = (dword&)vec[bitOffset / 8];
				}
				return;
			}
			case 64:
			{
				if (write)
				{
					(qword&)vec[bitOffset / 8] = val;
				}
				else
				{
					val = (qword&)vec[bitOffset / 8];
				}
				return;
			}
			}
		}

		// unaligned access is not supported yet
		if (!write)
			val = 0;

		return;
	}

	void DisplayRootNamespace()
	{
		string indentation = "";
		GetRootNamespace()->DisplayContents(indentation);
	}

	void DevTmp()
	{
		AML::AMLDataObject prt;
		if (AML::ExecuteMethod("_SB_PCI0_PRT", prt) == false)
		{
			cout << "Could not obtain PCI routing table.\n";
			return;
		}

		bool valid = true;
		vector<string*> irq_allocators;

		if (prt.getType() == AML::packageType)
		{
			auto& pkg = *prt.readObject<AML::PackageObject>();

			for (auto& prtEntry : pkg)
			{
				if (prtEntry.getType() == AML::packageType)
				{
					auto& entry = *prtEntry.readObject<AML::PackageObject>();

					if (entry.getSize() == 4 &&
						entry[0].getType() == AML::integerType &&
						entry[1].getType() == AML::integerType &&
						(entry[2].getType() == AML::stringType || entry[2].getType() == AML::integerType) &&
						entry[3].getType() == AML::integerType)
					{
						// vaid entry

						// collect strings if one is present
						
						if (entry[2].getType() == AML::stringType)
						{
							//irq_allocators.push_back((string*)entry[2].valuePtr);
						}
					}
					else
					{
						cout << "Incorrect information in a PRT entry.\n";
						valid = false;
					}
				}
				else
				{
					cout << "Incorrect type of PRT entry.\n";
					valid = false;
				}
			}
		}
		else
		{
			cout << "Incorrect type of PCI routing table.\n";
			valid = false;
		}

		AML::AMLDataObject LNKA_CRS;
		AML::AMLDataObject LNKB_CRS;
		AML::AMLDataObject LNKC_CRS;
		AML::AMLDataObject LNKD_CRS;
		AML::AMLDataObject LNKS_CRS;
		if (valid)
		{
			// LNKA
			// LNKB
			// LNKC
			// LNKD
			// LNKS

			if (AML::ExecuteMethod("_SB_LNKA_CRS", LNKA_CRS) == false)
			{
				cout << "Could not execute LNKA._CRS\n";
				valid = false;
			}
			else
			{
				valid = (LNKA_CRS.getType() == AML::bufferType);
			}

			if (AML::ExecuteMethod("_SB_LNKB_CRS", LNKB_CRS) == false)
			{
				cout << "Could not execute LNKB._CRS\n";
				valid = false;
			}
			else
			{
				valid = (LNKB_CRS.getType() == AML::bufferType);
			}

			if (AML::ExecuteMethod("_SB_LNKC_CRS", LNKC_CRS) == false)
			{
				cout << "Could not execute LNKC._CRS\n";
				valid = false;
			}
			else
			{
				valid = (LNKC_CRS.getType() == AML::bufferType);
			}

			if (AML::ExecuteMethod("_SB_LNKD_CRS", LNKD_CRS) == false)
			{
				cout << "Could not execute LNKD._CRS\n";
				valid = false;
			}
			else
			{
				valid = (LNKD_CRS.getType() == AML::bufferType);
			}

			if (AML::ExecuteMethod("_SB_LNKS_CRS", LNKS_CRS) == false)
			{
				cout << "Could not execute LNKS._CRS\n";
				valid = false;
			}
			else
			{
				valid = (LNKS_CRS.getType() == AML::bufferType);
			}
		}

		if (valid)
		{
			vector<byte>
				&a = *LNKA_CRS.readObject<vector<byte>>(),
				&b = *LNKB_CRS.readObject<vector<byte>>(),
				&c = *LNKC_CRS.readObject<vector<byte>>(),
				&d = *LNKD_CRS.readObject<vector<byte>>(),
				&s = *LNKS_CRS.readObject<vector<byte>>();

			cout << ostream::base::hex << "LNKA._CRS returned {";
			for (byte v : a) cout << " 0x" << v;
			cout << " }\nLNKB._CRS returned {";
			for (byte v : b) cout << " 0x" << v;
			cout << " }\nLNKC._CRS returned {";
			for (byte v : c) cout << " 0x" << v;
			cout << " }\nLNKD._CRS returned {";
			for (byte v : d) cout << " 0x" << v;
			cout << " }\nLNKS._CRS returned {";
			for (byte v : s) cout << " 0x" << v;
			cout << " }\n" << ostream::base::dec;
		}

		ACPIName *LNKA_PRS = (ACPIName*)GetRootNamespace()->get("_SB_LNKA_PRS", ACPINamedObject::nameType);
		ACPIName *LNKB_PRS = (ACPIName*)GetRootNamespace()->get("_SB_LNKA_PRS", ACPINamedObject::nameType);
		ACPIName *LNKC_PRS = (ACPIName*)GetRootNamespace()->get("_SB_LNKA_PRS", ACPINamedObject::nameType);
		ACPIName *LNKD_PRS = (ACPIName*)GetRootNamespace()->get("_SB_LNKA_PRS", ACPINamedObject::nameType);
		ACPIName *LNKS_PRS = (ACPIName*)GetRootNamespace()->get("_SB_LNKA_PRS", ACPINamedObject::nameType);

		if (
			LNKA_PRS == nullptr ||
			LNKB_PRS == nullptr ||
			LNKC_PRS == nullptr ||
			LNKD_PRS == nullptr ||
			LNKS_PRS == nullptr ||
			LNKA_PRS->object.getType() != AML::bufferType ||
			LNKB_PRS->object.getType() != AML::bufferType ||
			LNKC_PRS->object.getType() != AML::bufferType ||
			LNKD_PRS->object.getType() != AML::bufferType ||
			LNKS_PRS->object.getType() != AML::bufferType 
		)
		{
			valid = false;
		}

		if (valid)
		{
			vector<byte>
				&a = *LNKA_PRS->object.readObject<vector<byte>>(),
				&b = *LNKB_PRS->object.readObject<vector<byte>>(),
				&c = *LNKC_PRS->object.readObject<vector<byte>>(),
				&d = *LNKD_PRS->object.readObject<vector<byte>>(),
				&s = *LNKS_PRS->object.readObject<vector<byte>>();

			cout << ostream::base::hex << "LNKA_PRS object is {";
			for (byte v : a) cout << " 0x" << v;
			cout << " }\nLNKB_PRS object is {";
			for (byte v : b) cout << " 0x" << v;
			cout << " }\nLNKC_PRS object is {";
			for (byte v : c) cout << " 0x" << v;
			cout << " }\nLNKD_PRS object is {";
			for (byte v : d) cout << " 0x" << v;
			cout << " }\nLNKS_PRS object is {";
			for (byte v : s) cout << " 0x" << v;
			cout << " }\n" << ostream::base::dec;
		}
	}
}