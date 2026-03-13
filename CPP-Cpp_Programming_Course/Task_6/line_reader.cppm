export module line_reader;
import <regex>;
import <iostream>;
import <string>;
import texts;

const std::regex text(R"(^TEXT \d+ [\x21-\x7E]*$)");
const std::regex insert_moth(R"(^MOTH \d+ \d+ [*A1!] \d+ [1-9][0-9]?$)");
const std::regex feed(R"(^FEED \d+ \d+$)");
const std::regex printm(R"(^PRINTM \d+$)");
const std::regex printt(R"(^PRINTT \d+$)");
const std::regex del(R"(^DELETE \d+$)");

const constexpr std::string error_message = "ERROR ";

export class wrongInputLine: public std::exception {
    const char* what() const noexcept override {
        return "Incorrect input characters.";
    }
};

export class Line_reader {
public:
    // Returns false if and only if the input has ended.
    static bool read_line() {
        std::string input;
        if (std::cin.eof())
            return false;

        std::getline(std::cin, input);
        if (input.size() == 0)
            return false;

        Line_reader::line_count++;

        try {
            std::stringstream stream(input);
            std::string s;
            if (std::regex_match(input, text)) {
                stream >> s;
                stream >> s;
                // std::stoi() throws exception, when number is out of range.
                size_t text_number = std::stoi(s);
                stream >> s;
                Moth_colony::add_text(text_number, s);
            } else if (std::regex_match(input, insert_moth)) {
                stream >> s;
                stream >> s;
                size_t text_number = std::stoi(s);
                stream >> s;
                size_t field_number = std::stoi(s);
                stream >> s;
                char moth_type = s.at(0);
                stream >> s;
                size_t vitality = std::stoi(s);
                stream >> s;
                size_t parameter = std::stoi(s);
                Moth_colony::add_moth(text_number, field_number, moth_type, vitality, parameter);
            } else if (std::regex_match(input, feed)) {
                stream >> s;
                stream >> s;
                size_t text_number = std::stoi(s);
                stream >> s;
                size_t cycles_number = std::stoi(s);
                Moth_colony::feed(text_number, cycles_number);
            } else if (std::regex_match(input, printm)) {
                stream >> s;
                stream >> s;
                size_t text_number = std::stoi(s);
                Moth_colony::print_moths(text_number);
            } else if (std::regex_match(input, printt)) {
                stream >> s;
                stream >> s;
                size_t text_number = std::stoi(s);
                Moth_colony::print_line(text_number);
            } else if (std::regex_match(input, del)) {
                stream >> s;
                stream >> s;
                size_t text_number = std::stoi(s);
                Moth_colony::delete_text(text_number);
            } else {
                throw wrongInputLine();
            }
        } catch (std::exception& e) {
            std::cerr << error_message << Line_reader::line_count << "\n";
        }

        return true;
    }

private:
    static size_t line_count;
};

size_t Line_reader::line_count = 0;
