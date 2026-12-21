#pragma once
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <stdexcept>
#include <cmath>

enum class Associativity {//как группировать операции одного приоритета
    Left,
    Right
};

// Базовый интерфейс любой операции
class IOperation {
public:
    virtual ~IOperation() = default;
    virtual std::string getName() const = 0; //должна вернуть имя
    virtual int getPrecedence() const = 0;//приоритет
    virtual Associativity getAssociativity() const = 0;//ассоциативность
    virtual size_t getArity() const = 0;//арность
    virtual double execute(const std::vector<double>& args) const = 0;//виртуальный деструктор
};

// Базовый класс бинарных операций (2 аргумента)
class BinaryOperation : public IOperation {
public:
    size_t getArity() const override { return 2; }//арность всегда 2
    double execute(const std::vector<double>& args) const override {
        if (args.size() != 2) {//проверка на размер вектора
            throw std::invalid_argument("Бинарная операция требует 2 аргумента");
        }
        return apply(args[0], args[1]);//вызывается апли
    }//наследнику остается только написать формулу
    virtual double apply(double left, double right) const = 0;
};

// Конкретные операции
class AddOperation : public BinaryOperation {
public:
    std::string getName() const override { return "+"; }//имя "плюс"
    int getPrecedence() const override { return 1; }//приоритет 1
    Associativity getAssociativity() const override { return Associativity::Left; }//левоассоциативное
    double apply(double a, double b) const override { return a + b; }//формула
};

class SubtractOperation : public BinaryOperation {
public:
    std::string getName() const override { return "-"; }
    int getPrecedence() const override { return 1; }
    Associativity getAssociativity() const override { return Associativity::Left; }
    double apply(double a, double b) const override { return a - b; }
};

class MultiplyOperation : public BinaryOperation {
public:
    std::string getName() const override { return "*"; }
    int getPrecedence() const override { return 2; }//приоритет 2
    Associativity getAssociativity() const override { return Associativity::Left; }//левоассоциативная
    double apply(double a, double b) const override { return a * b; }
};

class DivideOperation : public BinaryOperation {
public:
    std::string getName() const override { return "/"; }
    int getPrecedence() const override { return 2; }
    Associativity getAssociativity() const override { return Associativity::Left; }
    double apply(double a, double b) const override {
        if (b == 0.0) throw std::runtime_error("Деление на ноль!");
        return a / b;
    }
};

class PowerOperation : public BinaryOperation {
public:
    std::string getName() const override { return "^"; }
    int getPrecedence() const override { return 3; }//у степени приоритет 3, правоассоциативная
    Associativity getAssociativity() const override { return Associativity::Right; }
    double apply(double a, double b) const override { double result = std::pow(a, b);
        if (!std::isfinite(result)) throw std::runtime_error("Недопустимый результат степени");
        return result; }
};

// Новая операция — демонстрация расширяемости
class ModuloOperation : public BinaryOperation {
public:
    std::string getName() const override { return "%"; }
    int getPrecedence() const override { return 2; }
    Associativity getAssociativity() const override { return Associativity::Left; }
    double apply(double a, double b) const override { //модуль
        if (b == 0.0) throw std::runtime_error("Деление на ноль (mod)!");
        return std::fmod(a, b);
    }
};

// Реестр операций
class OperationRegistry {
private:
    std::unordered_map<std::string, std::shared_ptr<IOperation>> operations;
//Реестр — это словарь, где ключ — имя операции, значение — умный указатель на неё
//Чтобы добавить новую операцию, достаточно создать класс и зарегистрировать его
public:
    void registerOperation(std::shared_ptr<IOperation> op) {
        operations[op->getName()] = op;
    }

    bool hasOperation(const std::string& name) const {
        return operations.find(name) != operations.end();
    }

    std::shared_ptr<IOperation> getOperation(const std::string& name) const {
        auto it = operations.find(name);
        if (it == operations.end()) {
            throw std::runtime_error("Неизвестная операция: " + name);
        }
        return it->second;
    }
};
