#ifndef OBDINTERFACE_H
#define OBDINTERFACE_H

#include <string>
#include <fstream>
#include <windows.h>

using namespace std;

class OBDInterface
{
public:
    OBDInterface();
    ~OBDInterface();

    bool connect(const string& comPortName);

    void startLogging();
    void stopLogging();
    void disconnect();

private:
    HANDLE serialHandle;

    bool isConnected;
    bool isLogging;

    ofstream sensorLogFile;

    void initELM327();

    string sendCommand(const string& cmd);
    string readResponse();
    string getTimestampUTC();
};

#endif
