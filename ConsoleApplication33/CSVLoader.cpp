#include "CSVLoader.h"
#include <fstream>
#include <sstream>

// Loads the OBD2 database CSV into the map passed in by reference
bool CSVLoader::load(const string& filename, map<string, string>& obd2) {
    // Open the CSV database file
    ifstream file("C:\\Users\\toopen\\Downloads\\obd2_codes.csv");
    if (!file.is_open())
        return false;

    string line;
    // Skip the first line since its just the header (code,description)
    getline(file, line);

    // Read every remaining line in the file
    while (getline(file, line)) {
        stringstream ss(line);
        string code, description;

        // Split the line at the comma - left side is the code
        getline(ss, code, ',');
        // Right side is the description
        getline(ss, description);

        // Some descriptions are wrapped in quotes if they contain commas
        // Strip those surrounding quotes if present
        if (!description.empty() && description.front() == '"')
            description = description.substr(1, description.size() - 2);

        // Insert the code/description pair into the map
        obd2[code] = description;
    }
    return true;
}
