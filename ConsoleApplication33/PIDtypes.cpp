#include "PIDTypes.h"            // Includes the matching header so these class functions can be defined.

PIDSample::PIDSample() {          // Default constructor for PIDSample.
    timeSeconds = 0;              // Starts time at 0.
    RPM = 0;                      // Starts RPM at 0.
    EngLoad = 0;                  // Starts engine load at 0.
    IgnTiming = 0;                // Starts ignition timing at 0.
    CoolTemp = 0;                 // Starts coolant temperature at 0.
    ManiPressure = 0;             // Starts manifold pressure at 0.
    ItkeTemp = 0;                 // Starts intake air temperature at 0.
    AirTemp = 0;                  // Starts ambient air temperature at 0.
    AirFlow = 0;                  // Starts mass air flow at 0.
    ThtlPosition = 0;             // Starts throttle position at 0.
    FuelStatus = 0;               // Starts fuel status at 0.
    FuelShortCorrect = 0;         // Starts short-term fuel trim at 0.
    FuelLongCorrect = 0;          // Starts long-term fuel trim at 0.
    AirFuelRatio = 0;             // Starts air-fuel ratio at 0.
    FuelPressure = 0;             // Starts fuel pressure at 0.
    FuelPressureDI = 0;           // Starts DI fuel pressure at 0.
    CtrlVoltage = 0;              // Starts control voltage at 0.
    Misfires = 0;                 // Starts misfire value at 0.
    Cylinder = 0;                 // Starts cylinder number at 0.
}

PIDSample::PIDSample(double t, double rpm, double load, double ign, double cool,
    double mani, double itke, double airTemp, double airFlow,
    double thtl, double fuelStatus, double fuelShort, double fuelLong,
    double afr, double fuelPress, double fuelPressDI,
    double ctrlVolt, double misfires, double cylinder) {   // Full constructor for filling all fields at once.
    timeSeconds = t;              // Saves the time value into the object.
    RPM = rpm;                    // Saves the RPM value.
    EngLoad = load;               // Saves the engine load value.
    IgnTiming = ign;              // Saves the ignition timing value.
    CoolTemp = cool;              // Saves the coolant temperature value.
    ManiPressure = mani;          // Saves the manifold pressure value.
    ItkeTemp = itke;              // Saves the intake air temperature value.
    AirTemp = airTemp;            // Saves the ambient air temperature value.
    AirFlow = airFlow;            // Saves the mass air flow value.
    ThtlPosition = thtl;          // Saves the throttle position value.
    FuelStatus = fuelStatus;      // Saves the fuel system status value.
    FuelShortCorrect = fuelShort; // Saves the short-term fuel trim value.
    FuelLongCorrect = fuelLong;   // Saves the long-term fuel trim value.
    AirFuelRatio = afr;           // Saves the air-fuel ratio value.
    FuelPressure = fuelPress;     // Saves the regular fuel pressure value.
    FuelPressureDI = fuelPressDI; // Saves the direct injection rail pressure value.
    CtrlVoltage = ctrlVolt;       // Saves the ECU/control voltage value.
    Misfires = misfires;          // Saves the misfire value.
    Cylinder = cylinder;          // Saves the cylinder number or cylinder context.
}

Alert::Alert(Severity sev, string cat, string t, string msg, double time) { // Constructor for Alert objects.
    severity = sev;               // Saves the severity level.
    category = cat;               // Saves the alert category.
    title = t;                    // Saves the alert title.
    message = msg;                // Saves the alert message.
    timeSeconds = time;           // Saves the time when the alert happened.
}
