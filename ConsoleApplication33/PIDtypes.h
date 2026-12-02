#ifndef PIDTYPES_H                  // Start of the include guard so this header is only included once.
#define PIDTYPES_H                  // Defines the guard symbol for this header file.

#include <string>                   // Lets us use the string data type.
using namespace std;               // Allows us to write string instead of std::string.

enum Severity {                    // Creates a simple list of severity levels for alerts.
    INFO,                          // Lowest level: just informational.
    WARNING,                       // Middle level: something may be wrong.
    CRITICAL                       // Highest level: serious issue detected.
};

inline string severityToString(Severity s) {   // Converts a Severity value into readable text.
    if (s == INFO) return "INFO";             // If severity is INFO, return the text "INFO".
    if (s == WARNING) return "WARNING";       // If severity is WARNING, return the text "WARNING".
    return "CRITICAL";                        // If it is not INFO or WARNING, return "CRITICAL".
}

class PIDSample {                 // Class that stores one full decoded OBD sample.
public:                           // Everything below can be accessed from other files/classes.
    double timeSeconds;           // Stores the sample time in seconds.

    double RPM;                   // Engine speed.
    double EngLoad;               // Calculated engine load.
    double IgnTiming;             // Spark advance / ignition timing.
    double CoolTemp;              // Engine coolant temperature.
    double ManiPressure;          // Intake manifold absolute pressure.
    double ItkeTemp;              // Intake air temperature.
    double AirTemp;               // Ambient air temperature.
    double AirFlow;               // Mass air flow.
    double ThtlPosition;          // Throttle position.
    double FuelStatus;            // Fuel system status, usually open loop / closed loop as a number.
    double FuelShortCorrect;      // Short-term fuel trim.
    double FuelLongCorrect;       // Long-term fuel trim.
    double AirFuelRatio;          // Commanded equivalence ratio / air-fuel ratio value.
    double FuelPressure;          // Return-style fuel pressure.
    double FuelPressureDI;        // Direct injection fuel rail pressure.
    double CtrlVoltage;           // ECU supply voltage.
    double Misfires;              // Misfire count or misfire indicator.
    double Cylinder;              // Cylinder number linked to misfire or diagnostic context.

    PIDSample();                  // Default constructor for creating an empty sample.
    PIDSample(double t, double rpm, double load, double ign, double cool,
        double mani, double itke, double airTemp, double airFlow,
        double thtl, double fuelStatus, double fuelShort, double fuelLong,
        double afr, double fuelPress, double fuelPressDI,
        double ctrlVolt, double misfires, double cylinder); // Constructor that fills all values at once.
};

class Alert {                     // Class that stores one predictive maintenance alert.
public:                           // Makes the fields and constructor public.
    Severity severity;            // Stores how serious the alert is.
    string category;              // Stores the system category, like Fuel or Cooling.
    string title;                 // Stores the short alert name.
    string message;               // Stores the longer explanation.
    double timeSeconds;           // Stores the time when the alert happened.

    Alert(Severity sev, string cat, string t, string msg, double time); // Constructor that fills the alert fields.
};

#endif                            // End of the include guard.
