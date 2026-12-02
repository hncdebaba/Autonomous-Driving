#include <iostream>
#include <string>
#include <vector>

// 第一周示例程序：Hello World + 一点 C++ 基础语法
int main() {
    std::cout << "Hello, World!" << std::endl;
    std::cout << "------------------------" << std::endl;

    const std::string name = "Ubuntu 20.04";
    int year = 2020;
    std::cout << "Running on " << name << " (LTS " << year << ")" << std::endl;

    std::vector<int> nums = {1, 2, 3, 4, 5};
    int sum = 0;
    for (int n : nums) {
        sum += n;
    }
    std::cout << "1+2+3+4+5 = " << sum << std::endl;

    std::cout << "------------------------" << std::endl;
    std::cout << "VSCode + g++ + gdb 环境验证成功。" << std::endl;
    return 0;
}
