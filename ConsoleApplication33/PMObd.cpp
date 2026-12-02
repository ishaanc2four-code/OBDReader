#include "PMObd.h" // Includes the matching header for this class.
#include <iostream>                 // Lets us print output with cout.
#include <cmath>                    // Lets us use fabs for absolute value checks.

PredictiveMaintenance::PredictiveMaintenance() { // Constructor for the PredictiveMaintenance class.
    RPMHistory = SignalHistory(8);              // Keeps the last 8 RPM values.
    EngLoadHistory = SignalHistory(8);          // Keeps the last 8 engine load values.
    IgnTimingHistory = SignalHistory(8);        // Keeps the last 8 ignition timing values.
    CoolTempHistory = SignalHistory(8);         // Keeps the last 8 coolant temperature values.
    ManiPressureHistory = SignalHistory(8);     // Keeps the last 8 manifold pressure values.
    ItkeTempHistory = SignalHistory(8);         // Keeps the last 8 intake air temperature values.
    AirTempHistory = SignalHistory(8);          // Keeps the last 8 ambient air temperature values.
    AirFlowHistory = SignalHistory(8);          // Keeps the last 8 airflow values.
    ThtlPositionHistory = SignalHistory(8);     // Keeps the last 8 throttle position values.
    FuelStatusHistory = SignalHistory(8);       // Keeps the last 8 fuel status values.
    FuelShortCorrectHistory = SignalHistory(8); // Keeps the last 8 short-term fuel trim values.
    FuelLongCorrectHistory = SignalHistory(8);  // Keeps the last 8 long-term fuel trim values.
    AirFuelRatioHistory = SignalHistory(8);     // Keeps the last 8 AFR values.
    FuelPressureHistory = SignalHistory(8);     // Keeps the last 8 fuel pressure values.
    FuelPressureDIHistory = SignalHistory(8);   // Keeps the last 8 direct injection pressure values.
    CtrlVoltageHistory = SignalHistory(8);      // Keeps the last 8 control voltage values.
    MisfiresHistory = SignalHistory(8);         // Keeps the last 8 misfire values.
    CylinderHistory = SignalHistory(8);         // Keeps the last 8 cylinder values.
}

void PredictiveMaintenance::ingestSample(PIDSample sample) { // Adds one decoded sample and runs the analysis.
    RPMHistory.addValue(sample.RPM);                         // Saves the new RPM value into RPM history.
    EngLoadHistory.addValue(sample.EngLoad);                // Saves the new engine load value.
    IgnTimingHistory.addValue(sample.IgnTiming);            // Saves the new ignition timing value.
    CoolTempHistory.addValue(sample.CoolTemp);              // Saves the new coolant temperature value.
    ManiPressureHistory.addValue(sample.ManiPressure);      // Saves the new manifold pressure value.
    ItkeTempHistory.addValue(sample.ItkeTemp);              // Saves the new intake air temperature value.
    AirTempHistory.addValue(sample.AirTemp);                // Saves the new ambient air temperature value.
    AirFlowHistory.addValue(sample.AirFlow);                // Saves the new mass air flow value.
    ThtlPositionHistory.addValue(sample.ThtlPosition);      // Saves the new throttle position value.
    FuelStatusHistory.addValue(sample.FuelStatus);          // Saves the new fuel status value.
    FuelShortCorrectHistory.addValue(sample.FuelShortCorrect); // Saves the new short-term fuel trim value.
    FuelLongCorrectHistory.addValue(sample.FuelLongCorrect);   // Saves the new long-term fuel trim value.
    AirFuelRatioHistory.addValue(sample.AirFuelRatio);      // Saves the new air-fuel ratio value.
    FuelPressureHistory.addValue(sample.FuelPressure);      // Saves the new regular fuel pressure value.
    FuelPressureDIHistory.addValue(sample.FuelPressureDI);  // Saves the new DI rail pressure value.
    CtrlVoltageHistory.addValue(sample.CtrlVoltage);        // Saves the new ECU supply voltage value.
    MisfiresHistory.addValue(sample.Misfires);              // Saves the new misfire value.
    CylinderHistory.addValue(sample.Cylinder);              // Saves the new cylinder value.

    checkCooling(sample);                                   // Runs the cooling checks using the new sample.
    checkElectrical(sample);                                // Runs the electrical checks.
    checkFuel(sample);                                      // Runs the fuel checks.
    checkAir(sample);                                       // Runs the air intake checks.
    checkCombustion(sample);                                // Runs the combustion checks.
    checkPowertrain(sample);                                // Runs the powertrain checks.
    checkMisfires(sample);                                  // Runs the misfire checks.
}

void PredictiveMaintenance::checkCooling(PIDSample sample) { // Looks for overheating and coolant trends.
    if (sample.CoolTemp > 110) {                              // Checks if coolant temperature is dangerously high.
        alerts.push_back(Alert(CRITICAL, "Cooling", "Overheating", // Creates a critical overheating alert.
            "Engine coolant temperature is above 110 C.", sample.timeSeconds)); // Gives the explanation and stores the alert time.
    }
    else if (sample.CoolTemp > 102) {                      // Checks if coolant temperature is high but not yet critical.
        alerts.push_back(Alert(WARNING, "Cooling", "High Coolant Temperature", // Creates a warning-level cooling alert.
            "Engine coolant temperature is elevated.", sample.timeSeconds)); // Gives the explanation and time.
    }

    if (CoolTempHistory.size() >= 5 && CoolTempHistory.getSlope() > 1.0 && CoolTempHistory.isIncreasing()) { // Checks for a steady upward coolant trend over enough samples.
        alerts.push_back(Alert(WARNING, "Cooling", "Cooling Degradation Trend", // Creates a warning for a rising coolant pattern.
            "Coolant temperature is steadily rising over time.", sample.timeSeconds)); // Explains that the heat trend is getting worse.
    }
}

void PredictiveMaintenance::checkElectrical(PIDSample sample) { // Looks for ECU voltage and charging-related issues.
    if (sample.RPM > 400 && sample.CtrlVoltage < 12.3) {        // If engine is running and voltage is very low, it is serious.
        alerts.push_back(Alert(CRITICAL, "Electrical", "Low ECU Voltage", // Creates a critical electrical alert.
            "Control voltage is too low while the engine is running.", sample.timeSeconds)); // Explains the low-voltage issue.
    }
    else if (sample.RPM > 400 && sample.CtrlVoltage < 12.8) { // If engine is running and voltage is somewhat low, create a warning.
        alerts.push_back(Alert(WARNING, "Electrical", "Low Control Voltage", // Creates a warning electrical alert.
            "Control voltage is lower than expected.", sample.timeSeconds)); // Explains the lower-than-normal voltage.
    }

    if (CtrlVoltageHistory.size() >= 5 && CtrlVoltageHistory.getSlope() < -0.05) { // Checks whether voltage is gradually falling over time.
        alerts.push_back(Alert(WARNING, "Electrical", "Voltage Drop Trend", // Creates a warning for a falling voltage trend.
            "ECU supply voltage is slowly dropping over time.", sample.timeSeconds)); // Explains that voltage is trending downward.
    }
}

void PredictiveMaintenance::checkFuel(PIDSample sample) { // Looks for fuel pressure and fuel trim problems.
    double totalTrim = sample.FuelShortCorrect + sample.FuelLongCorrect; // Combines short-term and long-term trims into one total correction value.

    if (sample.FuelStatus == 1 || sample.FuelStatus == 2) { // Only uses trim logic when fuel system status is in an allowed mode.
        if (totalTrim > 18 && sample.FuelPressure > 0 && sample.FuelPressure < 40) { // Checks for a strong lean correction with low fuel pressure.
            alerts.push_back(Alert(CRITICAL, "Fuel", "Lean with Low Fuel Pressure", // Creates a critical fuel alert.
                "Fuel trims are high and return-style fuel pressure is low.", sample.timeSeconds)); // Explains the likely fuel delivery problem.
        }
        else if (totalTrim > 18) { // If trims are high but fuel pressure is not low, still flag a lean condition.
            alerts.push_back(Alert(WARNING, "Fuel", "Lean Condition", // Creates a lean-condition warning.
                "Fuel trims suggest a lean condition.", sample.timeSeconds)); // Explains the lean fuel behavior.
        }

        if (totalTrim < -18) { // Checks for strongly negative trims, which suggests a rich condition.
            alerts.push_back(Alert(WARNING, "Fuel", "Rich Condition", // Creates a rich-condition warning.
                "Fuel trims suggest a rich condition.", sample.timeSeconds)); // Explains the rich fuel behavior.
        }
    }

    if (FuelLongCorrectHistory.size() >= 5 && FuelLongCorrectHistory.getSlope() > 0.8) { // Checks whether long-term fuel trim keeps rising over time.
        alerts.push_back(Alert(WARNING, "Fuel", "Fuel Trim Drift", // Creates a warning for a worsening trim trend.
            "Long-term fuel trim is increasing over time.", sample.timeSeconds)); // Explains that the ECU is correcting more and more.
    }

    if (sample.FuelPressureDI > 0 && sample.EngLoad > 50 && sample.FuelPressureDI < 500) { // Checks for low DI rail pressure when the engine is under significant load.
        alerts.push_back(Alert(WARNING, "Fuel", "Low DI Rail Pressure Under Load", // Creates a DI rail pressure warning.
            "Direct injection rail pressure looks low under load.", sample.timeSeconds)); // Explains the direct-injection pressure issue.
    }
}

void PredictiveMaintenance::checkAir(PIDSample sample) { // Looks for air intake, vacuum, and airflow problems.
    if (sample.RPM > 2500 && sample.AirFlow < 8.0) {     // Checks whether airflow is too low for a fairly high RPM.
        alerts.push_back(Alert(WARNING, "Air Intake", "Low Airflow for RPM", // Creates an airflow warning.
            "Mass air flow is low compared to engine speed.", sample.timeSeconds)); // Explains that airflow and RPM do not match well.
    }

    if ((sample.FuelShortCorrect + sample.FuelLongCorrect) > 15 && sample.ManiPressure > 45) { // Checks for high fuel correction plus high manifold pressure, which can suggest extra air entering the engine.
        alerts.push_back(Alert(WARNING, "Air Intake", "Possible Vacuum Leak", // Creates a vacuum leak warning.
            "High fuel trim and high manifold pressure suggest unmetered air.", sample.timeSeconds)); // Explains why unmetered air is suspected.
    }

    if (sample.ItkeTemp > 55) { // Checks whether intake air temperature is unusually high.
        alerts.push_back(Alert(WARNING, "Air Intake", "High Intake Air Temperature", // Creates an intake temperature warning.
            "Intake air temperature is elevated.", sample.timeSeconds)); // Explains the high intake air temperature issue.
    }

    if (sample.ItkeTemp - sample.AirTemp > 20) { // Compares intake air temperature to ambient temperature to see if intake air is much hotter than normal.
        alerts.push_back(Alert(INFO, "Air Intake", "Hot Intake Air Compared to Ambient", // Creates an informational alert about intake heat.
            "Intake air is much hotter than ambient air.", sample.timeSeconds)); // Explains the heat difference.
    }

    if (AirFlowHistory.size() >= 5 && RPMHistory.size() >= 5) { // Makes sure there are enough samples to compare airflow and RPM trends.
        if (AirFlowHistory.getSlope() < -0.5 && fabs(RPMHistory.getSlope()) < 100) { // Checks whether airflow is dropping while RPM stays fairly steady.
            alerts.push_back(Alert(WARNING, "Air Intake", "Airflow Degradation Trend", // Creates a warning for worsening airflow over time.
                "Airflow is dropping without a matching RPM drop.", sample.timeSeconds)); // Explains why this suggests degradation or restriction.
        }
    }
}

void PredictiveMaintenance::checkCombustion(PIDSample sample) { // Looks for ignition timing and air-fuel combustion issues.
    if (sample.EngLoad > 55 && sample.IgnTiming < 5) {          // Checks whether timing is very low while the engine is under strong load.
        alerts.push_back(Alert(WARNING, "Combustion", "Timing Retard Under Load", // Creates a warning for timing retard.
            "Spark advance is unusually low under load.", sample.timeSeconds)); // Explains the timing issue.
    }

    if (IgnTimingHistory.size() >= 5 && IgnTimingHistory.getSlope() < -1.0) { // Checks if ignition timing is trending downward over multiple samples.
        alerts.push_back(Alert(WARNING, "Combustion", "Timing Degradation Trend", // Creates a warning for worsening timing behavior.
            "Spark timing is trending downward over time.", sample.timeSeconds)); // Explains the timing trend.
    }

    if (sample.AirFuelRatio > 1.08) { // Checks if commanded AFR/equivalence ratio suggests a lean state.
        alerts.push_back(Alert(WARNING, "Combustion", "Lean Air-Fuel Ratio", // Creates a lean combustion warning.
            "Commanded equivalence ratio suggests a lean condition.", sample.timeSeconds)); // Explains the lean AFR issue.
    }
    else if (sample.AirFuelRatio < 0.92 && sample.AirFuelRatio > 0) { // Checks if AFR suggests a rich state while avoiding invalid zero values.
        alerts.push_back(Alert(WARNING, "Combustion", "Rich Air-Fuel Ratio", // Creates a rich combustion warning.
            "Commanded equivalence ratio suggests a rich condition.", sample.timeSeconds)); // Explains the rich AFR issue.
    }
}

void PredictiveMaintenance::checkPowertrain(PIDSample sample) { // Looks at driver demand compared to engine response.
    if (sample.RPM > 2800 && sample.EngLoad > 45 && sample.ThtlPosition > 45 && sample.AirFlow < 10) { // Checks for high demand and load but weak airflow response.
        alerts.push_back(Alert(WARNING, "Powertrain", "Weak Response to Driver Demand", // Creates a powertrain response warning.
            "Throttle and load are high but airflow response is weak.", sample.timeSeconds)); // Explains the mismatch between demand and response.
    }

    if (ThtlPositionHistory.size() >= 5 && RPMHistory.size() >= 5) { // Makes sure there are enough samples to compare throttle and RPM trends.
        if (ThtlPositionHistory.getSlope() > 3.0 && RPMHistory.getSlope() < 20.0) { // Checks whether throttle demand is rising while RPM is barely increasing.
            alerts.push_back(Alert(WARNING, "Powertrain", "Slow Engine Response Trend", // Creates a warning for slow response over time.
                "Throttle demand is rising but RPM is not following well.", sample.timeSeconds)); // Explains the weak response trend.
        }
    }
}

void PredictiveMaintenance::checkMisfires(PIDSample sample) { // Looks for misfire-related problems.
    if (sample.Misfires > 0) {                                // If any misfire count/value is above zero, flag it.
        alerts.push_back(Alert(WARNING, "Misfire", "Misfire Detected", // Creates a warning for detected misfires.
            "Mode-06 misfire count is above zero.", sample.timeSeconds)); // Explains that a misfire was detected.
    }

    if (MisfiresHistory.size() >= 5 && MisfiresHistory.getSlope() > 0.2) { // Checks whether misfires are increasing over time.
        alerts.push_back(Alert(WARNING, "Misfire", "Misfire Trend Increasing", // Creates a warning for a growing misfire trend.
            "Misfire count is increasing over time.", sample.timeSeconds)); // Explains the worsening misfire pattern.
    }

    if (sample.Cylinder > 0 && sample.Misfires > 0) { // If cylinder info exists and misfires are present, provide extra context.
        alerts.push_back(Alert(INFO, "Misfire", "Cylinder Context Available", // Creates an informational alert about cylinder-specific context.
            "Misfire data points to a cylinder-specific issue.", sample.timeSeconds)); // Explains that the problem may be linked to a particular cylinder.
    }
}

void PredictiveMaintenance::printAlerts() { // Prints every stored alert.
    if (alerts.size() == 0) {               // If there are no alerts, print a simple message instead.
        cout << "No predictive maintenance trends detected." << endl; // Tells the user that nothing concerning was found.
        return;                             // Stops the function early because there is nothing else to print.
    }

    for (int i = 0; i < (int)alerts.size(); i++) { // Loops through every alert in the list.
        cout << "[" << severityToString(alerts[i].severity) << "] " // Prints the alert severity as text.
            << "t=" << alerts[i].timeSeconds << "s | "            // Prints the time when the alert happened.
            << alerts[i].category << " | "                         // Prints the alert category.
            << alerts[i].title << endl;                             // Prints the alert title and ends the line.
        cout << "  -> " << alerts[i].message << endl;              // Prints the longer alert explanation on the next line.
    }
}

vector<Alert> PredictiveMaintenance::getAlerts() { // Returns the full alert list.
    return alerts;                                 // Sends the stored vector of alerts back to the caller.
}
