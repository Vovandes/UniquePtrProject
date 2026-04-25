#pragma once

#include <utility>    // для std::exchange, std::forward
//#include <functional> // для std::default_delete (или напишем свой)
#include <memory>   // для std::default_delete

//namespace vs {
//	struct default_deleter {
//		template <typename U>
//		void operator() (U* ptr) const noexcept { delete ptr; }
//
//	};
//}

namespace vs {
	// Вспомогательный счётчик удалений
	inline int delete_count = 0;
	struct DeleteCounter {
		void operator()(int* p) const {
			++delete_count;
			delete p;
		}
	};
}

namespace vs {
	template <typename Q, typename Deleter = std::default_delete<Q>>
	class UniquePtr {
	private:
		Q* m_ptr;
		Deleter m_deleter;
	public:
		// 1. Конструктор по умолчанию
		UniquePtr() noexcept
			: m_ptr{ nullptr }, m_deleter() {}

		// 2. Конструктор из nullptr
		UniquePtr(std::nullptr_t) noexcept
			: m_ptr{ nullptr }, m_deleter() {}

		// 3. Конструктор из сырого указателя
		explicit UniquePtr(Q* ptr) noexcept
			: m_ptr{ ptr }, m_deleter() {}

		// 4. Конструктор из сырого указателя + кастомный deleter
		UniquePtr(Q* ptr, Deleter deleter) noexcept
			: m_ptr{ ptr }, m_deleter(std::move(deleter)) {}

		~UniquePtr() {
			if (m_ptr) {
				m_deleter(m_ptr);
			}
		}

		// === Запрет копирования ===
		UniquePtr(const UniquePtr&) = delete;
		UniquePtr& operator=(const UniquePtr&) = delete;

		// === Конструктор перемещения ===
		UniquePtr(UniquePtr&& other) noexcept
			: m_ptr(std::exchange(other.m_ptr, nullptr)) 
			, m_deleter(std::move(other.m_deleter))
		    {}

		// === Оператор присваивания перемещением ===
		UniquePtr& operator=(UniquePtr&& other) noexcept {
			if (this != &other) {
				if (m_ptr) {
					m_deleter(m_ptr);
				}
				m_ptr = std::exchange(other.m_ptr, nullptr);
				m_deleter = std::move(other.m_deleter);
			}
			return *this;
		}

		Q* get() const noexcept { return m_ptr; }
		Q& operator*() const noexcept { return *m_ptr; }
		Q* operator->() const noexcept { return m_ptr; }

		explicit operator bool() const { return m_ptr != nullptr; }

		void reset(Q* new_ptr = nullptr) noexcept {
			if (m_ptr == new_ptr) {
				return;
			}
			if (m_ptr) {
				m_deleter(m_ptr);
			}
			m_ptr = new_ptr;
		}

		// перегрузка с новым deleter
		void reset(Q* new_ptr, Deleter new_deleter) noexcept {
			if (m_ptr != new_ptr) {
				if (m_ptr) {
					m_deleter(m_ptr);
				}
				m_ptr = new_ptr;
			}
			m_deleter = std::move(new_deleter);
		}

		Q* release() noexcept {
			return std::exchange(m_ptr, nullptr);
		} // (отдаёт владение, обнуляя внутренний указатель)

		// В std::unique_ptr есть метод get_deleter(), возвращающий ссылку на хранимый deleter.
		// Это нужно для случаев, когда deleter имеет состояние, которое надо проверить или изменить.
		Deleter& get_deleter() noexcept { return m_deleter; }
		const Deleter& get_deleter() const noexcept { return m_deleter; }

		// Дополнительно (для продвинутых): Сделать поддержку кастомного deleter'а как второй шаблонный параметр 
		// (как в std::unique_ptr), но это опционально.
	};
}

namespace vs {
	template <typename Q, typename Deleter>
	class UniquePtr<Q[], Deleter> {
	private:
		Q* m_ptr;
		[[no_unique_address]]
		Deleter m_deleter;
	public:
		// 1. Конструктор по умолчанию
		UniquePtr() noexcept
			: m_ptr{ nullptr }, m_deleter() {}

		// 2. Конструктор из nullptr
		UniquePtr(std::nullptr_t) noexcept
			: m_ptr{ nullptr }, m_deleter() {}

		// 3. Конструктор из сырого указателя
		explicit UniquePtr(Q* ptr) noexcept
			: m_ptr{ ptr }, m_deleter() {}

		// 4. Конструктор из сырого указателя + кастомный deleter
		UniquePtr(Q* ptr, Deleter deleter) noexcept
			: m_ptr{ ptr }, m_deleter(std::move(deleter)) {}

		~UniquePtr() {
			if (m_ptr) {
				m_deleter(m_ptr);
			}
		}

		// === Запрет копирования ===
		UniquePtr(const UniquePtr&) = delete;
		UniquePtr& operator=(const UniquePtr&) = delete;

		// === Конструктор перемещения ===
		UniquePtr(UniquePtr&& other) noexcept
			: m_ptr(std::exchange(other.m_ptr, nullptr))
			, m_deleter(std::move(other.m_deleter)) {}

		// === Оператор присваивания перемещением ===
		UniquePtr& operator=(UniquePtr&& other) noexcept {
			if (this != &other) {
				if (m_ptr) {
					m_deleter(m_ptr);
				}
				m_ptr = std::exchange(other.m_ptr, nullptr);
				m_deleter = std::move(other.m_deleter);
			}
			return *this;
		}

		explicit operator bool() const { return m_ptr != nullptr; }

		Q* get() const noexcept { return m_ptr; }
		Q& operator[](std::size_t index) const {
			return *(m_ptr + index);
		}

		void reset(Q* new_ptr = nullptr) noexcept {
			if (m_ptr == new_ptr) {
				return;
			}
			if (m_ptr) {
				m_deleter(m_ptr);
			}
			m_ptr = new_ptr;
		}

		// перегрузка с новым deletewr
		void reset(Q* new_ptr, Deleter new_deleter) noexcept {
			if (m_ptr != new_ptr) {
				if (m_ptr) {
					m_deleter(m_ptr);
				}
				m_ptr = new_ptr;
			}
			m_deleter = std::move(new_deleter);
		}

		Q* release() noexcept {
			return std::exchange(m_ptr, nullptr);
		}

		void swap(UniquePtr& other) noexcept {
			std::swap(m_ptr, other.m_ptr);
			std::swap(m_deleter, other.m_deleter);
		}

		Deleter& get_deleter() noexcept { return m_deleter; }
		const Deleter& get_deleter() const noexcept { return m_deleter; }
	};

	template <typename Q>
	using UniqueArrayPtr = UniquePtr<Q[], std::default_delete<Q[]>>;
}