#include "aml.h"
#include "amlcommon.h"
#include "grammar.h"
#include "../../../core/filesystem/filesystem.h" // temporarily
#include <iostream.h>
#include <stringstream.h>

using namespace std;

namespace AML
{
	/*AMLDataObject AMLDataObject::clone()
	{
		AMLDataObject retVal;
		retVal.type = type;
		switch (type)
		{
			case integerType:
				retVal.valuePtr = new ull(this->val<ull>());
				break;
			case stringType:
				retVal.valuePtr = new string(this->deref<string>());
				break;
			case bufferType:
				retVal.valuePtr = new vector<byte>(this->deref<vector<byte>>());
				break;
			case packageType:
			{
				
				PackageObject* clonedObject = new PackageObject();
				for (auto& elem : this->deref<PackageObject>())
				{
					clonedObject->push_back(elem.clone());
				}
				retVal.valuePtr = clonedObject;
				break;
			}
			case variableType:
				retVal.valuePtr = this->valuePtr;
				break;
			default:
				break;
		}

		return retVal;
	}*/
	ostream& operator<<(ostream& out, const AMLDataObject& object)
	{
		switch (object.getType())
		{
		case voidType:
			out << "void";
			break;
		case integerType:
			out << ostream::base::hex << object.readInt64() << ostream::base::dec;
			break;
		case stringType:
			out << *object.readObject<string>();
			break;
		case bufferType:
			out << "buffer { " << object.readObject<vector<byte>>()->getSize() << " bytes... }";
			break;
		case packageType:
			out << "package { " << object.readObject<PackageObject>()->getSize() << " elements... }";
			break;
		default:
			out << "unsupported";
			break;
		}

		return out;
	}
	/*string AMLDataObject::to_string(const string& indentation)
	{
		stringstream stream;
		stream << ostream::base::hex;
		switch (type)
		{
			case voidType:
				stream << "void\n";
				break;
			case integerType:
				stream << "0x" << val<ull>() << '\n';
				break;
			case stringType:
				stream << '"' << deref<string>() << "\"\n";
				break;
			case bufferType:
			{
				vector<byte>& bufferPtr = deref<vector<byte>>();
				stream << "buffer(" << bufferPtr.getSize() << ") {\n";
				for (auto& elem : bufferPtr)
				{
					stream << indentation << "  0x" << elem << '\n';
				}
				stream << indentation << "}\n";
				break;
			}
			case packageType:
			{
				PackageObject& pkgRef = deref<PackageObject>();
				stream << "package(" << pkgRef.getSize() << ") {\n";
				ull len = pkgRef.getSize();
				for (ull i = 0; i < len; i++)
				{
					stream << indentation << "  [" << i << "] " << pkgRef[i].to_string(indentation + "  ");
				}
				stream << indentation << "}\n";
				break;
			}
			case variableType:
				stream << "ref to " << deref<AMLDataObject>().to_string(indentation + "  ");
				break;
			default:
				cout << "unknown\n";
				break;
		}

		return stream.getBuffer();
	}*/

	/*bool AssignValToVarUtil(AMLContext &ctx, Operation handler, ull val)
	{
		AMLDataObject* varptr;
		AMLAssertPassthrough(handler(ctx), AssignValToVarUtil);
		AMLAssert(ctx.getReturnByReference(variableType, varptr), unknownError, AssignValToVarUtil);
		varptr->assignAndDeallocate(integerType, new ull(val));

		return true;
	}
	bool AssignToVarUtil(AMLContext &ctx, Operation handler, AMLDataObject obj)
	{
		AMLDataObject* varptr;
		if (handler(ctx) == false)
		{
			obj.deallocate();
			return false;
		}
		if (ctx.returnValueObj.type != variableType)
		{
			obj.deallocate();
			return ctx.logError(unknownError);
		}
		varptr = (AMLDataObject*)ctx.returnValueObj.valuePtr;
		varptr->assignAndDeallocate(obj.type, obj.valuePtr);

		return true;
	}*/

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

					if (name == nullptr || name->object.getType() != integerType)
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

					if (name == nullptr || name->object.getType() != integerType)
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

	void AMLDataObject::assign(const AMLDataObject& other)
	{
		if (type == variableType)
			return ((AMLDataObject*)storage)->assign(other);

		if (type == integerFieldType)
		{
			if (other.getType() == integerType)
			{
				// write integer into field
				int64_t value = other.readInt64();
				ACPIField* field = (ACPIField*)storage;
				field->opRegion->access(
					field->bitOffset,
					field->bitLen,
					field->flags.fields.accessType,
					field->flags.fields.updateRule,
					true,
					value
				);
			}
			return;
		}
		// if (type == bufferFieldType)
		// {
		// 	if (other.getType() == bufferType)
		// 	{
		// 		// write buffer into field
		// 	}
		// 	return;
		// }
		if (type == bufferSubFieldType)
		{
			// write buffer field
			if (other.getType() == integerType)
			{
				int64_t value = other.readInt64();
				ACPIBufferField* field = (ACPIBufferField*)storage;
				field->access(true, value);
			}
			return;
		}

		if (needsStorage())
			storage->dec_refCount(type);

		if (other.needsStorage())
		{
			type = other.type;
			storage = other.storage;
			storage->inc_refCount();
		}
		else
		{
			type = integerType;
			storage = (VariableStorage*)(ull)other.readInt64();
		}
	}
	int64_t AMLDataObject::readInt64() const
	{
		if (type == variableType)
			return ((AMLDataObject*)storage)->readInt64();
		if (type == integerFieldType)
		{
			// read actual field
			ACPIField* field = (ACPIField*)storage;
			int64_t value;
			field->opRegion->access(
				field->bitOffset,
				field->bitLen,
				field->flags.fields.accessType,
				field->flags.fields.updateRule,
				false,
				value
			);
			return value;
		}
		if (type == bufferSubFieldType)
		{
			// read buffer field
			ACPIBufferField* field = (ACPIBufferField*)storage;
			int64_t value;
			field->access(false, value);
			return value;
		}
		return (int64_t)(ull)storage;
	}

	bool LoadDefinitionBlock(ACPI::DefinitionBlockSDT* definitionBlockTable)
	{
		AMLContext ctx(definitionBlockTable);

		bool result = Grammar::TermList::Parse(ctx);
		if (result == false)
		{
			cout << ctx.lastErrorAsString() << " in table " << (void*)definitionBlockTable->definitionBlock << ctx.stackTrace << "executing:\n";
			DisplayMemoryBlock(ctx.byteStream, 32);
		}

		return result;
	}
	bool ExecuteMethod(const string& name, AMLDataObject& retVal, const vector<AMLDataObject>& args)
	{
		ACPIMethod *method = (ACPIMethod*)ACPI::GetRootNamespace()->get(name, ACPI::ACPINamedObject::methodType);

		if (method == nullptr)
		{
			cout << "Method not found.\n";
			return false;
		}

		AMLContext ctx(method, args);

		if (ctx.lastError == incorrectArgCountError)
		{
			cout << ctx.lastErrorAsString() << " in method " << (void*)method->methodStart << ".\n";
			return false;
		}

		cout << "Starting method execution at " << (void*)method->methodStart << '\n';
		qword start = Time::time();
		bool result = Grammar::TermList::Parse(ctx);
		qword end = Time::time();

		// cout << "Final values:\n" << ostream::base::hex;
		// string indentation;
		// for (ull i = 0; i < ctx.args.getSize(); i++)
		// {
		// 	cout << "Arg" << i << " = ";
		// 	ctx.args[i].display(indentation);
		// }
		// for (ull i = 0; i < ctx.locals.getSize(); i++)
		// {
		// 	cout << "Local" << i << " = ";
		// 	ctx.locals[i].display(indentation);
		// }
		// cout << ostream::base::dec;

		if (result == false && ctx.lastError == returnFromFunctionRetCode)
		{
			result = true;
			ctx.lastError = noError;
			ctx.stackTrace = "\n";
		}

		if (result == false)
		{
			// there was an error in the function execution
			cout << ctx.lastErrorAsString() << " in method " << (void*)method->methodStart << ctx.stackTrace << "executing:\n";
			DisplayMemoryBlock(ctx.byteStream, 32);
		}
		else
		{
			// no error
			retVal.assign(ctx.returnValue);
		}

		cout << "Method execution lasted " << end - start << "ms.\n";

		return result;
	}
	bool DisplayDefinitionBlock(ACPI::DefinitionBlockSDT* definitionBlockTable)
	{
		AMLContext ctx(definitionBlockTable, true);

		// cout << (void*)ctx.byteStreamPos << '\n';
		// DisplayMemoryBlock(ctx.byteStreamPos, 0x100);

		ctx.debug_info() << "DefinitionBlock {\n";
		ctx.indent();
		bool result = Grammar::TermList::Parse(ctx);

		if (result == false)
		{
			cout << ctx.lastErrorAsString() << " in table " << (void*)definitionBlockTable->definitionBlock << ctx.stackTrace << "executing:\n";
			DisplayMemoryBlock(ctx.byteStream, 32);
			return false;
		}

		ctx.outdent();
		ctx.debug_info() << "}\n";
		return true;
	}

	bool DevTmp()
	{
		return true;
	}
}