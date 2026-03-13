export module texts;
import <iostream>;
import <string>;
import <vector>;
import <map>;
import <memory>;
import moth;

export class wrongArguments: public std::exception {
    const char* what() const noexcept override {
        return "Incorrect arguments.";
    }
};

// Moth_colony class mustn't be created.
export class Moth_colony {
public:
    static void add_text(size_t text_number, std::string text) {
        if (texts.contains(text_number))
            throw wrongArguments();
        texts.insert({text_number, text});
        moths.emplace(text_number, std::vector<std::unique_ptr<Moth>>());
    }

    static void add_moth(size_t text_number, size_t field_number, char type, size_t vitality, size_t parameter) {
        if (!texts.contains(text_number) ||
            field_number >= texts.at(text_number).size() ||
            vitality == 0 || parameter < 1 || 99 < parameter)
            throw wrongArguments();

        switch (type) {
        case moth_type::BASIC:
            moths.at(text_number).push_back(std::make_unique<Basic_moth>(
                texts.at(text_number), field_number, static_cast<moth_type>(type), vitality, parameter));
            break;
        case moth_type::LETTER:
            moths.at(text_number).push_back(std::make_unique<Letter_moth>(
                texts.at(text_number), field_number, static_cast<moth_type>(type), vitality, parameter));
            break;
        case moth_type::DIGIT:
            moths.at(text_number).push_back(std::make_unique<Digit_moth>(
                texts.at(text_number), field_number, static_cast<moth_type>(type), vitality, parameter));
            break;
        case moth_type::FUSSY:
            moths.at(text_number).push_back(std::make_unique<Fussy_moth>(
                texts.at(text_number), field_number, static_cast<moth_type>(type), vitality, parameter));
            break;
        }
    }

    static void feed(size_t text_number, size_t cycles_number) {
        if (!texts.contains(text_number) || cycles_number < 1)
            throw wrongArguments();

        for (size_t i = 0; i < cycles_number; i++)
            for (size_t j = 0; j < Moth_colony::moths.at(text_number).size(); j++)
                Moth_colony::moths.at(text_number).at(j)->living_cycle();
    }

    static void print_line(size_t text_number) {
        if (!texts.contains(text_number))
            throw wrongArguments();

        std::cout << Moth_colony::texts.at(text_number) << "\n";
    }

    static void print_moths(size_t text_number) {
        if (!texts.contains(text_number))
            throw wrongArguments();

        for (size_t i = 0; i < Moth_colony::moths.at(text_number).size(); i++)
            std::cout << Moth_colony::moths.at(text_number).at(i)->toString() << "\n";
    }

    static void delete_text(size_t text_number) {
        if (!texts.contains(text_number))
            throw wrongArguments();

        Moth_colony::texts.erase(text_number);
        Moth_colony::moths.erase(text_number);
    }

    static void clean() {
        Moth_colony::texts.clear();
        Moth_colony::moths.clear();
    }

private:
    static std::map<size_t, std::string> texts;
    static std::map<size_t, std::vector<std::unique_ptr<Moth>>> moths;
};

std::map<size_t, std::string> Moth_colony::texts = {};
std::map<size_t, std::vector<std::unique_ptr<Moth>>> Moth_colony::moths = {};
