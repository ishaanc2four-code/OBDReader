#pragma once

#include <string>

using namespace std;

// Class responsible for determining the severity level of an OBD2 code
class SeverityChecker {
public:
    // Takes a code and returns its severity level as a string
    string getLevel(const string& code);
};
