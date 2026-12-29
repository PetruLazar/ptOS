#pragma one

namespace std
{
	template <class T>
	class forward_list
	{
		struct AllocationUnit
		{
			T value;
			AllocationUnit* next;

			inline AllocationUnit(const T& val, AllocationUnit* next) : value(val), next(next) {}
		};

		AllocationUnit* first;

	public:
		inline forward_list() : first(nullptr) {}
		inline ~forward_list()
		{
			while (first != nullptr)
				pop_front();
		}

		inline void push_front(const T& val)
		{
			first = new AllocationUnit(val, first);
		}
		inline void pop_front()
		{
			AllocationUnit* newFirst = first->next;
			delete first;
			first = newFirst;
		}

		class Iterator
		{
			AllocationUnit* current;

		public:
			inline Iterator(AllocationUnit* it) : current(it) {}

			inline const T& operator*() const { return current->value; }
			inline T& operator*() { return current->value; }
			inline Iterator& operator++() { current = current->next; return *this; }
			inline bool operator!=(Iterator other) { return current != other.current; }
		};

		inline Iterator begin() const { return Iterator(first); }
		inline Iterator end() const { return Iterator(nullptr); }
	};
}