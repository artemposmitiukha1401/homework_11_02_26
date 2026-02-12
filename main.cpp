#include <condition_variable>
#include <cstring>
#include <fstream>
#include <iostream>
#include <mutex>
#include <vector>

std::vector<int> values;
std::condition_variable cv;
bool flag = false;
std::mutex m;

int lines_count = 0;

int GenerateNum() { return 20 + rand() % 100; }

bool CheckFile(std::string filename, char operation) {
    if (operation == 'w') {
        std::ofstream file(filename + ".txt");
        if (!file.is_open()) {
            std::cerr << "Could not open " << filename << ".txt\n";
            if (file.bad())
                std::cerr << "Error occurred: badbit" << std::endl;
            if (file.fail())
                std::cerr << strerror(errno) << std::endl;
            file.close();
            return false;
        }
        file.close();
    } else if (operation == 'r') {
        std::ifstream file(filename + ".txt");
        if (!file.is_open()) {
            std::cerr << "Could not open " << filename << ".txt\n";
            if (file.bad())
                std::cerr << "Error occurred: badbit" << std::endl;
            if (file.fail())
                std::cerr << strerror(errno) << std::endl;
            file.close();
            return false;
        }
        file.close();
    }

    return true;
}

void GenerateValues() {
    std::lock_guard<std::mutex> lock(m);
    std::ofstream target_file("values.txt", std::ios::trunc);
    lines_count = GenerateNum();

    if (!CheckFile("values", 'w')) return;
    for (int i = 0; i < lines_count; i++)
        target_file << GenerateNum() << std::endl;
}

void Producer() {
    std::ifstream target_file("values.txt");
    if (!CheckFile("values", 'r')) {
        std::lock_guard<std::mutex> lock(m);
        flag = true;
        cv.notify_all();
        target_file.close();
    }
    values.reserve(lines_count);
    while (!target_file.eof()) {
        std::string line;
        std::getline(target_file, line);
        {
            std::lock_guard<std::mutex> lock(m);
            values.push_back(atoi(line.c_str()));
        }
        flag = true;
        cv.notify_one();
    }
    target_file.close();
    flag = true;
    cv.notify_all();
}

void Consumer() {
    int added_values_count = 0;

    while (true) {
        std::unique_lock<std::mutex> lock(m);

        cv.wait(lock, [&]() { return added_values_count < values.size() || flag; });

        while (added_values_count < values.size()) {
            std::cout << values[added_values_count] * 2 << std::endl;
            added_values_count++;
        }

        if (added_values_count == values.size() && flag) {
            break;
        }
    }
}

int main() {
    GenerateValues();
    std::thread t1(Producer);
    std::thread t2(Consumer);
    t1.join();
    t2.join();

    return 0;
}
