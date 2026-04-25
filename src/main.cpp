//Задание на Этап 1 (Часть 1) :
//
//	Реализовать шаблонный класс UniquePtr<T>, который :
//
//	+Хранит сырой указатель T* ptr.
//
//	+Запрещает копирование.
//
//	+Реализует перемещение(move - конструктор, move - operator=).
//
//	+Имеет деструктор, освобождающий память через delete ptr.
//
//	Предоставляет методы :
//
// +T * get() const
//
// +T& operator*() const
//
// +T* operator->() const
//
//explicit operator bool() const (проверка на не - nullptr)
//
//void reset(T* new_ptr = nullptr)
//
//T* release() (отдаёт владение, обнуляя внутренний указатель)
//
//Дополнительно(для продвинутых) : Сделать поддержку кастомного deleter'а как второй шаблонный параметр (как в std::unique_ptr), но это опционально.
//
//Твоя задача : Написать код в новом проекте.Используй знания из Buffer и IntWrapper.После реализации — протестировать на простых сценариях.

#include "UniquePtr.hpp"
#include <iostream>
#include <cstdio>       // для FILE*, fopen, fclose
#include <memory>       // для теста сравнения

void test_simple_scenaries() {
    using vs::UniquePtr;

    // 1. Создание через сырой указатель (когда добавишь конструктор)
    UniquePtr<int> p1(new int(42));
    std::cout << "p1 value: " << *p1 << "\n";

    // 2. Проверка оператора bool
    if (p1) {
        std::cout << "p1 is not empty\n";
    }

    // 3. Перемещение
    UniquePtr<int> p2(std::move(p1));
    if (!p1) {
        std::cout << "p1 now empty\n";
    }
    std::cout << "p2 value: " << *p2 << "\n";

    // 4. Сброс и release
    int* raw = p2.release();   // p2 теряет владение
    if (!p2) {
        std::cout << "p2 empty after release\n";
    }
    delete raw; // мы сами удаляем

    UniquePtr<int> p3(new int(100));
    p3.reset(new int(200));    // старый 100 удалён, новый 200
    std::cout << "p3 value: " << *p3 << "\n";
    p3.reset();                // удаляет 200, становится nullptr

    // 5. Работа с пользовательским типом
    struct Test {
        int x;
        Test(int x) : x(x) { std::cout << "Test(" << x << ")\n"; }
        ~Test() { std::cout << "~Test(" << x << ")\n"; }
    };
    UniquePtr<Test> pt(new Test(5));
    std::cout << "pt->x = " << pt->x << "\n";
    pt.reset(new Test(10));

    // 6. Проверка самоприсваивания перемещением
    UniquePtr<int> p4(new int(999));
    p4 = std::move(p4);        // не должно ничего сломать
    std::cout << "p4 after self-move: " << *p4 << "\n";
}

void test_with_deleter() {
    using vs::UniquePtr;
    using vs::DeleteCounter;

    std::cout << "\n=== Custom deleter tests ===\n";

    // 1. Deleter для FILE*
    {
        auto file_deleter = [](FILE* f) { if (f) { std::cout << "Closing file\n"; fclose(f); } };
        UniquePtr<FILE, decltype(file_deleter)> fptr(fopen("test_input.txt", "r"), file_deleter);
        if (fptr) {
            std::cout << "File opened successfully\n";
            // читаем первый символ для проверки
            char ch;
            if (fread(&ch, 1, 1, fptr.get()) == 1) {
                std::cout << "First char: " << ch << '\n';
            }
        }
    } // здесь файл закроется

    // 2. Deleter для malloc/free
    {
        auto free_deleter = [](char* p) { free(p); };
        UniquePtr<char, decltype(free_deleter)> buf(static_cast<char*>(malloc(100)), free_deleter);
        if (buf) {
            snprintf(buf.get(), 100, "Hello from malloc!");
            std::cout << "Buffer: " << buf.get() << '\n';
        }
    }

    // 3. Deleter с состоянием (счётчик)
    vs::delete_count = 0;
    {
        DeleteCounter counter;
        UniquePtr<int, DeleteCounter> p1(new int(100), counter);
        UniquePtr<int, DeleteCounter> p2(new int(200), counter);
        std::cout << "After two allocations, delete_count = " << vs::delete_count << " (should be 0)\n";
        p1.reset();  // удаляет 100
        std::cout << "After p1.reset(), delete_count = " << vs::delete_count << " (should be 1)\n";
        p2.reset(new int(300));  // удаляет 200, создаёт 300
        std::cout << "After p2.reset(new int(300)), delete_count = " << vs::delete_count << " (should be 2)\n";
    } // p2 уничтожается, удаляет 300 -> delete_count = 3
    std::cout << "After scope exit, delete_count = " << vs::delete_count << " (should be 3)\n";

    // 4. Проверка get_deleter()
    {
        UniquePtr<int, DeleteCounter> p(new int(42), DeleteCounter{});
        auto& del = p.get_deleter();
        static_assert(std::is_same_v<decltype(del), DeleteCounter&>);
        std::cout << "get_deleter works\n";
    }

    // 5. release с кастомным deleter
    {
        bool deleter_called = false;
        auto test_deleter = [&deleter_called](int* p) { deleter_called = true; delete p; };
        UniquePtr<int, decltype(test_deleter)> p(new int(10), test_deleter);
        int* raw = p.release();
        std::cout << "After release, deleter called? " << (deleter_called ? "yes" : "no") << " (should be no)\n";
        delete raw;  // удаляем сами
    }

    // 6. Самоприсваивание с deleter
    {
        auto dummy = [](int* p) { delete p; };
        UniquePtr<int, decltype(dummy)> p(new int(999), dummy);
        p = std::move(p);
        std::cout << "Self-move with deleter: *p = " << *p << '\n';
    }

    // 7. reset с nullptr (проверяем, что не вызываем deleter для nullptr)
    {
        auto no_null_deleter = [](int* p) {
            if (!p) throw std::logic_error("deleter called on nullptr");
            delete p;
            };
        UniquePtr<int, decltype(no_null_deleter)> p(nullptr, no_null_deleter);
        p.reset(new int(42));   // m_ptr был nullptr, не должен вызвать deleter
        std::cout << "nullptr reset with new pointer: " << *p << '\n';
    }
}

void test_array() {
    using vs::UniqueArrayPtr; // vs::UniquePtr, если любишь длинные записи
    using vs::UniquePtr;

    // 1. Создание массива через new[]
    UniqueArrayPtr<int> arr(new int[5]);
    for (int i = 0; i < 5; ++i) {
        arr[i] = (i + 1) * 10;  // operator[]
    }
    for (int i = 0; i < 5; ++i) {
        std::cout << arr[i] << ' ';
    }
    std::cout << '\n';

    // 2. Перемещение
    UniqueArrayPtr<int> arr2(std::move(arr));
    if (!arr) std::cout << "arr is now empty\n";
    std::cout << "arr2[2] = " << arr2[2] << '\n';

    // 3. reset
    arr2.reset(new int[3] {1, 2, 3});  // удаляет старый массив из 5
    std::cout << "arr2.get() = " << arr2.get() << " (address)\n";

    // 4. release
    int* raw = arr2.release();
    std::cout << "arr2 empty? " << !arr2 << '\n';
    delete[] raw;  // ручное удаление

    // 5. Кастомный deleter для массива (с подсчётом удалений)
    int array_delete_count = 0;
    auto array_deleter = [&](int* p) { ++array_delete_count; delete[] p; };
    {
        UniquePtr<int[], decltype(array_deleter)> arr3(new int[2] {10, 20}, array_deleter);
        std::cout << arr3[0] << ' ' << arr3[1] << '\n';
        arr3.reset();
    }
    std::cout << "Array deleted count: " << array_delete_count << " (should be 1)\n";
}

int main() {
	test_simple_scenaries();
    test_with_deleter();
    test_array();
}