#include <algorithm>
#include <cmath>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// CIC-211 OOP Project | ALF-EWG | Rashmeet Singh | 09414802725
namespace DisasterCore {
namespace Sensors {

struct Coordinate { double latitude{0.0}; double longitude{0.0}; };
class TelemetryAuditor;

// Unit I: inline risk calculation and reference-based coordinate/state operations.
inline double clampRisk(double value) { return std::max(0.0, std::min(100.0, value)); }
inline double computeHazardIndex(double rainfallMm, double slopeDegrees) {
    return clampRisk(0.65 * rainfallMm + 1.15 * slopeDegrees);
}
inline double computeHazardIndex(double soilSaturation, double vibrationHz, double riverRiseCm) {
    return clampRisk(0.35 * soilSaturation + 4.0 * vibrationHz + 0.45 * riverRiseCm);
}
inline Coordinate &shiftCoordinate(Coordinate &point, const double &dLat, const double &dLon) {
    point.latitude += dLat; point.longitude += dLon; return point;
}
inline double &accumulateTelemetry(double &total, const double &reading) {
    total += reading; return total;
}

class SensorStation {
    inline static int activeStationCount_ = 0;
    int id_{};
    std::string name_;
    Coordinate location_;
    double soilSaturation_{};  // percentage
    double vibrationHz_{};
    double rainfallMm_{};
    double riverRiseCm_{};
    friend class ::DisasterCore::Sensors::TelemetryAuditor;
public:
    SensorStation() { ++activeStationCount_; }
    SensorStation(const SensorStation &other) : id_(other.id_), name_(other.name_), location_(other.location_), soilSaturation_(other.soilSaturation_), vibrationHz_(other.vibrationHz_), rainfallMm_(other.rainfallMm_), riverRiseCm_(other.riverRiseCm_) { ++activeStationCount_; }
    SensorStation(int id, std::string name, Coordinate location,
                  double soil, double vibration, double rainfall, double riverRise)
        : id_(id), name_(std::move(name)), location_(location), soilSaturation_(soil),
          vibrationHz_(vibration), rainfallMm_(rainfall), riverRiseCm_(riverRise) {
        if (soil < 0 || soil > 100 || vibration < 0 || rainfall < 0 || riverRise < 0)
            throw std::invalid_argument("Sensor readings must be non-negative and soil saturation <= 100");
        ++activeStationCount_;
    }
    ~SensorStation() { --activeStationCount_; }
    static int activeStationCount() { return activeStationCount_; }
    int id() const { return id_; }
    const std::string &name() const { return name_; }
    const Coordinate &location() const { return location_; }
    double hazardIndex() const {
        return computeHazardIndex(soilSaturation_, vibrationHz_, riverRiseCm_) * 0.65 +
               computeHazardIndex(rainfallMm_, 0.0) * 0.35;
    }
    void update(double soil, double vibration, double rainfall, double riverRise) {
        if (soil < 0 || soil > 100 || vibration < 0 || rainfall < 0 || riverRise < 0)
            throw std::invalid_argument("Invalid telemetry values");
        soilSaturation_ = soil; vibrationHz_ = vibration; rainfallMm_ = rainfall; riverRiseCm_ = riverRise;
    }
};

class TelemetryAuditor {
public:
    static void printRawMetrics(const SensorStation &s) {
        std::cout << "[AUDIT] " << s.name_ << " | soil=" << s.soilSaturation_
                  << "% vibration=" << s.vibrationHz_ << "Hz rainfall=" << s.rainfallMm_
                  << "mm river-rise=" << s.riverRiseCm_ << "cm\n";
    }
};

// Unit II: manually managed dynamic memory with deep-copy semantics.
class TelemetryBuffer {
    double *data_{nullptr};
    std::size_t size_{0};
public:
    explicit TelemetryBuffer(std::size_t n = 0) : data_(n ? new double[n]{} : nullptr), size_(n) {}
    TelemetryBuffer(const TelemetryBuffer &other) : TelemetryBuffer(other.size_) {
        if (other.size_ > 0) std::copy(other.data_, other.data_ + other.size_, data_);
    }
    TelemetryBuffer(TelemetryBuffer &&other) noexcept : data_(other.data_), size_(other.size_) {
        other.data_ = nullptr; other.size_ = 0;
    }
    TelemetryBuffer &operator=(const TelemetryBuffer &other) {
        if (this != &other) { TelemetryBuffer copy(other); swap(copy); } return *this;
    }
    TelemetryBuffer &operator=(TelemetryBuffer &&other) noexcept {
        if (this != &other) { delete[] data_; data_ = other.data_; size_ = other.size_; other.data_ = nullptr; other.size_ = 0; }
        return *this;
    }
    ~TelemetryBuffer() { delete[] data_; }
    void swap(TelemetryBuffer &other) noexcept { std::swap(data_, other.data_); std::swap(size_, other.size_); }
    std::size_t size() const { return size_; }
    double &operator[](std::size_t i) { if (i >= size_) throw std::out_of_range("Buffer index"); return data_[i]; }
    const double &operator[](std::size_t i) const { if (i >= size_) throw std::out_of_range("Buffer index"); return data_[i]; }
};

class EarlyWarningSiren {
    int zoneId_{};
    int level_{};
    bool active_{};
    static int activeCount_;
    static int networkAlertLevel_;
public:
    EarlyWarningSiren(int zone = 0) : zoneId_(zone) {}
    void trigger(int level) { level_ = std::max(level_, std::max(0, std::min(3, level))); if (level_ > 0 && !active_) ++activeCount_; active_ = level_ > 0; networkAlertLevel_ = std::max(networkAlertLevel_, level_); }
    void reset() { if (active_) --activeCount_; active_ = false; level_ = 0; }
    bool active() const { return active_; }
    int level() const { return level_; }
    static int activeCount() { return activeCount_; }
    static int networkAlertLevel() { return networkAlertLevel_; }
    static void resetNetworkLevel() { networkAlertLevel_ = 0; }
};
int EarlyWarningSiren::activeCount_ = 0;
int EarlyWarningSiren::networkAlertLevel_ = 0;

class SensorCluster {
    std::vector<SensorStation> stations_;
public:
    SensorCluster() = default;
    explicit SensorCluster(std::vector<SensorStation> stations) : stations_(std::move(stations)) {}
    SensorCluster operator+(const SensorCluster &other) const {
        SensorCluster merged = *this;
        merged.stations_.insert(merged.stations_.end(), other.stations_.begin(), other.stations_.end());
        return merged;
    }
    bool operator>(const SensorCluster &other) const { return averageRisk() > other.averageRisk(); }
    double averageRisk() const {
        if (stations_.empty()) return 0.0;
        double sum = 0; for (const auto &s : stations_) sum += s.hazardIndex();
        return sum / stations_.size();
    }
    const std::vector<SensorStation> &stations() const { return stations_; }
    friend std::ostream &operator<<(std::ostream &out, const SensorCluster &c) {
        out << "Stations=" << c.stations_.size() << " average-risk=" << std::fixed << std::setprecision(1) << c.averageRisk(); return out;
    }
    friend std::istream &operator>>(std::istream &in, SensorCluster &c) {
        std::size_t n; in >> n; c.stations_.clear();
        for (std::size_t i = 0; i < n && in; ++i) {
            int id; std::string name; double lat, lon, soil, vib, rain, rise;
            in >> id >> std::quoted(name) >> lat >> lon >> soil >> vib >> rain >> rise;
            if (in) c.stations_.emplace_back(id, name, Coordinate{lat, lon}, soil, vib, rain, rise);
        } return in;
    }
};

} // namespace Sensors

namespace Alerts {
struct AlertRecord { std::int32_t stationId{}; std::int32_t level{}; double risk{}; std::int64_t timestamp{}; };
}
} // namespace DisasterCore

// Unit III: virtual inheritance removes the duplicated DisasterTelemetryDevice diamond base.
class DisasterTelemetryDevice {
protected:
    int deviceId_{};
public:
    explicit DisasterTelemetryDevice(int id = 0) : deviceId_(id) {}
    virtual ~DisasterTelemetryDevice() = default;
    virtual std::string deviceType() const = 0;
};

class BaseSensorNode : virtual public DisasterTelemetryDevice {
public:
    using DisasterTelemetryDevice::DisasterTelemetryDevice;
    virtual double readTelemetry() const = 0;
    virtual int evaluateThreshold() const = 0;
};
class SolarPoweredNode : virtual public DisasterTelemetryDevice {
protected: double batteryPercent_{85.0};
public:
    using DisasterTelemetryDevice::DisasterTelemetryDevice;
    std::string powerSource() const { return "Solar + battery"; }
};
class WirelessLoRaTransceiver : virtual public DisasterTelemetryDevice {
protected: int signalStrength_{-72};
public:
    using DisasterTelemetryDevice::DisasterTelemetryDevice;
    std::string networkType() const { return "LoRaWAN"; }
};
class PowerSubsystem {
    double batteryVoltage_{12.4};
    bool panelOnline_{true};
public:
    double voltage() const { return batteryVoltage_; }
    bool online() const { return panelOnline_; }
};
class AutonomousHybridProbe : public BaseSensorNode, public SolarPoweredNode, public WirelessLoRaTransceiver {
    double currentRisk_{};
    PowerSubsystem power_; // composition / has-a relationship
public:
    AutonomousHybridProbe(int id, double risk)
        : DisasterTelemetryDevice(id), BaseSensorNode(id), SolarPoweredNode(id), WirelessLoRaTransceiver(id), currentRisk_(risk) {}
    std::string deviceType() const override { return "Autonomous hybrid landslide/flood probe"; }
    double readTelemetry() const override { return currentRisk_; }
    int evaluateThreshold() const override { return currentRisk_ >= 75 ? 3 : currentRisk_ >= 50 ? 2 : currentRisk_ >= 25 ? 1 : 0; }
    void describe() const {
        std::cout << "Probe #" << deviceId_ << " | " << deviceType() << " | " << powerSource()
                  << " | " << networkType() << " | battery=" << power_.voltage() << "V\n";
    }
};

// Unit IV: custom exception hierarchy.
class SensorFailureException : public std::runtime_error { public: using std::runtime_error::runtime_error; };
class TelemetryChecksumMismatch : public SensorFailureException { public: using SensorFailureException::SensorFailureException; };
class ThresholdOverflowException : public SensorFailureException { public: using SensorFailureException::SensorFailureException; };

class IncidentLogger {
    std::string path_;
public:
    explicit IncidentLogger(std::string path) : path_(std::move(path)) {}
    void append(const DisasterCore::Alerts::AlertRecord &record) const {
        namespace fs = std::filesystem;
        const std::uintmax_t oldSize = fs::exists(path_) ? fs::file_size(path_) : 0;
        std::fstream file(path_, std::ios::binary | std::ios::in | std::ios::out);
        if (!file) { std::ofstream create(path_, std::ios::binary); create.close(); file.open(path_, std::ios::binary | std::ios::in | std::ios::out); }
        if (!file) throw SensorFailureException("Unable to open incident log");
        file.seekp(0, std::ios::end);
        file.write(reinterpret_cast<const char *>(&record), sizeof(record));
        file.flush();
        if (!file) {
            file.clear(); file.seekp(static_cast<std::streamoff>(oldSize), std::ios::beg); // rollback position
            file.close(); fs::resize_file(path_, oldSize); // remove any partial record
            throw SensorFailureException("Incident write failed; transaction rolled back");
        }
        // Verify the appended record by seeking for input before committing.
        file.seekg(static_cast<std::streamoff>(oldSize), std::ios::beg);
        DisasterCore::Alerts::AlertRecord check{};
        file.read(reinterpret_cast<char *>(&check), sizeof(check));
        if (!file || check.stationId != record.stationId || check.level != record.level || std::abs(check.risk-record.risk) > 1e-9) {
            file.clear(); file.seekp(static_cast<std::streamoff>(oldSize), std::ios::beg);
            file.close(); fs::resize_file(path_, oldSize);
            throw TelemetryChecksumMismatch("Incident verification failed; transaction rolled back");
        }
    }
    std::vector<DisasterCore::Alerts::AlertRecord> readAll() const {
        std::ifstream in(path_, std::ios::binary); std::vector<DisasterCore::Alerts::AlertRecord> records;
        DisasterCore::Alerts::AlertRecord r{};
        while (in.read(reinterpret_cast<char *>(&r), sizeof(r))) records.push_back(r);
        if (!in.eof()) throw SensorFailureException("Corrupt incident log");
        return records;
    }
};

struct HighestRiskFirst { bool operator()(const DisasterCore::Sensors::SensorStation &a, const DisasterCore::Sensors::SensorStation &b) const { return a.hazardIndex() > b.hazardIndex(); } };
struct RiskDescending { bool operator()(const std::pair<int,double> &a, const std::pair<int,double> &b) const { return a.second > b.second; } };

namespace UI {
    constexpr const char *RESET="\033[0m", *BOLD="\033[1m", *CYAN="\033[96m";
    constexpr const char *BLUE="\033[94m", *GREEN="\033[92m", *YELLOW="\033[93m", *RED="\033[91m", *DIM="\033[2m";
    void line(char fill='=', int width=76) { std::cout << CYAN << std::string(width,fill) << RESET << '\n'; }
    void section(const std::string &s) { std::cout << "\n" << BLUE << BOLD << "  >> " << s << RESET << '\n' << DIM << "  " << std::string(70,'-') << RESET << '\n'; }
    void metric(const std::string &k,const std::string &v) { std::cout << "  " << std::left << std::setw(25) << k << CYAN << v << RESET << '\n'; }
    void progress(double v) { int n=static_cast<int>(std::round(std::max(0.0,std::min(100.0,v))/5.0)); const char *c=v>=75?RED:v>=50?YELLOW:GREEN; std::cout<<c<<'['<<std::string(n,'#')<<std::string(20-n,'.')<<"] "<<std::fixed<<std::setprecision(1)<<v<<"%"<<RESET; }
}
static std::string riskLabel(double risk) {
    const char *c=risk>=75?UI::RED:risk>=50?UI::YELLOW:risk>=25?UI::CYAN:UI::GREEN;
    const std::string label=risk>=75?"CRITICAL":risk>=50?"HIGH":risk>=25?"MODERATE":"LOW";
    return std::string(c)+label+UI::RESET;
}
static int alertLevel(double risk) {
    if (risk > 100) throw ThresholdOverflowException("Hazard index exceeded 100");
    return risk >= 75 ? 3 : risk >= 50 ? 2 : risk >= 25 ? 1 : 0;
}

// Custom stream manipulators for consistent tabular alert-dispatch formatting.
std::ostream &alertTableHeader(std::ostream &out) {
    out << std::left << std::setw(14) << "Station ID" << std::setw(14) << "Risk"
        << std::setw(14) << "Level" << "Classification\n";
    out << std::string(55, '-') << '\n';
    return out;
}
std::ostream &alertTableFooter(std::ostream &out) {
    out << std::string(55, '-') << '\n';
    return out;
}

int main() {
    using namespace DisasterCore::Sensors;
    try {
        UI::line();
        std::cout << UI::CYAN << UI::BOLD << "       ALF-EWG  |  DISASTER EARLY-WARNING CONTROL CENTRE\n" << UI::RESET
                  << UI::DIM << "       Autonomous Landslide & Flash-Flood Early Warning Grid\n"
                  << "       CIC-211 OOP Project | Rashmeet Singh | 09414802725\n" << UI::RESET;
        UI::line();
        std::cout << "  " << UI::GREEN << "[SYSTEM ONLINE]" << UI::RESET
                  << "  " << UI::DIM << "Simulation mode | Sample mountain-region telemetry" << UI::RESET << "\n";

        std::vector<SensorStation> stations;
        stations.emplace_back(101,"Ridge North",Coordinate{32.24,77.19},82,8.5,96,42);
        stations.emplace_back(102,"Valley East",Coordinate{32.27,77.22},68,5.2,71,28);
        stations.emplace_back(103,"River Bend",Coordinate{32.21,77.16},91,10.1,112,67);
        stations.emplace_back(104,"Slope West",Coordinate{32.29,77.12},44,2.1,35,12);
        stations.emplace_back(105,"Bridge Point",Coordinate{32.18,77.25},57,4.8,54,31);

        UI::section("LIVE SENSOR NETWORK");
        std::cout << "  " << std::left << std::setw(8) << "ID" << std::setw(19) << "STATION"
                  << std::setw(13) << "RISK INDEX" << std::setw(14) << "STATUS" << "RISK METER\n"
                  << "  " << std::string(72,'-') << '\n';
        double accumulatedRisk=0.0; int critical=0,high=0,moderate=0,low=0;
        for(const auto &station:stations) {
            double risk=station.hazardIndex();
            std::cout << "  " << std::left << std::setw(8) << station.id() << std::setw(19) << station.name()
                      << std::setw(13) << std::fixed << std::setprecision(1) << risk << std::setw(14) << riskLabel(risk);
            UI::progress(risk); std::cout << '\n'; accumulateTelemetry(accumulatedRisk,risk);
            if(risk>=75) ++critical; else if(risk>=50) ++high; else if(risk>=25) ++moderate; else ++low;
        }
        UI::line('-',76);
        UI::metric("Stations monitored",std::to_string(stations.size()));
        std::ostringstream avg; avg<<std::fixed<<std::setprecision(1)<<accumulatedRisk/stations.size()<<"%";
        UI::metric("Average network risk",avg.str());
        UI::metric("Critical / High zones",std::to_string(critical)+" / "+std::to_string(high));
        UI::metric("Moderate / Low zones",std::to_string(moderate)+" / "+std::to_string(low));
        UI::metric("Active station objects",std::to_string(SensorStation::activeStationCount()));
        TelemetryAuditor::printRawMetrics(stations.front());
        Coordinate reference=stations.front().location(); shiftCoordinate(reference,0.001,-0.002);
        std::cout << "  Corrected reference coordinates: " << reference.latitude << ", " << reference.longitude << "\n";

        UI::section("OOP UNIT I & II | ENCAPSULATION, MEMORY AND OPERATORS");
        TelemetryBuffer buffer(stations.size());
        for(std::size_t i=0;i<stations.size();++i) buffer[i]=stations[i].hazardIndex();
        TelemetryBuffer copiedBuffer=buffer;
        std::cout << "  Deep-copy telemetry buffer: ";
        for(std::size_t i=0;i<copiedBuffer.size();++i) std::cout<<std::fixed<<std::setprecision(1)<<copiedBuffer[i]<<"  ";
        std::cout<<"\n";
        SensorCluster north({stations[0],stations[1]}),south({stations[2],stations[3],stations[4]});
        SensorCluster regional=north+south;
        std::cout<<"  Regional cluster: "<<regional<<"\n  North cluster higher average risk: "<<std::boolalpha<<(north>south)<<'\n';
        std::stringstream clusterStream; clusterStream<<regional;
        std::cout<<"  Stream insertion operator: "<<clusterStream.str()<<'\n';
        SensorCluster importedCluster; std::stringstream importStream("1 900 \"Imported Demo\" 32.30 77.10 60 3.5 45 20");
        importStream>>importedCluster;
        std::cout<<"  Stream extraction imported "<<importedCluster.stations().size()<<" station(s).\n";
        EarlyWarningSiren siren(1);

        UI::section("OOP UNIT III | INHERITANCE AND POLYMORPHISM");
        AutonomousHybridProbe probe(501,83.5); BaseSensorNode *polymorphicNode=&probe;
        probe.describe();
        std::cout<<"  Runtime polymorphism risk: "<<polymorphicNode->readTelemetry()
                 <<" | threshold level: "<<polymorphicNode->evaluateThreshold()<<'\n';

        UI::section("OOP UNIT IV | PRIORITY DISPATCH AND INCIDENT LOG");
        std::sort(stations.begin(),stations.end(),HighestRiskFirst{});
        std::map<int,double> zoneRisk;
        std::for_each(stations.begin(),stations.end(),[&zoneRisk](const SensorStation&s){zoneRisk[s.id()]=s.hazardIndex();});
        std::vector<std::pair<int,double>> dispatch(zoneRisk.begin(),zoneRisk.end());
        std::sort(dispatch.begin(),dispatch.end(),RiskDescending{});
        std::cout<<"  "<<std::left<<std::setw(14)<<"STATION ID"<<std::setw(14)<<"RISK"<<std::setw(14)<<"ALERT LEVEL"<<"CLASSIFICATION\n"
                 <<"  "<<std::string(55,'-')<<'\n';
        for(const auto &entry:dispatch) {
            int level=alertLevel(entry.second);
            std::cout<<"  "<<std::left<<std::setw(14)<<entry.first<<std::setw(14)<<std::fixed<<std::setprecision(2)<<entry.second
                     <<std::setw(14)<<level<<riskLabel(entry.second)<<'\n';
            if(level>0) siren.trigger(level);
        }
        std::cout<<"  "<<std::string(55,'-')<<'\n';
        UI::metric("Active warning sirens",std::to_string(EarlyWarningSiren::activeCount()));
        UI::metric("Network emergency level",std::to_string(EarlyWarningSiren::networkAlertLevel()));
        IncidentLogger logger("incidents.bin"); const std::int64_t now=1795640000;
        for(const auto &entry:dispatch) { int level=alertLevel(entry.second); if(level>0) logger.append(DisasterCore::Alerts::AlertRecord{entry.first,level,entry.second,now}); }
        const auto saved=logger.readAll(); UI::metric("Verified incident records",std::to_string(saved.size())+" saved to incidents.bin");
        for(const auto&r:saved) std::cout<<"    "<<UI::DIM<<"Station "<<r.stationId<<" | level "<<r.level<<" | risk "<<r.risk<<UI::RESET<<'\n';

        UI::section("SYSTEM DIAGNOSTICS");
        try { (void)alertLevel(125.0); }
        catch(const ThresholdOverflowException&e) { std::cout<<"  "<<UI::GREEN<<"[PASS]"<<UI::RESET<<" Exception safely caught: "<<e.what()<<'\n'; }
        std::cout<<"\n"<<UI::GREEN<<UI::BOLD<<"  [SIMULATION COMPLETE] All monitoring and logging checks passed."<<UI::RESET<<'\n';
        UI::line();
    } catch (const SensorFailureException &e) {
        std::cerr << "Sensor/logging failure: " << e.what() << '\n'; return 2;
    } catch (const std::exception &e) {
        std::cerr << "Application error: " << e.what() << '\n'; return 1;
    }
    return 0;
}
