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
//если токен не пустой и начинается с цифры или точки — считаем его числом. Дальше std::stod его распарсит
    // Проверка: токен является числом
    static bool isNumber(const std::string& t) {
        return !t.empty() &&
               (std::isdigit(static_cast<unsigned char>(t[0])) || t[0] == '.');
    }

    // Разбиение строки на отдельные токены
    std::vector<std::string> tokenize(const std::string& expr) const {
        std::vector<std::string> tokens; //складывает все цифры и знаки в вектор
        std::vector<int> unaryDepth; //для унарн. минуса, превращает -5 в (0-5)
        int depth = 0;//считает скобки для согласованности
        size_t i = 0;
        bool expectOperand = true;//ловит ошибки порядка токенов, например 2 3+

        //Возвращает следующий непробельный символ после pos
        //Нужно, чтобы решить, закрывать ли унарную скобку: если дальше ^, не закрываем
        auto nextChar = [&](size_t pos) -> char {
            while (pos < expr.length() && std::isspace(static_cast<unsigned char>(expr[pos]))) pos++;
            return pos < expr.length() ? expr[pos] : '\0';
        };

        //Закрывает скобки унарных минусов на текущей глубине
        // если дальше идёт '^',не закрываем и ждём конца степени: -2^2 = -(2^2)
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
//Читаю число целиком. Проверяю, что это не просто точка и не две точки (1.2.3 — ошибка)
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
//Перед ( должен ожидаться операнд, после ) — не должен. Проверяю, что не закрываем лишнюю скобку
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
            //Если символ — операция, проверяю, что она зарегистрирована
            if (!registry->hasOperation(op))
                throw std::runtime_error("Неизвестный символ: " + op);
            bool unary = op == "-" && expectOperand;
            // Если это - и мы ждём операнд — это унарный минус
            //Если ждём операнд, а операция не унарная — ошибка
            if (expectOperand && !unary) throw std::runtime_error("Ожидался операнд");
            expectOperand = true;
            if (unary) {
                tokens.push_back("(");
                tokens.push_back("0");
                unaryDepth.push_back(depth);
            }
            tokens.push_back(op);
        }
//проверяю, что все скобки закрыты и выражение не заканчивается операцией (3+ — ошибка)
        if (depth != 0) throw std::runtime_error("Несогласованные скобки");
        if (expectOperand) throw std::runtime_error("Ожидался операнд");
        return tokens;
    }

    // Перевод в обратную польскую нотацию (алгоритм Дейкстры)
    //Превращает инфиксную запись в постфиксную: 2+3*4 - 2 3 4 * +
    std::vector<std::string> toRPN(const std::vector<std::string>& tokens) const {
        std::vector<std::string> output;
        std::stack<std::string> opStack;
// пока в стеке есть операция с большим или равным приоритетом - выталкиваем ее в выход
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
                    //( кладём в стек. На ) выталкиваем всё до ( и удаляем (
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
                }//Если стек кончился, а ( не нашли — скобки несогласованы
                if (opStack.empty()) {
                    throw std::runtime_error("Несогласованные скобки");
                }
                opStack.pop(); // Удаляем '('
            } else {
                throw std::runtime_error("Неизвестный символ: " + token);
            }
        }

        while (!opStack.empty()) {
            //В конце выталкиваем остаток стека. Если там осталась скобка — ошибка
            if (opStack.top() == "(" || opStack.top() == ")") {
                throw std::runtime_error("Несогласованные скобки");
            }
            output.push_back(opStack.top());
            opStack.pop();
        }

        return output;
    }

public:
//Конструктор. Принимает реестр операций и сохраняет его в поле registry
//explicit — запрещает неявное преобразование
    explicit Calculator(std::shared_ptr<OperationRegistry> reg) : registry(reg) {}

    double calculate(const std::string& expression) const {
        auto tokens = tokenize(expression);
        auto rpn = toRPN(tokens);
//метод принимает строку выражения, возвращает результат типа double
//разбивает строку на токены, переводит их в обратную польскую нотацию, потом вычисляет по стеку
        std::stack<double> values;//стек для чисел
        for (const auto& token : rpn) {
            //Прохожу по каждому токену в обратной польской нотации
            if (isNumber(token)) {
                values.push(std::stod(token));
                //isNumber проверяет, что токен — число
                //std::stod парсит строку в double. Кладём в стек
            } else if (registry->hasOperation(token)) {
                //если токен это операция
                //Спрашиваем у реестра, есть ли такая операция
                auto op = registry->getOperation(token);
                if (values.size() < op->getArity()) {
                    //Проверяем, что в стеке достаточно аргументов для этой операции 
                    throw std::runtime_error("Недостаточно операндов для операции " + token);
                }
                //Создаём вектор аргументов нужного размера
                //Вынимаем из стека нужное количество значений и заполняем вектор с конца
                std::vector<double> args(op->getArity());
                for (size_t i = op->getArity(); i-- > 0;) {
                    args[i] = values.top();
                    values.pop();
                }
        //Вызываем execute, она сама вычисляет результат и кладём результат обратно в стек
                values.push(op->execute(args));
            }
        }
//В конце в стеке должен остаться ровно один элемент — результат. Если нет — ошибка
        if (values.size() != 1) {
            throw std::runtime_error("Ошибка в синтаксисе выражения");
        }
        return values.top();
    }
};
