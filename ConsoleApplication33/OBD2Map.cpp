#include "OBD2Map.h"
#include <iostream>
#include <fstream>
#include <sstream>

// Delegates the file loading to CSVLoader, passing the obd2 map by reference
// to be populated. Returns true if successful, false if file couldnt open
bool OBD2Map::loadFromFile(const string& filename) {
    return loader.load(filename, obd2);
}

// Looks up a code in the map, prepends the severity level and returns
// the full result as a string. Returns "Code not found." if not in map
string OBD2Map::lookup(const string& code) {
    if (obd2.count(code)) {
        // Get the severity level from the SeverityChecker class
        string level = severity.getLevel(code);
        // Return the severity and description formatted together
        return "[" + level + "] " + obd2.at(code);
    }
    return "Code not found.";
}

// Reads the car codes file line by line, parses the status and code,
// then looks each code up in the loaded map and prints the result
void OBD2Map::compareFromFile(const string& filename) {
    // Open the file containing codes read from the car
    ifstream codeFile("C:\\Users\\toopen\\Downloads\\codesFromCar.csv");
    if (!codeFile.is_open()) {
        cout << "Error: could not open " << filename << endl;
        return;
    }

    string line;
    // Skip the first line since its just the header (status,dtc)
    getline(codeFile, line);

    // Read every remaining line in the file
    while (getline(codeFile, line)) {
        // Strip any trailing whitespace or carriage returns
        line.erase(line.find_last_not_of(" \t\r\n") + 1);
        if (line.empty()) continue;

        stringstream ss(line);
        string status, code;

        // Split the line at the comma - left side is PENDING or STORED
        getline(ss, status, ',');
        // Right side is the OBD2 code
        getline(ss, code);

        // Strip any trailing whitespace from the code
        code.erase(code.find_last_not_of(" \t\r\n") + 1);

        // Convert the code to uppercase so lookups always match
        for (char& c : code)
            c = toupper(c);

        if (code.empty()) continue;

        // Rename STORED to CONFIRMED for clearer output
        if (status == "STORED") status = "CONFIRMED";

        // Print the status, code, severity and description
        cout << "[" << status << "] " << code << ": " << lookup(code) << endl;
    }
}
