#pragma once
#include <types.h>
#include <string.h>
#include "../acpibase.h"

namespace AML
{
	enum ExpressionType
	{
		// no storage
		voidType,
		integerType,

		// storage
		stringType,
		bufferType,
		packageType,

		// special
		variableType,
		fieldType
	};
	enum ErrorType
	{
		// general errors
		noError,
		unhandledElementError,
		endOfStreamError,
		unexpectedExpressionTypeError,

		// format errors
		invalidCharacterInNameSegError,
		inconsistentBufferParametersError,
		tooManyPackageInitializersError,

		// runtime errors
		inexistentNamespaceError,
		incorrectArgCountError,
		nonRuntimeLocalUsageError,
		nonRuntimeArgUsageError,
		argOutOfRangeError,
		indexOutOfRangeError,
		noReturnStatementError,

		// non-errors
		breakLoopRetCode,
		returnFromFunctionRetCode,

		unknownError
	};

	class PackageObjectRework;

	class AMLDataObjectRework
	{
		class VariableStorage
		{
			void* ptr;
			int refCount;

			inline void deallocate(ExpressionType type);

		public:
			VariableStorage(void* ptr) : ptr(ptr), refCount(1) {}
			VariableStorage(const VariableStorage& other) = delete;

			template <class T>
			inline T* deref() { return (T*)ptr; }

			inline void dec_refCount(ExpressionType type)
			{
				if (--refCount == 0)
				{
					deallocate(type);
					delete this;
				}
			}
			inline void inc_refCount() { refCount++; }
		};

		VariableStorage* storage;
		ExpressionType type;

		inline bool needsStorage() const
		{
			switch (type)
			{
			case voidType:
			case integerType:
			case variableType:
				return false;
			default:
				return true;
			}
		}

	public:
		inline AMLDataObjectRework() : type(voidType), storage(nullptr) {}
		inline AMLDataObjectRework(int64_t val) : type(integerType), storage((VariableStorage*)(ull)val) {}
		inline AMLDataObjectRework(std::string* str) : type(stringType), storage(new VariableStorage(str)) {}
		inline AMLDataObjectRework(std::vector<byte>* buffer) : type(bufferType), storage(new VariableStorage(buffer)) {}
		inline AMLDataObjectRework(PackageObjectRework* package) : type(packageType), storage(new VariableStorage(package)) {}
		inline AMLDataObjectRework(const AMLDataObjectRework& other)
		{
			storage = other.storage;
			type = other.type;

			if (needsStorage())
				storage->inc_refCount();
		}
		inline ~AMLDataObjectRework()
		{
			if (needsStorage())
				storage->dec_refCount(type);
		}

		inline void assign(const AMLDataObjectRework& other)
		{
			if (type == variableType)
				return ((AMLDataObjectRework*)storage)->assign(other);

			if (type == fieldType)
			{
				if (other.getType() == integerType)
				{
					// field type can only get ints assigned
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
		inline void operator=(const AMLDataObjectRework& other)
		{
			if (needsStorage())
				storage->dec_refCount(type);

			type = other.type;
			storage = other.storage;

			if (needsStorage())
				storage->inc_refCount();
		}
		ExpressionType getTrueType() const
		{
			return type;
		}
		ExpressionType getType() const 
		{
			switch (type)
			{
			case fieldType:
				return integerType;
			case variableType:
				return ((AMLDataObjectRework*)storage)->getType();
			}
			return type;
		}
		inline AMLDataObjectRework getRef()
		{
			AMLDataObjectRework retVal;
			retVal.type = variableType;
			retVal.storage = (VariableStorage*)this;
			return retVal;
		}

		inline int64_t readInt64() const
		{
			if (type == variableType)
				return ((AMLDataObjectRework*)storage)->readInt64();
			if (type == fieldType)
				return 0; // to-do: read actual field
			return (int64_t)(ull)storage;
		}
		template <class T>
		inline T* readObject() const
		{
			if (type == variableType)
				return ((AMLDataObjectRework*)storage)->readObject<T>();
			return storage->deref<T>();
		}
	};

	class PackageObjectRework : public std::vector<AMLDataObjectRework>
	{
	public:
		inline PackageObjectRework(int numElements)
		{
			reserve(numElements);
			resize(numElements);
		}
	};

	inline void AMLDataObjectRework::VariableStorage::deallocate(ExpressionType type)
	{
		switch (type)
		{
		case integerType:
			delete (int*)ptr;
			break;
		case stringType:
			delete (std::string*)ptr;
			break;
		case bufferType:
			delete (std::vector<byte>*)ptr;
			break;
		case packageType:
			delete (PackageObjectRework*)ptr;
			break;
		default:
			// cannot delete unknown type - leave the object to leak
			break;
		}
	}

	bool LoadDefinitionBlock(ACPI::DefinitionBlockSDT* definitionBlockTable);
	bool ExecuteMethod(const std::string& name, AMLDataObjectRework& retVal, const std::vector<AMLDataObjectRework>& args = std::vector<AMLDataObjectRework>());
	bool DisplayDefinitionBlock(ACPI::DefinitionBlockSDT* definitionBlockTable);

	bool DevTmp();
}