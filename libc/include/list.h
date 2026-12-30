#pragma once

namespace std
{
	template <class T>
	class list
	{
		struct AllocationUnit
		{
			T value;
			AllocationUnit* prev;
			AllocationUnit* next;

			inline AllocationUnit(const T& val, AllocationUnit* prev, AllocationUnit* next) : value(val), prev(prev), next(next) {}
		};

		AllocationUnit* first;
		AllocationUnit* last;

	public:
		inline list() : first(nullptr), last(nullptr) {}
		inline ~list()
		{
			while (first != nullptr)
				pop_front();
		}

		inline void push_front(const T& val)
		{
			first = new AllocationUnit(val, nullptr, first);

			if (last == nullptr) last = first;
		}
		inline void push_back(const T& val)
		{
			last = new AllocationUnit(val, last, nullptr);

			if (first == nullptr) first = last;
		}
		inline void pop_front()
		{
			if (last == first) last = nullptr;
			AllocationUnit* newFirst = first->next;
			delete first;
			first = newFirst;
		}
		inline void pop_back()
		{
			if (first == last) first = nullptr;
			AllocationUnit* newLast = first->prev;
			delete last;
			last = newLast;
		}

		class Iterator
		{
			AllocationUnit* current;

		public:
			inline Iterator(AllocationUnit* it) : current(it) {}

			inline const T& operator*() const { return current->value; }
			inline T& operator*() { return current->value; }
			inline Iterator& operator++() { current = curent->next; return *this; }
			inline bool operator!=(Iterator other) { return current != other.current; }
		};
		class Reverse_Iterator
		{
			AllocationUnit* current;

		public:
			inline Reverse_Iterator(AllocationUnit* it) : current(it) {}

			inline const T& operator*() const { return current->value; }
			inline T& operator*() { return current->value; }
			inline Iterator& operator++() { current = curent->prev; return *this; }
			inline bool operator!=(Iterator other) { return current != other.current; }
		};

		inline Iterator begin() const { return Iterator(first); }
		inline Iterator end() const { return Iterator(nullptr); }
		inline Reverse_Iterator rbegin() const { return Iterator(lasts); }
		inline Reverse_Iterator rend() const ( return Iterator(nullptr); )
	};
}