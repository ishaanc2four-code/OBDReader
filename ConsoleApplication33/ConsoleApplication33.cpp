#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <map>
#include <set>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>
#include <ctime>
#include <windows.h>

#include "OBDInterface.h"
#include "PIDDecoder.h"
#include "OBD2Map.h"
#include "PMObd.h"

using namespace std;

// ============================================================
//  Constants
// ============================================================
static const string OBD_RAW_LOG = "obd_raw_log.txt";    // written by OBDInterface
static const string DTC_FILE = "codes_to_lookup.txt"; // DTC codes from car
static const string OBD2_CSV = "obd2_codes.csv";      // reference code table
static const int    PID_REFRESH_S = 20;                    // seconds between PID prints
static PIDDecoder* g_decoder = nullptr;
// ============================================================
//  Shared flags between threads
// ============================================================
static atomic<bool> g_returnToMenu(false);
static atomic<bool> g_obdLogging(false);

// ============================================================
//  Helper: print a divider line
// ============================================================
static void printDivider(char c = '-', int width = 60)
{
    for (int i = 0; i < width; ++i)
        cout << c;
    cout << "\n";
}

// ============================================================
//  Helper: background thread that waits for ENTER key,
//          then signals the live loop to stop
// ============================================================
static void enterListenerThread()
{
    cin.get();
    g_returnToMenu = true;
}

// ============================================================
//  Helper: parse an ISO8601 timestamp string into seconds
//  Example input: "2026-03-23T14:12:01.500Z"
// ============================================================
static double parseTimestamp(const string& ts)
{
    int y = 0, mo = 0, d = 0, h = 0, mi = 0;
    double sec = 0.0;

    sscanf_s(ts.c_str(),
        "%4d-%2d-%2dT%2d:%2d:%lfZ",
        &y, &mo, &d, &h, &mi, &sec);

    tm t = {};
    t.tm_year = y - 1900;
    t.tm_mon = mo - 1;
    t.tm_mday = d;
    t.tm_hour = h;
    t.tm_min = mi;
    t.tm_sec = (int)sec;

    double absSec = (double)_mkgmtime(&t) + (sec - floor(sec));
    return absSec;
}

// ============================================================
//  Helper: read obd_raw_log.txt and build a PIDSample from
//          the most recent value seen for each PID.
//          outElapsed is set to (last timestamp - first timestamp).
// ============================================================
static PIDSample buildLatestSampleFromLog(double& outElapsed)
{
    ifstream f(OBD_RAW_LOG);
    if (!f.is_open())
        return PIDSample();

    map<string, double> latest;
    double firstTime = -1.0;
    double lastTime = 0.0;

    string line;
    while (getline(f, line))
    {
        if (line.empty()) continue;

        stringstream ss(line);
        string timeStr, pid;
        ss >> timeStr >> pid;

        // Correct ELM327 response parsing
vector<int> bytes;
string token;

while (ss >> token)
{
    if (token.back() == '>')
        token.pop_back();

    if (token.size() == 2 &&
        isxdigit(token[0]) &&
        isxdigit(token[1]))
    {
        bytes.push_back(stoi(token, nullptr, 16));
    }
}

if (bytes.size() < 3)
    continue;

// Find ECU response: 41 <PID> A B
int A = 0, B = 0;
bool found = false;

for (size_t i = 0; i + 3 < bytes.size(); ++i)
{
    if (bytes[i] == 0x41)   // Mode 01 response
    {
        A = bytes[i + 2];
        B = bytes[i + 3];
        found = true;
        break;
    }
}

if (!found)
continue;

        // Safe hex conversion with error guard
        auto hexByte = [](const string& s) -> int {
            if (s.empty() || s == ">") return 0;
            try { return stoi(s, nullptr, 16); }
            catch (...) { return 0; }
            };

        double t = parseTimestamp(timeStr);
        if (firstTime < 0) firstTime = t;
        lastTime = t;

        // Decode each PID - mirrors PIDDecoder::processLine
        if (pid == "010C") latest["RPM"] = ((A * 256) + B) / 4.0;
        else if (pid == "0104") latest["EngLoad"] = (A * 100.0) / 255.0;
        else if (pid == "010E") latest["IgnTiming"] = A - 64.0;
        else if (pid == "0105") latest["CoolTemp"] = A - 40.0;
        else if (pid == "010B") latest["ManiPressure"] = (double)A;
        else if (pid == "010F") latest["ItkeTemp"] = A - 40.0;
        else if (pid == "0146") latest["AirTemp"] = A - 40.0;
        else if (pid == "0110") latest["AirFlow"] = ((A * 256) + B) / 100.0;
        else if (pid == "0111") latest["ThtlPosition"] = (A * 100.0) / 255.0;
        else if (pid == "0106") latest["FuelShortCorrect"] = ((A - 128.0) * 100.0) / 128.0;
        else if (pid == "0107") latest["FuelLongCorrect"] = ((A - 128.0) * 100.0) / 128.0;
        else if (pid == "0144") latest["AirFuelRatio"] = ((A * 256) + B) / 32768.0;
        else if (pid == "010A") latest["FuelPressure"] = A * 3.0;
        else if (pid == "0123") latest["FurlPressure"] = ((A * 256) + B) * 10.0;
        else if (pid == "0142") latest["CtrlVoltage"] = ((A * 256) + B) / 1000.0;
    }
    f.close();

    outElapsed = (firstTime >= 0) ? (lastTime - firstTime) : 0.0;

    // Helper lambda to safely fetch a decoded value
    auto get = [&](const string& k) -> double {
        auto it = latest.find(k);
        return (it != latest.end()) ? it->second : 0.0;
        };

    // Build and return PIDSample
    // Misfires and Cylinder are not polled by OBDInterface - default to 0
    return PIDSample(
        outElapsed,
        get("RPM"),
        get("EngLoad"),
        get("IgnTiming"),
        get("CoolTemp"),
        get("ManiPressure"),
        get("ItkeTemp"),
        get("AirTemp"),
        get("AirFlow"),
        get("ThtlPosition"),
        0.0,                        // FuelStatus - not a direct OBD poll
        get("FuelShortCorrect"),
        get("FuelLongCorrect"),
        get("AirFuelRatio"),
        get("FuelPressure"),
        get("FurlPressure"),        // mapped into FuelPressureDI slot
        get("CtrlVoltage"),
        0.0,                        // Misfires
        0.0                         // Cylinder
    );
}

// ============================================================
//  Print all decoded PID values to the console
// ============================================================
static void printPIDs(const PIDSample& s)
{
    printDivider('-');
    cout << "  LIVE PID VALUES  (elapsed: " << s.timeSeconds << " s)\n";
    printDivider('-');
    cout << "  RPM              : " << s.RPM << " rpm\n";
    cout << "  Engine Load      : " << s.EngLoad << " %\n";
    cout << "  Ignition Timing  : " << s.IgnTiming << " deg BTDC\n";
    cout << "  Coolant Temp     : " << s.CoolTemp << " C\n";
    cout << "  Manifold Press.  : " << s.ManiPressure << " kPa\n";
    cout << "  Intake Air Temp  : " << s.ItkeTemp << " C\n";
    cout << "  Ambient Air Temp : " << s.AirTemp << " C\n";
    cout << "  Mass Air Flow    : " << s.AirFlow << " g/s\n";
    cout << "  Throttle Pos.    : " << s.ThtlPosition << " %\n";
    cout << "  Fuel Short Trim  : " << s.FuelShortCorrect << " %\n";
    cout << "  Fuel Long Trim   : " << s.FuelLongCorrect << " %\n";
    cout << "  Air-Fuel Ratio   : " << s.AirFuelRatio << "\n";
    cout << "  Fuel Pressure    : " << s.FuelPressure << " kPa\n";
    cout << "  Fuel Rail Press. : " << s.FuelPressureDI << " kPa\n";
    cout << "  Control Voltage  : " << s.CtrlVoltage << " V\n";
    printDivider('-');
}

// ============================================================
//  MODE 1 - Display DTC Codes
//
//  Reads the DTC file and counts how many times each code
//  appears. A code seen >= 2 times is treated as CONFIRMED
//  and displayed only once with that label.
// ============================================================
static void showDTCCodes(OBD2Map& obd2Map)
{
    printDivider('=');
    cout << "  DTC DIAGNOSTIC TROUBLE CODES\n";
    printDivider('=');

    ifstream codeFile(DTC_FILE);
    if (!codeFile.is_open())
    {
        cout << "ERROR: Cannot open \"" << DTC_FILE << "\".\n";
        cout << "       Make sure the car DTC file exists.\n";
        return;
    }

    // Count how many times each code appears in the file
    map<string, int>    codeCount;
    map<string, string> codeStatus;

    string line;
    getline(codeFile, line); // skip header row (status,dtc)

    while (getline(codeFile, line))
    {
        line.erase(line.find_last_not_of(" \t\r\n") + 1);
        if (line.empty()) continue;

        stringstream ss(line);
        string status, code;
        getline(ss, status, ',');
        getline(ss, code);

        code.erase(code.find_last_not_of(" \t\r\n") + 1);
        for (char& c : code) c = toupper(c);

        if (code.empty()) continue;

        codeCount[code]++;
        codeStatus[code] = status;
    }
    codeFile.close();

    if (codeCount.empty())
    {
        cout << "No DTC codes found in file.\n";
        return;
    }

    // Print results
    // Codes seen >= 2 times are shown once as CONFIRMED
    // Codes seen once keep their original status label
    for (auto& entry : codeCount)
    {
        const string& code = entry.first;
        int           count = entry.second;
        string        status = codeStatus[code];

        if (count >= 2)
            status = "CONFIRMED";

        string description = obd2Map.lookup(code);

        cout << "[" << status << "] "
            << code << ": "
            << description << "\n";
    }

    printDivider();
    cout << "Total unique codes: " << codeCount.size() << "\n";
}

// ============================================================
//  MODE 1 wrapper - show DTCs then wait for ENTER
// ============================================================
static void runDTCMode(OBD2Map& obd2Map)
{
    showDTCCodes(obd2Map);
    cout << "\nPress ENTER to return to menu...";
    cin.ignore();
    cin.get();
}

// ============================================================
//  MODE 2 - Live PID + Predictive Maintenance loop
//  Refreshes every PID_REFRESH_S seconds.
//  Press ENTER to stop and return to menu.
// ============================================================
static void runPIDMode(PredictiveMaintenance& pm)
{
    g_returnToMenu = false;

    cout << "\nStarting PID + Predictive Maintenance monitor.\n";
    cout << "Refreshes every " << PID_REFRESH_S
        << " seconds.  Press ENTER to return to menu.\n\n";

    // Detach a thread that listens for the ENTER key
    thread listener(enterListenerThread);
    listener.detach();

    while (!g_returnToMenu)
    {
        PIDSample sample;

        sample.timeSeconds = g_decoder->getElapsedTime();
        sample.RPM = g_decoder->getRPM();
        sample.EngLoad = g_decoder->getEngLoad();
        sample.IgnTiming = g_decoder->getIgnTiming();
        sample.CoolTemp = g_decoder->getCoolTemp();
        sample.ManiPressure = g_decoder->getManiPressure();
        sample.ItkeTemp = g_decoder->getItkeTemp();
        sample.AirTemp = g_decoder->getAirTemp();
        sample.AirFlow = g_decoder->getAirFlow();
        sample.ThtlPosition = g_decoder->getThtlPosition();
        sample.FuelShortCorrect = g_decoder->getFuelShortCorrect();
        sample.FuelLongCorrect = g_decoder->getFuelLongCorrect();
        sample.AirFuelRatio = g_decoder->getAirFuelRatio();
        sample.FuelPressure = g_decoder->getFuelPressure();
        sample.FuelPressureDI = g_decoder->getFurlPressure();
        sample.CtrlVoltage = g_decoder->getCtrlVoltage();
        sample.Misfires = 0.0;
        sample.Cylinder = 0.0;

        // Print current PID values
        printPIDs(sample);

        // Feed sample into Ayush's predictive engine
        pm.ingestSample(sample);

        // Print any predictive maintenance alerts
        printDivider('=');
        cout << "  PREDICTIVE MAINTENANCE ALERTS\n";
        printDivider('=');
        pm.printAlerts();
        printDivider();

        // Sleep PID_REFRESH_S seconds, checking every 0.5 s for ENTER
        for (int i = 0; i < PID_REFRESH_S * 2 && !g_returnToMenu; ++i)
            this_thread::sleep_for(chrono::milliseconds(500));
    }

    cout << "\nReturning to menu...\n\n";
}

// ============================================================
//  MODE 3 - Both: show DTCs first, then live PID loop
// ============================================================
static void runBothMode(OBD2Map& obd2Map, PredictiveMaintenance& pm)
{
    showDTCCodes(obd2Map);
    cout << "\n";
    runPIDMode(pm);
}

// ============================================================
//  OBD logging background thread
//  Connects to COM port and starts logging raw data.
//  Falls back gracefully if COM port is unavailable.
// ============================================================
static void obdLoggingThread(const string& comPort)
{
    OBDInterface obd;

    if (!obd.connect(comPort))
    {
        cout << "[OBD] Could not connect to " << comPort
            << ". Running in file-replay mode.\n";
        g_obdLogging = false;
        return;
    }

    g_obdLogging = true;
    cout << "[OBD] Connected to " << comPort
        << ". Logging to " << OBD_RAW_LOG << "\n";

    obd.startLogging(); // blocks until stopLogging() is called
    g_obdLogging = false;
}

// ============================================================
//  MAIN
// ============================================================
int main()
{
    // ----------------------------------------------------------
    //  1. Load OBD2 reference code table (Noah's OBD2Map)
    // ----------------------------------------------------------
    OBD2Map obd2Map;
    if (!obd2Map.loadFromFile(OBD2_CSV))
    {
        cout << "WARNING: Could not load \"" << OBD2_CSV << "\".\n";
        cout << "         DTC descriptions will show as 'Code not found'.\n\n";
    }

    // ----------------------------------------------------------
    //  2. Create Ayush's Predictive Maintenance engine
    // ----------------------------------------------------------
    PredictiveMaintenance pm;

    // ----------------------------------------------------------
    //  3. Start OBD logging in a background thread
    //     Change "COM5" below to whichever port your ELM327 uses
    // ---------------------------------------------------------
    string comPort = "COM5";
    thread obdThread(obdLoggingThread, comPort);
    obdThread.detach();

    // Give OBDInterface a moment to attempt connection
    this_thread::sleep_for(chrono::seconds(1));
    g_decoder = new PIDDecoder(OBD_RAW_LOG);
    thread decoderThread(&PIDDecoder::run, g_decoder);
    decoderThread.detach();
    // ----------------------------------------------------------
    //  4. Main menu loop
    // ----------------------------------------------------------
    int choice = 0;

    while (choice != 4)
    {
        printDivider('=');
        cout << "  OBD-II VEHICLE DIAGNOSTIC SYSTEM\n";
        cout << "  McMaster BTech - Automation & Automotive Engineering\n";
        printDivider('=');
        cout << "  1. DTC Codes\n";
        cout << "  2. PID + Predictive Maintenance\n";
        cout << "  3. Both\n";
        cout << "  4. Exit\n";
        printDivider('-');
        cout << "  Select option: ";

        cin >> choice;
        cin.ignore(); // clear the leftover newline from cin >>

        switch (choice)
        {
        case 1:
            runDTCMode(obd2Map);
            break;

        case 2:
            runPIDMode(pm);
            break;

        case 3:
            runBothMode(obd2Map, pm);
            break;

        case 4:
            cout << "\nShutting down. Goodbye!\n";
            break;

        default:
            cout << "\nInvalid option. Please enter 1, 2, 3, or 4.\n\n";
            break;
        }
    }

    return 0;
}