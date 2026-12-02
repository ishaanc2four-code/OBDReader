#include "PIDDecoder.h"

#include <sstream>
#include <vector>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <windows.h>

using namespace std;

/*
 * Constructor
 * -----------
 * Initializes the PIDDecoder with the path to the log file
 * and sets default values for all internal state and
 * decoded PID variables.
 */
PIDDecoder::PIDDecoder(const string& logFile)
{
    // Path to the continuously-updated OBD log file
    logFilePath = logFile;

    // File position tracker so we only read new data
    lastReadPosition = 0;

    // Time tracking initialization
    hasStartTime = false;
    startTimeSec = 0.0;

    // Initialize all decoded PID values to safe defaults
    RPM = 0.0;
    EngLoad = 0.0;
    IgnTiming = 0.0;
    CoolTemp = 0.0;
    ManiPressure = 0.0;
    ItkeTemp = 0.0;
    AirTemp = 0.0;
    AirFlow = 0.0;
    ThtlPosition = 0.0;
    FuelShortCorrect = 0.0;
    FuelLongCorrect = 0.0;
    AirFuelRatio = 0.0;
    FuelPressure = 0.0;
    FurlPressure = 0.0;
    CtrlVoltage = 0.0;
}

/*
 * run()
 * -----
 * Continuously monitors the OBD log file for new data.
 * Reads only newly-added lines and decodes each PID response.
 * Intended to run in its own thread.
 */
void PIDDecoder::run()
{
    while (true)
    {
        // Attempt to open the log file
        inputFile.open(logFilePath);

        // If file is unavailable, wait briefly and retry
        if (!inputFile.is_open())
        {
            Sleep(50);
            continue;
        }

        // Resume reading from where we last stopped
        inputFile.seekg(lastReadPosition);

        string line;
        while (getline(inputFile, line))
        {
            // Record the file position after reading this line
            lastReadPosition = inputFile.tellg();

            // Decode the current log entry
            processLine(line);
        }

        // Close file before the next polling cycle
        inputFile.close();

        // Small delay to reduce CPU usage
        Sleep(50);
    }
}

/*
 * processLine()
 * -------------
 * Parses a single log line, extracts timestamp, PID, and response data,
 * converts hexadecimal payload into usable bytes, and decodes the value
 * based on standard OBD-II PID formulas.
 */
void PIDDecoder::processLine(const string& line)
{
    stringstream ss(line);
    string timeStr, pid;

    // Extract timestamp and PID request (e.g., 010C)
    ss >> timeStr >> pid;

    // Store the remaining OBD response payload
    string response;
    getline(ss, response);

    // Ignore invalid or empty ECU responses
    if (response.find("NO DATA") != string::npos)
        return;

    // Remove spaces and prompt characters for clean parsing
    response.erase(remove(response.begin(), response.end(), ' '), response.end());
    response.erase(remove(response.begin(), response.end(), '>'), response.end());

    /*
     * Convert hexadecimal response string into byte values.
     * Each pair of hex characters represents a single byte.
     */
    vector<int> bytes;
    for (size_t i = 0; i + 1 < response.size(); i += 2)
    {
        char c1 = response[i];
        char c2 = response[i + 1];

        if (isxdigit(c1) && isxdigit(c2))
        {
            bytes.push_back(stoi(response.substr(i, 2), nullptr, 16));
        }
    }

    // Validate OBD-II response:
    // - Minimum length check
    // - First byte must be 0x41 (response to mode 01 request)
    if (bytes.size() < 4 || bytes[0] != 0x41)
        return;

    // Extract standard OBD-II data bytes
    int A = bytes[2];
    int B = bytes[3];

    /*
     * Convert the timestamp to absolute UNIX time (seconds since epoch).
     * The first valid timestamp is used as the session start time.
     */
    double absoluteTime = parseTimestamp(timeStr);
    if (!hasStartTime)
    {
        startTimeSec = absoluteTime;
        hasStartTime = true;
    }

    /*
     * Decode each PID using standard OBD-II formulas.
     * Reference: SAE J1979 specification.
     */
    if (pid == "010C") RPM = ((A * 256) + B) / 4.0;
    else if (pid == "0104") EngLoad = (A * 100.0) / 255.0;
    else if (pid == "010E") IgnTiming = A - 64.0;
    else if (pid == "0105") CoolTemp = A - 40.0;
    else if (pid == "010B") ManiPressure = A;
    else if (pid == "010F") ItkeTemp = A - 40.0;
    else if (pid == "0146") AirTemp = A - 40.0;
    else if (pid == "0110") AirFlow = ((A * 256) + B) / 100.0;
    else if (pid == "0111") ThtlPosition = (A * 100.0) / 255.0;
    else if (pid == "0106") FuelShortCorrect = ((A - 128.0) * 100.0) / 128.0;
    else if (pid == "0107") FuelLongCorrect = ((A - 128.0) * 100.0) / 128.0;
    else if (pid == "0144") AirFuelRatio = ((A * 256) + B) / 32768.0;
    else if (pid == "010A") FuelPressure = A * 3.0;
    else if (pid == "0123") FurlPressure = ((A * 256) + B) * 10.0;
    else if (pid == "0142") CtrlVoltage = ((A * 256) + B) / 1000.0;
}

/*
 * parseTimestamp()
 * ----------------
 * Converts an ISO 8601 timestamp string into seconds since
 * UNIX epoch (UTC).
 */
double PIDDecoder::parseTimestamp(const string& ts)
{
    int y, m, d, h, min;
    double sec;

    // Parse timestamp format: YYYY-MM-DDThh:mm:ss.sssZ
    sscanf_s(
        ts.c_str(),
        "%4d-%2d-%2dT%2d:%2d:%lfZ",
        &y, &m, &d, &h, &min, &sec
    );

    tm t{};
    t.tm_year = y - 1900;
    t.tm_mon = m - 1;
    t.tm_mday = d;
    t.tm_hour = h;
    t.tm_min = min;
    t.tm_sec = static_cast<int>(sec);

    // Convert to UTC epoch time
    return static_cast<double>(_mkgmtime(&t));
}

/*
 * Getter functions
 * ----------------
 * Provide read-only access to the most recently decoded PID values.
 */
double PIDDecoder::getRPM() const { return RPM; }
double PIDDecoder::getEngLoad() const { return EngLoad; }
double PIDDecoder::getIgnTiming() const { return IgnTiming; }
double PIDDecoder::getCoolTemp() const { return CoolTemp; }
double PIDDecoder::getManiPressure() const { return ManiPressure; }
double PIDDecoder::getItkeTemp() const { return ItkeTemp; }
double PIDDecoder::getAirTemp() const { return AirTemp; }
double PIDDecoder::getAirFlow() const { return AirFlow; }
double PIDDecoder::getThtlPosition() const { return ThtlPosition; }
double PIDDecoder::getFuelShortCorrect() const { return FuelShortCorrect; }
double PIDDecoder::getFuelLongCorrect() const { return FuelLongCorrect; }
double PIDDecoder::getAirFuelRatio() const { return AirFuelRatio; }
double PIDDecoder::getFuelPressure() const { return FuelPressure; }
double PIDDecoder::getFurlPressure() const { return FurlPressure; }
double PIDDecoder::getCtrlVoltage() const { return CtrlVoltage; }

/*
 * getElapsedTime()
 * ----------------
 * Returns the elapsed time (in seconds) since the first
 * valid log entry was processed.
 */
double PIDDecoder::getElapsedTime() const
{
    if (!hasStartTime)
        return 0.0;

    return difftime(time(nullptr), static_cast<time_t>(startTimeSec));
}