#include "Severity.h"

// Determines severity based on the prefix and range of the OBD2 code
string SeverityChecker::getLevel(const string& code) {
    // If the code is empty we cant determine severity
    if (code.empty()) return "UNKNOWN";

    // Grab the first character to determine the code family (P, B, C, U)
    char prefix = code[0];

    // Grab the first two characters to determine the range (P0, P1 etc)
    string range = code.substr(0, 2);

    // P codes are powertrain related
    if (prefix == 'P') {
        // P0 codes are standardized powertrain - highest severity
        if (range == "P0") return "HIGH SEVERITY";
        // P1 codes are manufacturer specific powertrain - medium severity
        if (range == "P1") return "MEDIUM SEVERITY";
    }
    // B codes are body related - lowest severity (comfort/convenience systems)
    if (prefix == 'B') return "LOW SEVERITY";
    // C codes are chassis related - highest severity (braking/stability)
    if (prefix == 'C') return "HIGH SEVERITY";
    // U codes are network/communication related - medium severity
    if (prefix == 'U') return "MEDIUM SEVERITY";

    // If the code doesnt match any known prefix
    return "SEVERITY UNKNOWN";
