#include "calculator.hpp"
#include <iostream>
#include <utility>

int main() {
    auto registry = std::make_shared<OperationRegistry>();
    registry->registerOperation(std::make_shared<AddOperation>());
    registry->registerOperation(std::make_shared<SubtractOperation>());
    registry->registerOperation(std::make_shared<MultiplyOperation>());
    registry->registerOperation(std::make_shared<DivideOperation>());
    registry->registerOperation(std::make_shared<PowerOperation>());
    Calculator calc(registry);
    int total = 0, passed = 0;
    auto reject = [&](const std::string& expr) {
        ++total;
        try { calc.calculate(expr); }
        catch (const std::runtime_error&) { ++passed; return; }
        std::cerr << "Expected error: " << expr << '\n';
    };
    reject("17%5");
    registry->registerOperation(std::make_shared<ModuloOperation>());
    const std::vector<std::pair<std::string,double>> cases{
        {"17%5",2},{"17%5*3",6},{"-7.5%2",-1.5},{"2+3*4",14},
        {"(2+3)*4",20},{"2^3^2",512},{"20/5/2",2},{"-2^2",-4},
        {"(-2)^2",4},{"2^-3",0.125},{"2*-3",-6},{"-(2+3)^2",-25},
        {"1--2",3},{" .5 + 1.25 ",1.75},{"0.1+0.2",0.3},{"12-3*2^2",0}
    };
    for (const auto& [expr,expected] : cases) {
        ++total;
        try {
            if (std::abs(calc.calculate(expr)-expected) < 1e-9) { ++passed; continue; }
        } catch (const std::exception& e) { std::cerr << e.what() << ' '; }
        std::cerr << "Failed: " << expr << '\n';
    }
    for (auto expr : {"1/0","5%0","(2+3","2+3)","2@3","1.2.3+2","2 3+",
                      "2(3)","()","3+","*2","."," ","(-1)^0.5","0^-1"}) reject(expr);
    std::cout << passed << "/" << total << '\n';
    return passed == total ? 0 : 1;
}
