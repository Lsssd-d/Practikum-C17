#include <cstddef>
#include <exception>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

struct Node {
    int value;
    Node* left;
    Node* right;

    explicit Node(int number)
            : value(number),
              left(nullptr),
              right(nullptr) {}
};

bool isDigit(char symbol) {
    return symbol >= '0' && symbol <= '9';
}

std::runtime_error tokenError(
        std::size_t position,
        const std::string& reason
) {
    return std::runtime_error(
            std::string("Ошибка в элементе №")
            + std::to_string(position)
            + ": " + reason + "."
    );
}

int parseNumber(
        const std::string& token,
        std::size_t position
) {
    if (token.empty()) {
        throw tokenError(position, "пустой элемент");
    }

    std::size_t start = 0;

    if (token[0] == '+' || token[0] == '-') {
        start = 1;
    }

    if (start == token.size()) {
        throw tokenError(
                position,
                "после знака нет цифр"
        );
    }

    for (std::size_t i = start; i < token.size(); ++i) {
        if (!isDigit(token[i])) {
            throw tokenError(
                    position,
                    std::string("недопустимый символ в позиции ")
                    + std::to_string(i + 1)
            );
        }
    }

    std::size_t processed = 0;
    int value = 0;

    try {
        value = std::stoi(token, &processed, 10);
    } catch (const std::invalid_argument&) {
        throw tokenError(
                position,
                "невозможно преобразовать в число"
        );
    } catch (const std::out_of_range&) {
        throw tokenError(
                position,
                "число выходит за диапазон int"
        );
    }

    if (processed != token.size()) {
        throw tokenError(
                position,
                "число преобразовано не полностью"
        );
    }

    return value;
}

long long checkedAdd(long long a, long long b) {
    constexpr long long minimum =
            std::numeric_limits<long long>::min();

    constexpr long long maximum =
            std::numeric_limits<long long>::max();

    if (b > 0 && a > maximum - b) {
        throw std::overflow_error("Sum is too large");
    }

    if (b < 0 && a < minimum - b) {
        throw std::overflow_error("Sum is too small");
    }

    return a + b;
}

void insertNodeIterative(Node*& root, int value) {
    Node** link = &root;

    while (*link != nullptr) {
        Node* current = *link;

        if (value < current->value) {
            link = &current->left;
        } else {
            link = &current->right;
        }
    }

    *link = new Node(value);
}

void destroyTreeIterative(Node*& root) noexcept {
    while (root != nullptr) {
        if (root->left != nullptr) {
            Node* left = root->left;

            root->left = left->right;
            left->right = root;
            root = left;
        } else {
            Node* right = root->right;

            delete root;
            root = right;
        }
    }
}

long long sumSubtreeIterative(const Node* root) {
    std::vector<const Node*> pending;

    if (root != nullptr) {
        pending.push_back(root);
    }

    long long sum = 0;

    while (!pending.empty()) {
        const Node* current = pending.back();
        pending.pop_back();

        sum = checkedAdd(sum, current->value);

        if (current->right != nullptr) {
            pending.push_back(current->right);
        }

        if (current->left != nullptr) {
            pending.push_back(current->left);
        }
    }

    return sum;
}

Node* buildTreeFromFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);

    if (!file.is_open()) {
        throw std::runtime_error(
                "Ошибка открытия входного файла: " + filename
        );
    }

    Node* root = nullptr;
    std::string token;
    std::size_t position = 1;
    bool sawAnyCharacter = false;
    char symbol = '\0';

    try {
        while (file.get(symbol)) {
            sawAnyCharacter = true;

            if (symbol == '|') {
                const int value = parseNumber(token, position);
                insertNodeIterative(root, value);

                token.clear();
                ++position;
            } else {
                token.push_back(symbol);
            }
        }

        if (file.bad() || !file.eof()) {
            throw std::runtime_error(
                    "Ошибка чтения файла: " + filename
            );
        }

        if (sawAnyCharacter) {
            const int value = parseNumber(token, position);
            insertNodeIterative(root, value);
        }

        return root;
    } catch (...) {
        destroyTreeIterative(root);
        throw;
    }
}

void writeResults(
        const std::string& filename,
        long long leftSum,
        long long rightSum
) {
    std::ofstream file(
            filename,
            std::ios::binary | std::ios::trunc
    );

    if (!file.is_open()) {
        throw std::runtime_error(
                "Ошибка открытия выходного файла: " + filename
        );
    }

    file << "left_sum=" << leftSum
         << '\n'
         << "right_sum=" << rightSum;

    if (!file) {
        throw std::runtime_error(
                "Ошибка записи в файл: " + filename
        );
    }

    file.close();

    if (!file) {
        throw std::runtime_error(
                "Ошибка закрытия выходного файла: " + filename
        );
    }
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr
                << "Usage: program input.txt output.txt\n";
        return 1;
    }

    Node* root = nullptr;

    try {
        root = buildTreeFromFile(argv[1]);

        long long leftSum = 0;
        long long rightSum = 0;

        if (root != nullptr) {
            leftSum = sumSubtreeIterative(root->left);
            rightSum = sumSubtreeIterative(root->right);
        }

        writeResults(argv[2], leftSum, rightSum);

        destroyTreeIterative(root);

        return 0;
    } catch (const std::exception& error) {
        destroyTreeIterative(root);

        std::cerr << error.what() << '\n';
        return 1;
    } catch (...) {
        destroyTreeIterative(root);

        std::cerr << "Unknown error\n";
        return 1;
    }
}
