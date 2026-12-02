#pragma once

#include <fstream>
#include <map>
#include <string>
#include "Severity.h"
#include "CSVLoader.h"

using namespace std;

// Main class that combines loading, lookup and comparison functionality
class OBD2Map {
private:
    // The map that holds all code/description pairs loaded from the CSV
    map<string, string> obd2;
    // SeverityChecker instance used to determine severity of a code
    SeverityChecker severity;
    // CSVLoader instance used to load the database CSV into the map
    CSVLoader loader;

public:
    // Delegates file loading to CSVLoader and populates the obd2 map
    bool loadFromFile(const string& filename);
    // Looks up a code in the map and returns its severity and description
    string lookup(const string& code);
    // Reads a file of codes from the car and compares them to the loaded map
    void compareFromFile(const string& filename);
};
