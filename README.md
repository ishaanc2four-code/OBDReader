# OBD Reader: OBD-II Diagnostic & Predictive Maintenance Tool

A Windows C++ console program that reads live performance data (PIDs) from a car over OBD-II, logs it, looks up engine fault codes (DTCs), and flags developing problems with its own predictive maintenance rules.

Built as a C++ group final project at McMaster University (2026) by Ishaan Patel, Gabe Tingzon, Prasean Sivanantham and Noah Toope.

**Demo video:** https://youtu.be/LAIBTIOtK4s

## Features

- **Live PID reading:** polls 15 Mode 01 PIDs from the car through an ELM327 OBD-II adapter on a serial (COM) port.
- **Logging and history:** every response is logged with a UTC timestamp. A decoder thread follows the log and converts each response into a real value, and the predictive maintenance module keeps the last 8 samples of every reading so it can detect trends, not just single bad values.
- **DTC lookup:** fault codes are looked up in a reference table of about 3,600 generic and manufacturer-specific codes (`obd2_codes.csv`). Each code gets a severity level from its code family (P0, P1, B, C, U) and a code that appears more than once is shown once as CONFIRMED.
- **Predictive maintenance:** 25 alert types across 7 systems at three severity levels (3 critical, 20 warning, 2 info), combining fixed-threshold checks with trend detection.
- **Tested on:** Infiniti and Ford vehicles.

## How it works

1. `main` starts a background thread (`OBDInterface`) that opens the COM port at 38400 baud, initializes the ELM327 adapter, requests stored DTCs (Mode 03) into `codes_to_lookup.txt`, then loops through the PIDs below, appending each timestamped response to `obd_raw_log.txt`.
2. A second thread (`PIDDecoder`) follows the log file, parses each response and decodes it with the standard OBD-II formulas.
3. In the live view, every 20 seconds the latest values are printed and fed into `PredictiveMaintenance`, which updates its histories and runs the seven rule groups.
4. If the COM port can't be opened, the program says it is running in file-replay mode and decodes whatever is already in `obd_raw_log.txt`.

## PIDs polled from the car (15)

| PID | Field | What it is |
|---|---|---|
| `010C` | `RPM` | Engine speed |
| `0104` | `EngLoad` | Calculated engine load |
| `010E` | `IgnTiming` | Ignition timing advance |
| `0105` | `CoolTemp` | Coolant temperature |
| `010B` | `ManiPressure` | Intake manifold pressure |
| `010F` | `ItkeTemp` | Intake air temperature |
| `0146` | `AirTemp` | Ambient air temperature |
| `0110` | `AirFlow` | Mass air flow |
| `0111` | `ThtlPosition` | Throttle position |
| `0106` | `FuelShortCorrect` | Short-term fuel trim |
| `0107` | `FuelLongCorrect` | Long-term fuel trim |
| `0144` | `AirFuelRatio` | Commanded air-fuel (equivalence) ratio |
| `010A` | `FuelPressure` | Fuel pressure |
| `0123` | `FuelPressureDI` | Fuel rail pressure (direct injection) |
| `0142` | `CtrlVoltage` | Control module (ECU) voltage |

Each sample also carries `timeSeconds`, and the sample structure has fields for `FuelStatus`, `Misfires` and `Cylinder`. The alert rules already use those three, but this version doesn't poll them from the car yet (see Current limitations).

## How the predictive maintenance works

The predictive maintenance module has seven groups of rules, one per system: cooling, electrical, fuel, air intake, combustion, powertrain and misfires. Every rule that triggers adds an alert with a severity, a system, a name, a plain-language explanation and the time it happened.

Two kinds of rules are used:

- **Threshold rules** look at the current sample, for example coolant temperature above 110 °C raises a critical overheating alert.
- **Trend rules** look at the slope of a reading across its recent history and need at least 5 samples, for example coolant temperature rising steadily over time raises a cooling degradation warning. 7 of the 25 alerts are trend-based. Slopes are measured per sample, and with a 20-second refresh the first trend alerts are possible after about 100 seconds of data.

The module can print every stored alert, or "No predictive maintenance trends detected." if there were none.

### Alert rules

The lean and rich fuel-trim alerts use the total trim (short-term plus long-term) and only apply when the fuel system status is 1 or 2.

| System | Alert | Severity | Triggers when |
|---|---|---|---|
| Cooling | Overheating | Critical | Coolant temperature above 110 °C |
| Cooling | High Coolant Temperature | Warning | Coolant temperature above 102 °C |
| Cooling | Cooling Degradation Trend | Warning | Coolant temperature rising on every sample with a slope above 1.0, over 5+ samples |
| Electrical | Low ECU Voltage | Critical | Engine running (RPM above 400) and control voltage below 12.3 V |
| Electrical | Low Control Voltage | Warning | Engine running (RPM above 400) and control voltage below 12.8 V |
| Electrical | Voltage Drop Trend | Warning | Control voltage slowly falling (slope below -0.05 over 5+ samples) |
| Fuel | Lean with Low Fuel Pressure | Critical | Total fuel trim above 18 and fuel pressure between 0 and 40 |
| Fuel | Lean Condition | Warning | Total fuel trim above 18 |
| Fuel | Rich Condition | Warning | Total fuel trim below -18 |
| Fuel | Fuel Trim Drift | Warning | Long-term fuel trim rising (slope above 0.8 over 5+ samples) |
| Fuel | Low DI Rail Pressure Under Load | Warning | Direct-injection rail pressure above 0 but below 500 while engine load is above 50 |
| Air Intake | Low Airflow for RPM | Warning | RPM above 2500 and airflow below 8.0 |
| Air Intake | Possible Vacuum Leak | Warning | Total fuel trim above 15 and manifold pressure above 45 |
| Air Intake | High Intake Air Temperature | Warning | Intake air temperature above 55 |
| Air Intake | Hot Intake Air Compared to Ambient | Info | Intake air more than 20 above ambient |
| Air Intake | Airflow Degradation Trend | Warning | Airflow falling (slope below -0.5) while RPM stays steady (slope magnitude under 100), over 5+ samples |
| Combustion | Timing Retard Under Load | Warning | Engine load above 55 and ignition timing below 5 |
| Combustion | Timing Degradation Trend | Warning | Ignition timing trending down (slope below -1.0 over 5+ samples) |
| Combustion | Lean Air-Fuel Ratio | Warning | Commanded equivalence ratio above 1.08 |
| Combustion | Rich Air-Fuel Ratio | Warning | Commanded equivalence ratio between 0 and 0.92 |
| Powertrain | Weak Response to Driver Demand | Warning | RPM above 2800, load above 45 and throttle above 45, but airflow below 10 |
| Powertrain | Slow Engine Response Trend | Warning | Throttle demand rising (slope above 3.0) while RPM barely increases (slope below 20), over 5+ samples |
| Misfire | Misfire Detected | Warning | Misfire count above zero |
| Misfire | Misfire Trend Increasing | Warning | Misfire count rising (slope above 0.2 over 5+ samples) |
| Misfire | Cylinder Context Available | Info | Cylinder information is present and misfires are above zero |

The thresholds are fixed values in the code, so they are general-purpose rather than tuned to a specific vehicle.

## DTC lookup

Menu option 1 reads `codes_to_lookup.txt` (a CSV with the header `STATUS,DTC`, for example `STORED,P0133`) and prints each code with its severity and description from `obd2_codes.csv`. Severity comes from the code family: P0 and C are high, P1 and U are medium, B is low. The logger writes this file from a Mode 03 request at startup, and you can also fill it in yourself to test a specific code.

## Code layout

| File | What it does |
|---|---|
| `ConsoleApplication33.cpp` | Menu, threads, live display loop |
| `OBDInterface.cpp/.h` | Serial connection to the ELM327 adapter, adapter setup, PID polling, raw logging |
| `PIDDecoder.cpp/.h` | Follows the log file and decodes each PID response into a value |
| `PIDtypes.cpp/.h` | `PIDSample` (one full reading), `Alert` and severity levels |
| `SignalHistory.cpp/.h` | Rolling history of a reading: mean, standard deviation, slope, increasing check |
| `PMObd.cpp/.h` | `PredictiveMaintenance`: the seven rule groups and alert list |
| `CSVLoader.cpp/.h`, `OBD2Map.cpp/.h`, `severity.cpp/.h` | Load the code table, look codes up, assign DTC severity |
| `obd2_codes.csv` | Reference table of 3,606 codes (1,657 P, 1,164 B, 486 C, 299 U) |

## Built with

- C++ (object-oriented: classes, headers and source files)
- Windows API for the serial connection (`CreateFile`, `DCB`) and `std::thread` for the logger, decoder and key listener
- File I/O for logging and the DTC files
- Rolling-window data structures for the trend calculations
- Visual Studio (`ConsoleApplication33.sln`)

## Building and running

Windows only. Requires Visual Studio 2022 with the C++ desktop workload (the project uses the v143 toolset).

1. Open `ConsoleApplication33.sln`, choose a configuration (Debug or Release, x64 or x86) and build the `ConsoleApplication33` project.
2. To read from a car, plug in an ELM327 adapter (USB, or Bluetooth paired as a COM port) and find its port in Device Manager under Ports. In `main` in `ConsoleApplication33.cpp`, change `string comPort = "COM5";` to your port.
3. Run from Visual Studio (Ctrl+F5) so the working directory is the project folder, where `obd2_codes.csv` is. The program creates `obd_raw_log.txt` and `codes_to_lookup.txt` there.
4. Pick an option from the menu: 1 DTC codes, 2 live PIDs and predictive maintenance, 3 both, 4 exit. Press ENTER to leave the live view.

<!-- TODO: add the exact OBD-II adapter used and a screenshot of the output. -->

## Current limitations

- Windows only (Windows serial API, `windows.h`).
- Fuel system status, misfire count and cylinder aren't polled yet, so the three fuel-trim alerts that depend on fuel status and the three misfire alerts don't trigger on live data. Their rules are in place and work once those values are supplied.
- The Mode 03 stored-code request is basic. For dependable results, enter codes in `codes_to_lookup.txt`.
- The COM port is set in the code, not on the menu.

## Team

- Ishaan Patel
- Gabe Tingzon
- Prasean Sivanantham
- Noah Toope

<!-- TODO: add a license (for example MIT) if the team wants others to reuse the code. -->
