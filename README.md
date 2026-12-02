OBD Reader: OBD-II Diagnostic & Predictive Maintenance Tool

A C++ program that reads live performance data (PIDs) from a car over OBD-II, keeps a history of the readings, decodes engine fault codes (DTCs), and flags developing problems with its own predictive maintenance rules.

Built as a C++ group final project at McMaster University (2026) by Ishaan Patel, Gabe Tingzon, Prasean Siva and Noah Toope.

Demo video: https://youtu.be/LAIBTIOtK4s

Features
Live PID reading: reads 17 vehicle PIDs directly from the car.
Data logging and history: every sample is logged with a timestamp, and the program keeps a history of recent readings so it can detect trends, not just single bad values.
DTC decoding: reads engine fault codes using a file that defines the codes, so any DTC for a given make and model can be supported. Each DTC is tested with its own file.
Predictive maintenance: 25 alert types across 7 systems at three severity levels (critical, warning, info), combining fixed-threshold checks with trend detection.
Tested on: Infiniti and Ford vehicles.
PIDs tracked
Field	What it is
RPM	Engine speed
EngLoad	Engine load
IgnTiming	Ignition timing advance
CoolTemp	Coolant temperature
ManiPressure	Intake manifold pressure
ItkeTemp	Intake air temperature
AirTemp	Ambient air temperature
AirFlow	Mass air flow
ThtlPosition	Throttle position
FuelStatus	Fuel system status
FuelShortCorrect	Short-term fuel trim
FuelLongCorrect	Long-term fuel trim
AirFuelRatio	Commanded air-fuel (equivalence) ratio
FuelPressure	Fuel pressure
FuelPressureDI	Direct-injection fuel rail pressure
CtrlVoltage	Control module (ECU) voltage
Misfires	Misfire count (Mode 06)

Each sample is also logged with timeSeconds (timestamp) and Cylinder (used to give misfire context).

How the predictive maintenance works

The predictive maintenance module has seven groups of rules, one per system: cooling, electrical, fuel, air intake, combustion, powertrain and misfires. Every rule that triggers adds an alert with a severity, a system, a name, a plain-language explanation and the time it happened.

Two kinds of rules are used:

Threshold rules look at the current sample, for example coolant temperature above 110 °C raises a critical overheating alert.
Trend rules look at the slope of the recent history of a reading and need at least 5 samples, for example coolant temperature rising steadily over time raises a cooling degradation warning. 7 of the 25 alerts are trend-based.

The module can print every stored alert, or "No predictive maintenance trends detected." if there were none.

Alert rules

The lean and rich fuel alerts use the total trim (short-term plus long-term) and only apply when the fuel system status is in an allowed mode.

System	Alert	Severity	Triggers when
Cooling	Overheating	Critical	Coolant temperature above 110 °C
Cooling	High Coolant Temperature	Warning	Coolant temperature above 102 °C
Cooling	Cooling Degradation Trend	Warning	Coolant temperature steadily rising (slope above 1.0 over 5+ samples)
Electrical	Low ECU Voltage	Critical	Engine running (RPM above 400) and control voltage below 12.3 V
Electrical	Low Control Voltage	Warning	Engine running (RPM above 400) and control voltage below 12.8 V
Electrical	Voltage Drop Trend	Warning	Control voltage slowly falling (slope below -0.05 over 5+ samples)
Fuel	Lean with Low Fuel Pressure	Critical	Total fuel trim above 18 and fuel pressure between 0 and 40
Fuel	Lean Condition	Warning	Total fuel trim above 18
Fuel	Rich Condition	Warning	Total fuel trim below -18
Fuel	Fuel Trim Drift	Warning	Long-term fuel trim rising (slope above 0.8 over 5+ samples)
Fuel	Low DI Rail Pressure Under Load	Warning	Direct-injection rail pressure below 500 while engine load is above 50
Air Intake	Low Airflow for RPM	Warning	RPM above 2500 and airflow below 8.0
Air Intake	Possible Vacuum Leak	Warning	Total fuel trim above 15 and manifold pressure above 45
Air Intake	High Intake Air Temperature	Warning	Intake air temperature above 55
Air Intake	Hot Intake Air Compared to Ambient	Info	Intake air more than 20 above ambient
Air Intake	Airflow Degradation Trend	Warning	Airflow falling (slope below -0.5) while RPM stays steady (slope under 100), over 5+ samples
Combustion	Timing Retard Under Load	Warning	Engine load above 55 and ignition timing below 5
Combustion	Timing Degradation Trend	Warning	Ignition timing trending down (slope below -1.0 over 5+ samples)
Combustion	Lean Air-Fuel Ratio	Warning	Commanded equivalence ratio above 1.08
Combustion	Rich Air-Fuel Ratio	Warning	Commanded equivalence ratio between 0 and 0.92
Powertrain	Weak Response to Driver Demand	Warning	RPM above 2800, load above 45 and throttle above 45, but airflow below 10
Powertrain	Slow Engine Response Trend	Warning	Throttle demand rising (slope above 3.0) while RPM barely increases (slope below 20), over 5+ samples
Misfire	Misfire Detected	Warning	Misfire count above zero
Misfire	Misfire Trend Increasing	Warning	Misfire count rising (slope above 0.2 over 5+ samples)
Misfire	Cylinder Context Available	Info	Cylinder information is present and misfires are above zero

The thresholds are fixed values in the code, so they are general-purpose rather than tuned to a specific vehicle.

Built with
C++ (object-oriented: classes and structures)
File I/O for logging and DTC definition files
Data structures for the reading history and trend calculations
Visual Studio (ConsoleApplication33.sln)
Building

Open ConsoleApplication33.sln in Visual Studio 2022, choose a configuration (Debug or Release, x64 or x86) and build the ConsoleApplication33 project.

<!-- TODO: add the OBD-II adapter used, how to connect it to the car, how to run the program, and a screenshot of the output. -->
Team
Ishaan Patel
Gabe Tingzon
Prasean Siva
Noah Toope
<!-- TODO: add a license (for example MIT) if the team wants others to reuse the code. -->
