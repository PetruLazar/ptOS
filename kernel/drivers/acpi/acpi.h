#pragma once
#include "acpibase.h"
#include "tables/fadt.h"
#include "tables/dsdt.h"
#include "tables/madt.h"
#include "tables/ssdt.h"
#include "aml/aml.h"
#include <string.h>

namespace ACPI
{
	void Initialize();
	void CleanUp();

	void listRootEntries();
	GenericSDT* getTable(const char tableId[4], int idx = 0);

	class ACPINamedObject;

	ACPINamedObject* GetRootNamespace();

	class ACPINamedObject
	{
	public:
		enum ScopeType : byte
		{
			predefinedScopeType,
			deviceType,
			methodType,
			nameType,
			opRegionType,
			fieldType,
			bufferSubFieldType,

			anyType
		};

	private:
		ScopeType scopeType;
		std::string simpleName;
		ACPINamedObject *parent;

	protected:
		std::vector<ACPINamedObject*> children;

		ACPINamedObject(ScopeType scopeType) : scopeType(scopeType) { }

		virtual ACPINamedObject* getChild(const std::string& simpleName, ScopeType desiredType = anyType)
		{
			for (auto elem : children)
			{
				if (elem->GetSimpleName() == simpleName && (desiredType == anyType || desiredType == elem->GetScopeType()))
					return elem;
			}

			return nullptr;
		}
		virtual bool addChild(const std::string& simpleName, ACPINamedObject* obj)
		{
			if (getChild(simpleName) != nullptr) return false; // duplicate

			obj->parent = this;
			obj->simpleName = simpleName;
			children.push_back(obj);
			return true;
		}

	public:
		virtual ~ACPINamedObject()
		{
			if (parent != nullptr)
			{
				for (ull i = 0; i < parent->children.getSize(); i++)
				{
					if (parent->children[i] == this)
					{
						parent->children.erase(i);
						break;
					}
				}
			}

			for (auto elem : children)
			{
				elem->parent = nullptr;
				delete elem;
			}
		}

		inline const std::string& GetSimpleName() { return simpleName; }
		ScopeType GetScopeType() { return scopeType; }

		virtual ACPINamedObject* get(const std::string& name, ScopeType desiredType = anyType)
		{
			ACPINamedObject* current = this;
			const char* cstr = name.data();
			ull len = name.length();
			bool applySearchRules = true;

			if (len != 0 && cstr[0] == '\\')
			{
				current = GetRootNamespace();
				cstr++;
				len--;
				applySearchRules = false;
			}

			while (len != 0 && cstr[0] == '^')
			{
				current = current->parent;
				
				if (current == nullptr) return nullptr;
				
				applySearchRules = false;
				cstr++;
				len--;
			}

			if (applySearchRules && len == 4)
			{
				while (true)
				{
					ACPINamedObject* child = current->getChild(std::string(cstr, 4));

					if (child != nullptr)
					{
						current = child;
						break;
					}

					current = current->parent;
					if (current == nullptr) return nullptr;
				}
			}
			else
			{
				while (len != 0)
				{
					current = current->getChild(std::string(cstr, 4));

					if (current == nullptr) return nullptr;

					cstr += 4;
					len -= 4;
				}
			}

			if (desiredType == anyType || desiredType == current->GetScopeType())
			{
				return current;
			}

			return nullptr;
		}
		virtual bool add(const std::string& name, ACPINamedObject* obj)
		{
			if (name.length() == 4)
			{
				return addChild(name, obj);
			}

			std::string parentpath(name.data(), name.length() - 4);
			std::string simpleName(name.data() + parentpath.length(), 4);

			ACPINamedObject* scope = get(parentpath);
			if (scope == nullptr) return false;

			return scope->addChild(simpleName, obj);
		}
		virtual void getFullPath(std::string& output)
		{
			if (parent == nullptr)
			{
				output = "\\";
				return;
			}

			parent->getFullPath(output);
			output += simpleName;
		}

		virtual void DisplayContents(std::string& indentation) = 0;
	};

	void testPRT();
}