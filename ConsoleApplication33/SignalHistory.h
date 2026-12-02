#ifndef SIGNALHISTORY_H            // Start include guard for this header.
#define SIGNALHISTORY_H            // Defines the include guard symbol.

#include <vector>                  // Lets us use vector to store recent signal values.
using namespace std;               // Allows us to write vector instead of std::vector.

class SignalHistory {              // Class used to store and analyze recent values of one signal.
private:                           // These variables/functions can only be used inside the class.
    vector<double> values;         // Stores the recent values of one signal.
    int maxSize;                   // Stores the maximum number of values to keep.

public:                            // These can be used from other classes/files.
    SignalHistory(int size = 8);   // Constructor that sets how many values to store.
    void addValue(double value);   // Adds a new signal value.
    int size();                    // Returns how many values are currently stored.
    double getMean();              // Returns the average of the stored values.
    double getStdDev();            // Returns the standard deviation of the stored values.
    double getSlope();             // Returns how much the signal changed across the stored window.
    bool isIncreasing();           // Returns true if the stored values keep going upward.
};
