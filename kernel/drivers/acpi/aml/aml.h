#pragma once
#include <string.h>

namespace ACPI
{
	class ACPIField;
	class ACPIMethod;
	class ACPIBufferField;
	class DefinitionBlockSDT;
}

namespace AML
{
	enum ExpressionType : byte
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
		integerFieldType,
		bufferFieldType,
		bufferSubFieldType,
	};

	class PackageObject;

	class AMLDataObject
	{
		class VariableStorage
		{
			void* ptr;
			int refCount;

			inline void deallocate(ExpressionType type);

		public:
			inline VariableStorage(void* ptr) : ptr(ptr), refCount(1) {}
			inline VariableStorage(const VariableStorage& other) = delete;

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
			case integerFieldType:
			// case bufferFieldType:
			case bufferSubFieldType:
				return false;
			default:
				return true;
			}
		}

	public:
		inline AMLDataObject() : type(voidType), storage(nullptr) {}
		inline AMLDataObject(int64_t val) : type(integerType), storage((VariableStorage*)(ull)val) {}
		inline AMLDataObject(std::string* str) : type(stringType), storage(new VariableStorage(str)) {}
		inline AMLDataObject(std::vector<byte>* buffer) : type(bufferType), storage(new VariableStorage(buffer)) {}
		inline AMLDataObject(PackageObject* package) : type(packageType), storage(new VariableStorage(package)) {}
		inline AMLDataObject(ACPI::ACPIField* field) : type(integerFieldType), storage((VariableStorage*)field) {}
		inline AMLDataObject(ACPI::ACPIBufferField* field) : type(bufferSubFieldType), storage((VariableStorage*)field) {}
		inline AMLDataObject(const AMLDataObject& other)
		{
			storage = other.storage;
			type = other.type;

			if (needsStorage())
				storage->inc_refCount();
		}
		inline ~AMLDataObject()
		{
			if (needsStorage())
				storage->dec_refCount(type);
		}

		void assign(const AMLDataObject& other);
		inline void operator=(const AMLDataObject& other)
		{
			if (needsStorage())
				storage->dec_refCount(type);

			type = other.type;
			storage = other.storage;

			if (needsStorage())
				storage->inc_refCount();
		}
		inline ExpressionType getTrueType() const
		{
			return type;
		}
		inline ExpressionType getType() const 
		{
			switch (type)
			{
			case integerFieldType:
			case bufferSubFieldType:
				return integerType;
			// case bufferFieldType:
			// 	return bufferType;
			case variableType:
				return ((AMLDataObject*)storage)->getType();
			}
			return type;
		}
		inline AMLDataObject getRef()
		{
			AMLDataObject retVal;
			retVal.type = variableType;
			retVal.storage = (VariableStorage*)this;
			return retVal;
		}

		int64_t readInt64() const;
		template <class T>
		inline T* readObject() const
		{
			if (type == variableType)
				return ((AMLDataObject*)storage)->readObject<T>();
			return storage->deref<T>();
		}
	};
	std::ostream& operator<<(std::ostream&, const AMLDataObject& object);

	class PackageObject : public std::vector<AMLDataObject>
	{
	public:
		inline PackageObject(int numElements)
		{
			reserve(numElements);
			resize(numElements);
		}
	};

	inline void AMLDataObject::VariableStorage::deallocate(ExpressionType type)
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
			delete (PackageObject*)ptr;
			break;
		default:
			// cannot delete unknown type - leave the object to leak
			break;
		}
	}

	bool LoadDefinitionBlock(const ACPI::DefinitionBlockSDT* definitionBlockTable);
	bool ExecuteMethod(ACPI::ACPIMethod* method, AMLDataObject& retVal, const std::vector<AMLDataObject>& args = std::vector<AMLDataObject>());
	bool ExecuteMethod(const std::string& name, AMLDataObject& retVal, const std::vector<AMLDataObject>& args = std::vector<AMLDataObject>());
}