// Password Generator & Checker
// Generates a random password from the options the user picks,
// and rates the strength of a password the user types.

#include <cctype>
#include <exception>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>

using namespace std;

// Character classes, stored as bit flags so they can be combined with |.
const int USE_LOWER = 1;   // 0001
const int USE_UPPER = 2;   // 0010
const int USE_DIGITS = 4;  // 0100
const int USE_SYMBOLS = 8; // 1000

const string LOWER_CHARS = "abcdefghijklmnopqrstuvwxyz";
const string UPPER_CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
const string DIGIT_CHARS = "0123456789";
const string SYMBOL_CHARS = "!@#$%^&*-_=+?";

// Reads a whole number inside [low, high]. Returns false at end of input.
bool readInt(const string &prompt, int low, int high, int &value) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            return false;
        }
        if (line.empty()) {
            continue;
        }
        try {
            size_t used = 0;
            int parsed = stoi(line, &used);
            if (used == line.size() && parsed >= low && parsed <= high) {
                value = parsed;
                return true;
            }
        } catch (const exception &) {
            // reported below
        }
        cout << "  Invalid input: enter a whole number from " << low
             << " to " << high << ".\n";
    }
}

// Reads a line that cannot be empty.
bool readText(const string &prompt, string &value) {
    while (true) {
        cout << prompt;
        if (!getline(cin, value)) {
            return false;
        }
        if (!value.empty()) {
            return true;
        }
        cout << "  This field cannot be empty.\n";
    }
}

// Asks a yes/no question.
bool askYesNo(const string &prompt) {
    string answer;
    while (true) {
        cout << prompt;
        if (!getline(cin, answer)) {
            return false;
        }
        if (answer == "y" || answer == "Y" || answer == "yes") {
            return true;
        }
        if (answer == "n" || answer == "N" || answer == "no") {
            return false;
        }
        cout << "  Please answer y or n.\n";
    }
}

// All the characters the password may use, for the chosen flags.
string buildAlphabet(int flags) {
    string alphabet;
    if (flags & USE_LOWER) {
        alphabet += LOWER_CHARS;
    }
    if (flags & USE_UPPER) {
        alphabet += UPPER_CHARS;
    }
    if (flags & USE_DIGITS) {
        alphabet += DIGIT_CHARS;
    }
    if (flags & USE_SYMBOLS) {
        alphabet += SYMBOL_CHARS;
    }
    return alphabet;
}

// Picks one character from the alphabet until the password has the wanted length.
// The generator is a random_device, not a mt19937: a Mersenne Twister's state can be
// recovered from about 624 of its own outputs, which is the wrong property for the
// one secret this program exists to produce. random_device draws from the operating
// system's CSPRNG (BCryptGenRandom on Windows, getrandom on Linux).
string generatePassword(int length, int flags, random_device &rng) {
    string alphabet = buildAlphabet(flags);
    uniform_int_distribution<size_t> pick(0, alphabet.size() - 1);

    string password;
    password.reserve(length);
    for (int i = 0; i < length; ++i) {
        password += alphabet[pick(rng)];
    }
    return password;
}

// Which character classes the password contains, as the same bit flags.
int detectClasses(const string &password) {
    int flags = 0;
    for (char c : password) {
        if (islower(static_cast<unsigned char>(c))) {
            flags |= USE_LOWER;
        } else if (isupper(static_cast<unsigned char>(c))) {
            flags |= USE_UPPER;
        } else if (isdigit(static_cast<unsigned char>(c))) {
            flags |= USE_DIGITS;
        } else {
            flags |= USE_SYMBOLS;
        }
    }
    return flags;
}

// A simple score: up to 7 points, then a few penalties for weak patterns.
int scorePassword(const string &password, int &flags) {
    flags = detectClasses(password);
    int length = static_cast<int>(password.size());

    int score = 0;
    if (length >= 8) score += 1;
    if (length >= 12) score += 1;
    if (length >= 16) score += 1;
    if (flags & USE_LOWER) score += 1;
    if (flags & USE_UPPER) score += 1;
    if (flags & USE_DIGITS) score += 1;
    if (flags & USE_SYMBOLS) score += 1;

    // Common weak patterns cost points.
    if (password.find("1234") != string::npos ||
        password.find("password") != string::npos ||
        password.find("qwerty") != string::npos) {
        score -= 2;
    }

    // A password made of one repeated character is weak however long it is.
    bool allSame = !password.empty();
    for (char c : password) {
        if (c != password[0]) {
            allSame = false;
            break;
        }
    }
    if (allSame) {
        score -= 3;
    }

    if (score < 0) {
        score = 0;
    }
    return score;
}

string strengthLabel(int score) {
    if (score >= 6) return "strong";
    if (score >= 4) return "medium";
    return "weak";
}

void printClasses(int flags) {
    cout << "  lowercase letters: " << ((flags & USE_LOWER) ? "yes" : "no") << "\n";
    cout << "  uppercase letters: " << ((flags & USE_UPPER) ? "yes" : "no") << "\n";
    cout << "  digits:            " << ((flags & USE_DIGITS) ? "yes" : "no") << "\n";
    cout << "  symbols:           " << ((flags & USE_SYMBOLS) ? "yes" : "no") << "\n";
}

void generate() {
    int length = 0;
    if (!readInt("\n  Length (8-64): ", 8, 64, length)) {
        return;
    }

    int flags = 0;
    if (askYesNo("  Include lowercase letters? (y/n): ")) {
        flags |= USE_LOWER;
    }
    if (askYesNo("  Include uppercase letters? (y/n): ")) {
        flags |= USE_UPPER;
    }
    if (askYesNo("  Include digits? (y/n): ")) {
        flags |= USE_DIGITS;
    }
    if (askYesNo("  Include symbols? (y/n): ")) {
        flags |= USE_SYMBOLS;
    }
    if (flags == 0) {
        cout << "  You have to choose at least one kind of character.\n";
        return;
    }

    random_device rng;
    string password = generatePassword(length, flags, rng);

    int used = 0;
    int score = scorePassword(password, used);

    cout << "\n  Password: " << password << "\n";
    cout << "  Strength: " << strengthLabel(score) << " (" << score << "/7)\n";
}

void check() {
    string password;
    if (!readText("\n  Password to check: ", password)) {
        return;
    }

    int flags = 0;
    int score = scorePassword(password, flags);

    cout << "\n  Length: " << password.size() << "\n";
    printClasses(flags);
    cout << "  Strength: " << strengthLabel(score) << " (" << score << "/7)\n";

    if (password.size() < 8) {
        cout << "  Tip: use at least 8 characters, and 12 or more is better.\n";
    }
    if (!(flags & USE_UPPER) || !(flags & USE_LOWER) || !(flags & USE_DIGITS)) {
        cout << "  Tip: mix upper case, lower case and digits.\n";
    }
    if (!(flags & USE_SYMBOLS)) {
        cout << "  Tip: adding a symbol makes it harder to guess.\n";
    }
}

int main() {
    cout << "Password Generator & Checker\n";
    cout << "============================\n";

    bool running = true;
    while (running) {
        cout << "\n1) Generate a password\n"
             << "2) Check a password\n"
             << "0) Exit\n";
        int choice = -1;
        if (!readInt("Choice: ", 0, 2, choice)) {
            break;
        }
        switch (choice) {
            case 1:
                generate();
                break;
            case 2:
                check();
                break;
            case 0:
                running = false;
                break;
            default:
                break;
        }
    }

    cout << "Bye.\n";
    return 0;
}
