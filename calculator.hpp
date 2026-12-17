#pragma once
#include "operations.hpp"
#include <string>
#include <vector>
#include <stack>
#include <sstream>
#include <cctype>

class Calculator {
private:
    std::shared_ptr<OperationRegistry> registry;

    // Проверка: токен является числом
    static bool isNumber(const std::string& t) {
        return !t.empty() &&
               (std::isdigit(static_cast<unsigned char>(t[0])) || t[0] == '.');
    }

    // Разбиение строки на отдельные токены
    std::vector<std::string> tokenize(const std::string& expr) const {
        std::vector<std::string> tokens;
        std::vector<int> unaryDepth; // на какой глубине скобок ждём конца операнда унарного минуса
        int depth = 0;
        size_t i = 0;
        bool expectOperand = true;

        // следующий непробельный символ
        auto nextChar = [&](size_t pos) -> char {
            while (pos < expr.length() && std::isspace(static_cast<unsigned char>(expr[pos]))) pos++;
            return pos < expr.length() ? expr[pos] : '\0';
        };

        // унарный минус превращается в (0 - операнд), здесь закрываем скобку после операнда
        // если дальше идёт '^', ждём конца степени: -2^2 = -(2^2)
        auto closeUnary = [&]() {
            if (nextChar(i) == '^') return;
            while (!unaryDepth.empty() && unaryDepth.back() == depth) {
                tokens.push_back(")");
                unaryDepth.pop_back();
            }
        };

        while (i < expr.length()) {
            if (std::isspace(static_cast<unsigned char>(expr[i]))) {
                i++;
                continue;
            }

            // Считывание чисел (включая дробные)
            if (std::isdigit(static_cast<unsigned char>(expr[i])) || expr[i] == '.') {
                if (!expectOperand) throw std::runtime_error("Пропущена операция");
                std::string num;
                while (i < expr.length() &&
                       (std::isdigit(static_cast<unsigned char>(expr[i])) || expr[i] == '.')) {
                    num += expr[i++];
                }
                if (num == "." || num.find('.') != num.rfind('.'))
                    throw std::runtime_error("Неверная запись числа");
                expectOperand = false;
                tokens.push_back(num);
                closeUnary();
                continue;
            }

            // Скобки
            if (expr[i] == '(') {
                if (!expectOperand) throw std::runtime_error("Пропущена операция");
                tokens.push_back("(");
                depth++;
                i++;
                continue;
            }
            if (expr[i] == ')') {
                if (depth == 0) throw std::runtime_error("Несогласованные скобки");
                if (expectOperand) throw std::runtime_error("Ожидался операнд");
                tokens.push_back(")");
                depth--;
                i++;
                closeUnary();
                continue;
            }

            // Символы операций (+, -, *, /, ^, %)
            std::string op(1, expr[i++]);

            // Унарный минус: в начале выражения, после '(' или после другой операции
            if (!registry->hasOperation(op))
                throw std::runtime_error("Неизвестный символ: " + op);
            bool unary = op == "-" && expectOperand;
            if (expectOperand && !unary) throw std::runtime_error("Ожидался операнд");
            expectOperand = true;
            if (unary) {
                tokens.push_back("(");
                tokens.push_back("0");
                unaryDepth.push_back(depth);
            }
            tokens.push_back(op);
        }
        if (depth != 0) throw std::runtime_error("Несогласованные скобки");
        if (expectOperand) throw std::runtime_error("Ожидался операнд");
        return tokens;
    }

    // Перевод в обратную польскую нотацию (алгоритм Дейкстры)
    std::vector<std::string> toRPN(const std::vector<std::string>& tokens) const {
        std::vector<std::string> output;
        std::stack<std::string> opStack;

        for (const auto& token : tokens) {
            if (isNumber(token)) {
                output.push_back(token);
            } else if (registry->hasOperation(token)) {
                auto op1 = registry->getOperation(token);
                while (!opStack.empty() && registry->hasOperation(opStack.top())) {
                    auto op2 = registry->getOperation(opStack.top());
                    bool leftAssoc = (op1->getAssociativity() == Associativity::Left &&
                                      op1->getPrecedence() <= op2->getPrecedence());
                    bool rightAssoc = (op1->getAssociativity() == Associativity::Right &&
                                       op1->getPrecedence() < op2->getPrecedence());

                    if (leftAssoc || rightAssoc) {
                        output.push_back(opStack.top());
                        opStack.pop();
                    } else {
                        break;
                    }
                }
                opStack.push(token);
            } else if (token == "(") {
                opStack.push(token);
            } else if (token == ")") {
                while (!opStack.empty() && opStack.top() != "(") {
                    output.push_back(opStack.top());
                    opStack.pop();
                }
                if (opStack.empty()) {
                    throw std::runtime_error("Несогласованные скобки");
                }
                opStack.pop(); // Удаляем '('
            } else {
                throw std::runtime_error("Неизвестный символ: " + token);
            }
        }

        while (!opStack.empty()) {
            if (opStack.top() == "(" || opStack.top() == ")") {
                throw std::runtime_error("Несогласованные скобки");
            }
            output.push_back(opStack.top());
            opStack.pop();
        }

        return output;
    }

public:
    explicit Calculator(std::shared_ptr<OperationRegistry> reg) : registry(reg) {}

    double calculate(const std::string& expression) const {
        auto tokens = tokenize(expression);
        auto rpn = toRPN(tokens);

        std::stack<double> values;
        for (const auto& token : rpn) {
            if (isNumber(token)) {
                values.push(std::stod(token));
            } else if (registry->hasOperation(token)) {
                auto op = registry->getOperation(token);
                if (values.size() < op->getArity()) {
                    throw std::runtime_error("Недостаточно операндов для операции " + token);
                }

                std::vector<double> args(op->getArity());
                for (size_t i = op->getArity(); i-- > 0;) {
                    args[i] = values.top();
                    values.pop();
                }
                values.push(op->execute(args));
            }
        }

        if (values.size() != 1) {
            throw std::runtime_error("Ошибка в синтаксисе выражения");
        }
        return values.top();
    }
};
