#include "OBDInterface.h"

#include <iostream>
#include <sstream>
#include <ctime>

using namespace std;

OBDInterface::OBDInterface() // Resetting connection and logging status
{
    serialHandle = INVALID_HANDLE_VALUE;
    isConnected = false;
    isLogging = false;
}

OBDInterface::~OBDInterface() // Cleanup on end
{
    stopLogging();
    disconnect();
}

bool OBDInterface::connect(const string& comPortName) // Connect to OBD COM port
{
    // Open serial connection to the COM port
    serialHandle = CreateFileA( comPortName.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);

    if (serialHandle == INVALID_HANDLE_VALUE) // Connection failed
    {
        cout << "Failed to open COM port\n";
        return false;
    }

    // Retrieve current serial configuration
    DCB config{};
    config.DCBlength = sizeof(config);
    GetCommState(serialHandle, &config);

    // Configure serial port settings for ELM327
    config.BaudRate = CBR_38400;
    config.ByteSize = 8;
    config.StopBits = ONESTOPBIT;
    config.Parity = NOPARITY;
    SetCommState(serialHandle, &config);

    // Configure read timeouts for serial communication
    COMMTIMEOUTS timeouts{};
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    SetCommTimeouts(serialHandle, &timeouts);

    isConnected = true;

    // Send initialization commands to ELM327
    initELM327();

    return true;
}

void OBDInterface::initELM327() // Initialize ELM327 adapter settings
{
    sendCommand("ATZ");   // Reset adapter
    sendCommand("ATE0");  // Disable command echo
    sendCommand("ATL0");  // Disable line feeds
    sendCommand("ATS0");  // Disable spaces in output
    sendCommand("ATH0");  // Disable headers
    sendCommand("ATSP0"); // Automatically select protocol
}

void OBDInterface::startLogging() // Start data logging process
{
    // Open raw OBD log file
    sensorLogFile.open("obd_raw_log.txt", ios::app);

    if (!sensorLogFile.is_open()) // Log file failed to open
    {
        cout << "Failed to open log file\n";
        return;
    }

    isLogging = true;

    // Request stored diagnostic trouble codes
    string dtcResponse = sendCommand("03");

    // Open file for extracted DTCs
    ofstream dtcFile("codes_to_lookup.txt");
    if (dtcFile.is_open())
    {
        // Write CSV header
        dtcFile << "STATUS,DTC\n";

        // Parse response string
        stringstream ss(dtcResponse);
        string token;

        ss >> token; // Skip first token

        // Extract valid hexadecimal DTC values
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

    // Continuously request sensor PIDs while logging is enabled
    while (isLogging)
    {
        sendCommand("010C"); // Engine RPM
        sendCommand("0104"); // Calculated engine load
        sendCommand("010E"); // Timing advance
        sendCommand("0105"); // Engine coolant temperature
        sendCommand("010B"); // Intake manifold pressure
        sendCommand("010F"); // Intake air temperature
        sendCommand("0146"); // Ambient air temperature
        sendCommand("0110"); // Mass air flow
        sendCommand("0111"); // Throttle position
        sendCommand("0106"); // Short-term fuel trim
        sendCommand("0107"); // Long-term fuel trim
        sendCommand("0144"); // Commanded equivalence ratio
        sendCommand("010A"); // Fuel pressure
        sendCommand("0123"); // Fuel rail pressure
        sendCommand("0142"); // Control module voltage

        // Delay to control polling rate
        Sleep(500);
    }
}

void OBDInterface::stopLogging() // Stop logging and close file
{
    isLogging = false;

    if (sensorLogFile.is_open())
        sensorLogFile.close();
}

void OBDInterface::disconnect() // Disconnect OBD adapter
{
    if (isConnected)
    {
        CloseHandle(serialHandle);
        isConnected = false;
    }
}

string OBDInterface::sendCommand(const string& cmd) // Send command to OBD adapter
{
    if (!isConnected) // Do nothing if not connected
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

    // Short delay before reading response
    Sleep(100);

    // Read full response from adapter
    string response = readResponse();

    // Log timestamped command and response
    sensorLogFile
        << getTimestampUTC() << " "
        << cmd << " "
        << response << "\n";

    sensorLogFile.flush();

    return response;
}

string OBDInterface::readResponse() // Read response from serial buffer
{
    char buffer[256];
    DWORD bytesRead;
    string response;

    // Read data until ELM327 end prompt is received
    while (true)
    {
        ReadFile(serialHandle, buffer, sizeof(buffer), &bytesRead, nullptr);

        if (bytesRead > 0)
        {
            response.append(buffer, bytesRead);

            if (response.find('>') != string::npos)
                break;
        }
    }

    return response;
}

string OBDInterface::getTimestampUTC() // Generate UTC timestamp string
{
    time_t now = time(nullptr);
    tm utcTime;

    // Convert current time to UTC
    gmtime_s(&utcTime, &now);

    char buffer[32];

    // Format timestamp (ISO 8601)
    strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &utcTime);

    return string(buffer) + ".000Z";
}
