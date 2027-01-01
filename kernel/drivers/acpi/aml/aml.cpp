#include "grammar.h"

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
				ACPI::ACPIField* field = (ACPI::ACPIField*)storage;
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
				ACPI::ACPIBufferField* field = (ACPI::ACPIBufferField*)storage;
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
			ACPI::ACPIField* field = (ACPI::ACPIField*)storage;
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
			ACPI::ACPIBufferField* field = (ACPI::ACPIBufferField*)storage;
			int64_t value;
			field->access(false, value);
			return value;
		}
		return (int64_t)(ull)storage;
	}

	bool LoadDefinitionBlock(const ACPI::DefinitionBlockSDT* definitionBlockTable)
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
		return ExecuteMethod((ACPI::ACPIMethod*)ACPI::GetRootNamespace()->get(name, ACPI::ACPINamedObject::methodType), retVal, args);
	}
	bool ExecuteMethod(ACPI::ACPIMethod* method, AMLDataObject& retVal, const std::vector<AMLDataObject>& args)
	{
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

		// cout << "Starting method execution at " << (void*)method->methodStart << '\n';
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
			
			retVal.assign(ctx.returnValue); // apply return value
		}
		else if (result == true)
		{
			retVal = AMLDataObject(); // nothing returned
		}

		if (result == false)
		{
			// there was an error in the function execution
			cout << ctx.lastErrorAsString() << " in method " << (void*)method->methodStart << ctx.stackTrace << "executing:\n";
			DisplayMemoryBlock(ctx.byteStream, 32);
		}

		// cout << "Method execution lasted " << end - start << "ms.\n";

		return result;
	}

	bool DevTmp()
	{
		return true;
	}
}