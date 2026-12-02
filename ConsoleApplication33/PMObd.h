#ifndef PREDICTIVEMAINTENANCE_H     // Start include guard for this header.
#define PREDICTIVEMAINTENANCE_H     // Defines the include guard symbol.

#include <vector>                   // Lets us use vector for storing alerts.
#include "PIDTypes.h"              // Includes PIDSample, Alert, Severity, and helper function declarations.
#include "SignalHistory.h"         // Includes the SignalHistory class.
using namespace std;                // Allows shorter names like vector instead of std::vector.

class PredictiveMaintenance {       // Main class that manages histories and checks for maintenance trends.
private:                            // These members can only be accessed inside the class.
    SignalHistory RPMHistory;       // Stores recent RPM values.
    SignalHistory EngLoadHistory;   // Stores recent engine load values.
    SignalHistory IgnTimingHistory; // Stores recent ignition timing values.
    SignalHistory CoolTempHistory;  // Stores recent coolant temperature values.
    SignalHistory ManiPressureHistory; // Stores recent manifold pressure values.
    SignalHistory ItkeTempHistory;  // Stores recent intake air temperature values.
    SignalHistory AirTempHistory;   // Stores recent ambient air temperature values.
    SignalHistory AirFlowHistory;   // Stores recent air flow values.
    SignalHistory ThtlPositionHistory; // Stores recent throttle position values.
    SignalHistory FuelStatusHistory; // Stores recent fuel status values.
    SignalHistory FuelShortCorrectHistory; // Stores recent short-term fuel trim values.
    SignalHistory FuelLongCorrectHistory;  // Stores recent long-term fuel trim values.
    SignalHistory AirFuelRatioHistory; // Stores recent air-fuel ratio values.
    SignalHistory FuelPressureHistory; // Stores recent regular fuel pressure values.
    SignalHistory FuelPressureDIHistory; // Stores recent DI rail pressure values.
    SignalHistory CtrlVoltageHistory; // Stores recent ECU supply voltage values.
    SignalHistory MisfiresHistory;  // Stores recent misfire values.
    SignalHistory CylinderHistory;  // Stores recent cylinder context values.

    vector<Alert> alerts;           // Stores all alerts generated so far.

    void checkCooling(PIDSample sample);     // Checks for coolant-related problems.
    void checkElectrical(PIDSample sample);  // Checks for voltage/electrical problems.
    void checkFuel(PIDSample sample);        // Checks for fuel-related problems.
    void checkAir(PIDSample sample);         // Checks for air intake and airflow problems.
    void checkCombustion(PIDSample sample);  // Checks ignition timing and air-fuel behavior.
    void checkPowertrain(PIDSample sample);  // Checks driver demand vs engine response.
    void checkMisfires(PIDSample sample);    // Checks misfire-related issues.

public:                             // These can be used by other parts of the project.
    PredictiveMaintenance();        // Constructor for setting up all signal histories.
    void ingestSample(PIDSample sample); // Adds a decoded sample and runs all analysis checks.
    void printAlerts();             // Prints all stored alerts to the screen.
    vector<Alert> getAlerts();      // Returns the full alert list.
};

#endif                             // End include guard.
