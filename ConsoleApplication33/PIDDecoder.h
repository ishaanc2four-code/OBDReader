#ifndef PIDDECODER_H
#define PIDDECODER_H

#include <string>
#include <fstream>

using namespace std;

class PIDDecoder
{
public:
    explicit PIDDecoder(const string& logFile);

    void run();
    void processLine(const string& line);

    // PID getters
    double getRPM() const;
    double getEngLoad() const;
    double getIgnTiming() const;
    double getCoolTemp() const;
    double getManiPressure() const;
    double getItkeTemp() const;
    double getAirTemp() const;
    double getAirFlow() const;
    double getThtlPosition() const;
    double getFuelShortCorrect() const;
    double getFuelLongCorrect() const;
    double getAirFuelRatio() const;
    double getFuelPressure() const;
    double getFurlPressure() const;
    double getCtrlVoltage() const;
    double getElapsedTime() const;

private:
    double parseTimestamp(const string& ts);

    // File Variables
    string     logFilePath;
    ifstream   inputFile;
    streampos  lastReadPosition;

    // Time variables
    bool   hasStartTime;
    double startTimeSec;

    // Decodced PIDs
    double RPM;
    double EngLoad;
    double IgnTiming;
    double CoolTemp;
    double ManiPressure;
    double ItkeTemp;
    double AirTemp;
    double AirFlow;
    double ThtlPosition;
    double FuelShortCorrect;
    double FuelLongCorrect;
    double AirFuelRatio;
    double FuelPressure;
    double FurlPressure;
    double CtrlVoltage;
};

#endif