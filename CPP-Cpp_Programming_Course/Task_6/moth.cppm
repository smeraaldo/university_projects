export module moth;
import <string>;

const static constexpr size_t MOVING_COST = 10;

export enum moth_type : char {BASIC = '*', LETTER = 'A', DIGIT = '1', FUSSY = '!'};

export class Moth {
public:
    Moth(std::string& s, size_t position, moth_type type, size_t vitality, size_t parameter) : text(s), position(position), type(type), vitality(vitality), parameter(parameter) {}
    void living_cycle() {
        if (Moth::vitality == 0)
            return;
        move_and_eat();
    }
    std::string toString() const {
        std::string s = std::string(1, Moth::type) +
            " " + std::to_string(Moth::parameter) +
            " " + std::to_string(Moth::position) +
            " " + std::to_string(Moth::vitality);
        return s;
    }
    virtual ~Moth() = default;
protected:
    std::string& text;
    size_t position;
    moth_type type;
    size_t vitality;
    size_t parameter;
private:
    virtual void move_and_eat() = 0;
};

export class Basic_moth : public Moth {
public:
    Basic_moth(std::string& s, size_t position, moth_type type, size_t vitality,
        size_t parameter) : Moth(s, position, type, vitality, parameter) {}
    void move_and_eat() override {
        if (Moth::vitality < Moth::parameter * MOVING_COST) {
            Moth::vitality = 0;
            return;
        } else {
            Moth::vitality -= Moth::parameter * MOVING_COST;
            Moth::position = (Moth::position + Moth::parameter) % Moth::text.size();
        }
        if (Moth::text.at(Moth::position) == ' ')
            Moth::vitality = (Moth::vitality > ' ' ? Moth::vitality :  ' ') - ' ';
        else {
            Moth::vitality += Moth::text.at(Moth::position);
            Moth::text.at(Moth::position) = ' ';
        }
    }
};

export class Letter_moth : public Moth {
public:
    Letter_moth(std::string& s, size_t position, moth_type type,
        size_t vitality, size_t parameter) :
        Moth(s, position, type, vitality, parameter) {}
    void move_and_eat() override {
        if (Moth::vitality < Moth::parameter * MOVING_COST) {
            Moth::vitality = 0;
            return;
        } else {
            Moth::vitality -= Moth::parameter * MOVING_COST;
            Moth::position = (Moth::position + Moth::parameter) % Moth::text.size();
        }
        if (Moth::text.at(Moth::position) == ' ')
            Moth::vitality = (Moth::vitality > ' ' ? Moth::vitality :  ' ') - ' ';
        else if (std::isalpha(Moth::text.at(Moth::position))) {
            Moth::vitality += Moth::text.at(Moth::position);
            Moth::text.at(Moth::position) = ' ';
        }
    }
};

export class Digit_moth : public Moth {
public:
    Digit_moth(std::string& s, size_t position, moth_type type, size_t vitality,
        size_t parameter) : Moth(s, position, type, vitality, parameter) {}
    void move_and_eat() override {
        if (Moth::vitality < Moth::parameter * MOVING_COST) {
            Moth::vitality = 0;
            return;
        } else {
            Moth::vitality -= Moth::parameter * MOVING_COST;
            Moth::position = (Moth::position + Moth::parameter) % Moth::text.size();
        }
        if (Moth::text.at(Moth::position) == ' ')
            Moth::vitality = (Moth::vitality > ' ' ? Moth::vitality :  ' ') - ' ';
        else if (std::isdigit(Moth::text.at(Moth::position))) {
            Moth::vitality += Moth::text.at(Moth::position);
            Moth::text.at(Moth::position) = ' ';
        }
    }
};

export class Fussy_moth : public Moth {
public:
    Fussy_moth(std::string& s, size_t position, moth_type type, size_t vitality,
        size_t parameter) : Moth(s, position, type, vitality, parameter) {
        Fussy_moth::next_move_value = 1;
    }
private:
    size_t next_move_value;
    void move_and_eat() override {
        if (Moth::vitality < Fussy_moth::next_move_value * MOVING_COST) {
            Moth::vitality = 0;
            return;
        } else {
            Moth::vitality -= Fussy_moth::next_move_value * MOVING_COST;
            Moth::position = (Moth::position + Fussy_moth::next_move_value) % Moth::text.size();
        }
        if (Moth::text.at(Moth::position) == ' ')
            Moth::vitality = (Moth::vitality > ' ' ? Moth::vitality :  ' ') - ' ';
        else if (!std::isalnum(Moth::text.at(Moth::position))) {
            Moth::vitality += Moth::text.at(Moth::position);
            Moth::text.at(Moth::position) = ' ';
        }
        Fussy_moth::next_move_value = Fussy_moth::next_move_value % Moth::parameter + 1;
    }
};
