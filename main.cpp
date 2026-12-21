#include <iostream>
#include <string>
#include <memory>
#include "operations.hpp"
#include "calculator.hpp"

int main() {
    auto registry = std::make_shared<OperationRegistry>();
//Создаю реестр, регистрирую операции +, -, *, /, ^, %, передаю реестр в калькулятор
    // Регистрация стандартных операций
    registry->registerOperation(std::make_shared<AddOperation>());
    registry->registerOperation(std::make_shared<SubtractOperation>());
    registry->registerOperation(std::make_shared<MultiplyOperation>());
    registry->registerOperation(std::make_shared<DivideOperation>());

    // Расширение калькулятора новыми операциями
    registry->registerOperation(std::make_shared<PowerOperation>());
    registry->registerOperation(std::make_shared<ModuloOperation>());

    Calculator calc(registry);
//вывод
    std::cout << "=== Расширяемый калькулятор ===" << std::endl;
    std::cout << "Поддерживаемые операции: +, -, *, /, ^, %" << std::endl;
    std::cout << "Унарный минус поддерживается (например: -5, 2*-3, (-1)+4)" << std::endl;
    std::cout << "Введите выражение (или 'exit' для выхода):" << std::endl;

    std::string input;
    while (true) {
        std::cout << "\n> ";
        if (!std::getline(std::cin, input) || input == "exit") {
            break; //читает строку, если exit - выход из калькулятора
        }
        if (input.empty()) continue; //если пусто - пропускаем

        try {
            double result = calc.calculate(input);//считаем результат и выводим
            std::cout << "Результат: " << result << std::endl;
        } catch (const std::exception& e) {
            std::cout << "Ошибка: " << e.what() << std::endl;
        }
    }

    return 0;
}