#include "SignalHistory.h"        // Includes the class declaration for SignalHistory.
#include <cmath>                   // Lets us use sqrt for standard deviation.

SignalHistory::SignalHistory(int size) { // Constructor for SignalHistory.
    maxSize = size;                // Stores the maximum number of signal values to keep.
}

void SignalHistory::addValue(double value) { // Adds a new value into the history.
    values.push_back(value);       // Places the new value at the end of the vector.
    if ((int)values.size() > maxSize) { // Checks whether the history got too large.
        values.erase(values.begin());   // Removes the oldest value if the history is too long.
    }
}

int SignalHistory::size() {        // Returns how many values are stored.
    return (int)values.size();     // Converts vector size to int and returns it.
}

double SignalHistory::getMean() {  // Calculates the average of the stored values.
    if (values.size() == 0) return 0; // If there are no values, return 0 to avoid errors.

    double sum = 0;                // Creates a variable to hold the total.
    for (int i = 0; i < (int)values.size(); i++) { // Loops through every stored value.
        sum += values[i];          // Adds each value into the total.
    }
    return sum / values.size();    // Divides the total by the number of values to get the average.
}

double SignalHistory::getStdDev() { // Calculates standard deviation to show how spread out values are.
    if (values.size() < 2) return 0; // If there are fewer than 2 values, std dev is not useful, so return 0.

    double mean = getMean();       // Gets the average value first.
    double sum = 0;                // Stores the total squared difference from the mean.

    for (int i = 0; i < (int)values.size(); i++) { // Loops through each stored value.
        double diff = values[i] - mean; // Finds how far this value is from the mean.
        sum += diff * diff;        // Adds the squared difference into the running total.
    }

    return sqrt(sum / values.size()); // Divides by the number of values and square-roots it to get std dev.
}

double SignalHistory::getSlope() { // Estimates the trend from the first value to the last value.
    if (values.size() < 2) return 0; // If there are not at least 2 values, there is no trend to measure.
    return (values[values.size() - 1] - values[0]) / (values.size() - 1); // Finds average change per sample across the whole saved window.
}

bool SignalHistory::isIncreasing() { // Checks whether the values keep increasing.
    if (values.size() < 3) return false; // Needs at least 3 points to call it a real increasing trend.

    for (int i = 1; i < (int)values.size(); i++) { // Starts at the second value and compares each point to the one before it.
        if (values[i] < values[i - 1]) { // If any value is smaller than the previous one, the trend is not increasing.
            return false;                 // Stops and returns false immediately.
        }
    }
    return true;                  // If the loop finishes, every value went up or stayed equal, so return true.
}
