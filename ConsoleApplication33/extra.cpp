#include "OBDInterface.h"

#include <iostream>
#include <sstream>
#include <ctime>

using namespace std;

/*
 * Constructor
 * -----------
 * Initializes the OBD interface state.
 * No connection is active and logging is disabled by default.
 */
OBDInterface::OBDInterface()
{
    serialHandle = INVALID_HANDLE_VALUE;
    isConnected = false;
    isLogging = false;
}

/*
 * Destructor
 * ----------
 * Ensures logging is stopped and the serial connection
 * is properly closed before object destruction.
 */
OBDInterface::~OBDInterface()
{
    stopLogging();
    disconnect();
}

/*
 * connect()
 * ---------
 * Opens and configures a serial connection to the ELM327 OBD adapter
 * using the specified COM port.
 */
bool OBDInterface::connect(const string& comPortName)
{
    // Open serial communication port
    serialHandle = CreateFileA(
        comPortName.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        0,
        nullptr
    );

    // Verify connection success
    if (serialHandle == INVALID_HANDLE_VALUE)
    {
        cout << "Failed to open COM port\n";
        return false;
    }

    // Retrieve current serial configuration
    DCB config{};
    config.DCBlength = sizeof(config);
    GetCommState(serialHandle, &config);

    // Configure serial settings compatible with ELM327
    config.BaudRate = CBR_38400;
    config.ByteSize = 8;
    config.StopBits = ONESTOPBIT;
    config.Parity = NOPARITY;

    SetCommState(serialHandle, &config);

    // Configure read timeouts for non-blocking behavior
    COMMTIMEOUTS timeouts{};
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;

    SetCommTimeouts(serialHandle, &timeouts);

    isConnected = true;

    // Initialize ELM327 settings
    initELM327();

    return true;
}

/*
 * initELM327()
 * ------------
 * Sends initialization commands to configure the ELM327
 * for clean and predictable OBD-II responses.
 */
void OBDInterface::initELM327()
{
    sendCommand("ATZ");   // Reset adapter
    sendCommand("ATE0");  // Disable echo
    sendCommand("ATL0");  // Disable line feeds
    sendCommand("ATS0");  // Disable spaces
    sendCommand("ATH0");  // Disable headers
    sendCommand("ATSP0"); // Auto-select protocol
}

/*
 * startLogging()
 * --------------
 * Begins continuous PID polling and raw response logging.
 * Also retrieves and records stored diagnostic trouble codes.
 */
void OBDInterface::startLogging()
{
    // Open file for raw OBD data logging
    sensorLogFile.open("obd_raw_log.txt", ios::app);

    if (!sensorLogFile.is_open())
    {
        cout << "Failed to open log file\n";
        return;
    }

    isLogging = true;

    /*
     * Request stored Diagnostic Trouble Codes (Mode 03)
     * and extract them into a separate lookup file.
     */
    string dtcResponse = sendCommand("03");

    ofstream dtcFile("codes_to_lookup.txt");
    if (dtcFile.is_open())
    {
        // Write CSV header
        dtcFile << "STATUS,DTC\n";

        stringstream ss(dtcResponse);
        string token;

        // Skip initial token
        ss >> token;

        // Extract hexadecimal DTC bytes
        while (ss >> token && token != ">")
        {
            if (token.size() == 2 &&
                isxdigit(token[0]) &&
                isxdigit(token[1]) &&
                token != "00")
            {
                dtcFile << "STORED,P0" << token << "\n";
            }
        }

        dtcFile.close();
    }

    /*
     * Continuously request selected PIDs at a fixed polling rate
     * while logging remains enabled.
     */
    while (isLogging)
    {
        sendCommand("010C"); // Engine RPM
        sendCommand("0104"); // Engine load
        sendCommand("010E"); // Ignition timing
        sendCommand("0105"); // Coolant temperature
        sendCommand("010B"); // Manifold pressure
        sendCommand("010F"); // Intake air temperature
        sendCommand("0146"); // Ambient air temperature
        sendCommand("0110"); // Mass air flow
        sendCommand("0111"); // Throttle position
        sendCommand("0106"); // Short-term fuel trim
        sendCommand("0107"); // Long-term fuel trim
        sendCommand("0144"); // Air-fuel equivalence ratio
        sendCommand("010A"); // Fuel pressure
        sendCommand("0123"); // Fuel rail pressure
        sendCommand("0142"); // Control module voltage

        // Control polling rate
        Sleep(500);
    }
}

/*
 * stopLogging()
 * -------------
 * Stops data logging and safely closes the log file.
 */
void OBDInterface::stopLogging()
{
    isLogging = false;

    if (sensorLogFile.is_open())
        sensorLogFile.close();
}

/*
 * disconnect()
 * ------------
 * Closes the serial connection to the OBD adapter.
 */
void OBDInterface::disconnect()
{
    if (isConnected)
    {
        CloseHandle(serialHandle);
        isConnected = false;
    }
}

/*
 * sendCommand()
 * -------------
 * Sends an OBD command to the ELM327, reads its response,
 * timestamps it, and logs the exchange to file.
 */
string OBDInterface::sendCommand(const string& cmd)
{
    if (!isConnected)
        return "";

    // Append carriage return required by ELM327
    string fullCmd = cmd + "\r";
    DWORD bytesWritten;

    // Write command to serial port
    WriteFile(
        serialHandle,
        fullCmd.c_str(),
        static_cast<DWORD>(fullCmd.size()),
        &bytesWritten,
        nullptr
    );

    // Delay to allow ECU response
    Sleep(100);

    // Read response from adapter
    string response = readResponse();

    // Log timestamped command/response pair
    sensorLogFile
        << getTimestampUTC() << " "
        << cmd << " "
        << response << "\n";

    sensorLogFile.flush();

    return response;
}

/*
 * readResponse()
 * --------------
 * Reads incoming data from the serial buffer until
 * the ELM327 prompt character ('>') is detected.
 */
string OBDInterface::readResponse()
{
    char buffer[256];
    DWORD bytesRead;
    string response;

    while (true)
    {
        ReadFile(serialHandle, buffer, sizeof(buffer), &bytesRead, nullptr);

        if (bytesRead > 0)
        {
            response.append(buffer, bytesRead);

            // End of response detected
            if (response.find('>') != string::npos)
                break;
        }
    }

    return response;
}

/*
 * getTimestampUTC()
 * -----------------
 * Generates an ISO 8601 formatted UTC timestamp string
 * for use in the log file.
 */
string OBDInterface::getTimestampUTC()
{
    time_t now = time(nullptr);
    tm utcTime;

    // Convert local time to UTC
    gmtime_s(&utcTime, &now);

    char buffer[32];

    // Format: YYYY-MM-DDTHH:MM:SS.000Z
    strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &utcTime);

    return string(buffer) + ".000Z";
}