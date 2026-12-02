#pragma once

#include <map>
#include <string>

using namespace std;

// Class responsible for loading and parsing the OBD2 CSV database file
class CSVLoader {
public:
    // Reads the CSV file and populates the map with code/description pairs
    // Returns true if the file was opened successfully, false if not
    bool load(const string& filename, map<string, string>& obd2);
};
