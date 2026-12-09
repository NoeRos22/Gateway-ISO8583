// Unit tests for RB-01 (card expiration validation).
// Fixed receipt years, so results do not depend on the run date. Synthetic data only.
// rb01_check returns "" (continue), "30" (format error) or "54" (expired card).
#include <iostream>
#include <string>

#include "iso8583_parser.hpp"
#include "session.hpp"

using payment_gateway::ParsedMessage;
using payment_gateway::rb01_check;

struct Case {
    const char* name;
    const char* mti;
    const char* de13;  // "" = field absent
    const char* de14;  // "" = field absent
    int year;          // UTC year at receipt
    const char* expected;
};

int main() {
    const Case cases[] = {
        // Valid and expired cards, month boundaries
        {"Same month as expiration is valid",   "0200", "0315", "2703", 2027, ""},
        {"Month after expiration is expired",   "0200", "0401", "2703", 2027, "54"},
        {"December into January is expired",    "0200", "0110", "2612", 2027, "54"},
        // Invalid dates
        {"DE13 31 April is invalid",            "0200", "0431", "2812", 2027, "30"},
        {"DE13 29 Feb in non-leap year",        "0200", "0229", "2812", 2027, "30"},
        {"DE13 29 Feb in leap year is valid",   "0200", "0229", "2812", 2028, ""},
        {"DE14 month 13 is invalid",            "0200", "0315", "2713", 2027, "30"},
        // Missing DE13 / request without DE14
        {"Missing DE13",                        "0200", "",     "2812", 2027, "30"},
        {"Request without DE14 is not checked", "0200", "0315", "",     2027, ""},
        // Another applicable request type
        {"0100 authorization, expired",         "0100", "0401", "2703", 2027, "54"},
        // Exempt messages (expired card, still not checked)
        {"0420 reversal is exempt",             "0420", "0401", "2703", 2027, ""},
        {"0220 advice is exempt",               "0220", "0401", "2703", 2027, ""},
        {"0210 response is not checked",        "0210", "0401", "2703", 2027, ""},
    };

    int failures = 0;
    for (const Case& c : cases) {
        ParsedMessage m{};
        m.mti = c.mti;
        if (*c.de13) { m.present[13] = true; m.fields[13] = c.de13; }
        if (*c.de14) { m.present[14] = true; m.fields[14] = c.de14; }

        const std::string actual = rb01_check(m, c.year);
        const bool ok = actual == c.expected;
        if (!ok) ++failures;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << c.name
                  << " | expected: \"" << c.expected << "\" | actual: \"" << actual << "\"\n";
    }

    const int total = static_cast<int>(sizeof(cases) / sizeof(cases[0]));
    std::cout << (total - failures) << "/" << total << " checks passed\n";
    return failures == 0 ? 0 : 1;
}