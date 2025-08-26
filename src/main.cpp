#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

struct Config {
    int samples = 20;
    double interval = 0.1;   // seconds
    double min_temp = 20.0;
    double max_temp = 35.0;
    double alert_low = 21.0;
    double alert_high = 33.0;
    double drift = 0.02;     // degC per reading
    double noise_std = 1.0;  // Gaussian std dev
    bool show = false;       // no GUI in C++ version, placeholder
    bool seeded = false;
    unsigned int seed = 0;
};

void print_help() {
    std::cout << "Simulated Temperature Sensor Monitor (C++)\n\n"
              << "Usage:\n"
              << "  temp_monitor [--samples N] [--interval SEC] [--min-temp C] [--max-temp C]\n"
              << "               [--alert-low C] [--alert-high C] [--drift C] [--noise STD]\n"
              << "               [--seed SEED]\n\n"
              << "Defaults: samples=20 interval=0.1 min=20 max=35 alert=[21,33] drift=0.02 noise=1.0\n";
}

bool parse_args(int argc, char** argv, Config& cfg) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        auto need = [&](const std::string& name)->std::string {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for " << name << "\n";
                exit(1);
            }
            return std::string(argv[++i]);
        };

        if (arg == "-h" || arg == "--help") { print_help(); exit(0); }
        else if (arg == "--samples") cfg.samples = std::stoi(need(arg));
        else if (arg == "--interval") cfg.interval = std::stod(need(arg));
        else if (arg == "--min-temp") cfg.min_temp = std::stod(need(arg));
        else if (arg == "--max-temp") cfg.max_temp = std::stod(need(arg));
        else if (arg == "--alert-low") cfg.alert_low = std::stod(need(arg));
        else if (arg == "--alert-high") cfg.alert_high = std::stod(need(arg));
        else if (arg == "--drift") cfg.drift = std::stod(need(arg));
        else if (arg == "--noise") cfg.noise_std = std::stod(need(arg));
        else if (arg == "--seed") { cfg.seeded = true; cfg.seed = (unsigned) std::stoul(need(arg)); }
        else {
            std::cerr << "Unknown argument: " << arg << "\n";
            return false;
        }
    }
    return true;
}

double round2(double x) { return std::round(x * 100.0) / 100.0; }

double simulate_temp(double base, double drift, double noise_std,
                     int step, std::mt19937& rng) {
    std::normal_distribution<double> gauss(0.0, noise_std);
    double trend = base + drift * step;
    return round2(trend + gauss(rng));
}

std::string iso_now() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

void ensure_dirs() {
    std::filesystem::create_directories("data");
    std::filesystem::create_directories("images");
}

void save_svg(const std::vector<double>& readings, const Config& cfg,
              const std::string& path) {
    const int W = 1000, H = 400;
    const int L = 70, R = 30, T = 40, B = 60;
    auto X0 = L, Y0 = H - B;
    auto plotW = W - L - R, plotH = H - T - B;

    double minY = std::min(cfg.min_temp, *std::min_element(readings.begin(), readings.end()));
    double maxY = std::max(cfg.max_temp, *std::max_element(readings.begin(), readings.end()));
    if (maxY - minY < 1.0) { maxY += 0.5; minY -= 0.5; }
    auto yToSvg = [&](double y){
        double t = (y - minY) / (maxY - minY);
        return (int)std::round((H - B) - t * plotH);
    };
    auto xToSvg = [&](int i){
        if (readings.size() == 1) return X0;
        double t = (double)i / (double)(readings.size() - 1);
        return (int)std::round(L + t * plotW);
    };

    std::ofstream out(path);
    out << "<svg xmlns='http://www.w3.org/2000/svg' width='"<<W<<"' height='"<<H<<"'>\n";
    out << "<rect width='100%' height='100%' fill='white'/>\n";
    // axes
    out << "<line x1='"<<L<<"' y1='"<<T<<"' x2='"<<L<<"' y2='"<<H-B<<"' stroke='black' stroke-width='1'/>\n";
    out << "<line x1='"<<L<<"' y1='"<<H-B<<"' x2='"<<W-R<<"' y2='"<<H-B<<"' stroke='black' stroke-width='1'/>\n";
    // grid + labels (5 ticks)
    out << "<g font-family='monospace' font-size='12' fill='black'>\n";
    for (int k=0;k<=5;++k){
        double val = minY + (maxY-minY)*k/5.0;
        int y = yToSvg(val);
        out << "<line x1='"<<L<<"' y1='"<<y<<"' x2='"<<W-R<<"' y2='"<<y<<"' stroke='#ddd'/>\n";
        out << "<text x='"<<L-60<<"' y='"<<y+4<<"'>"<<std::fixed<<std::setprecision(1)<<val<<" C</text>\n";
    }
    out << "<text x='"<<W/2-120<<"' y='22' font-size='18'>Simulated Temperature Sensor Monitor</text>\n";
    out << "</g>\n";
    // alert band
    int yA = yToSvg(cfg.alert_high);
    int yB = yToSvg(cfg.alert_low);
    int bandY = std::min(yA,yB);
    int bandH = std::abs(yA-yB);
    out << "<rect x='"<<L<<"' y='"<<bandY<<"' width='"<<plotW<<"' height='"<<bandH<<"' fill='orange' opacity='0.2'/>\n";

    // polyline
    out << "<polyline fill='none' stroke='steelblue' stroke-width='2' points='";
    for (size_t i=0;i<readings.size();++i){
        out << xToSvg((int)i) << "," << yToSvg(readings[i]);
        if (i+1<readings.size()) out << " ";
    }
    out << "'/>\n";
    // points
    for (size_t i=0;i<readings.size();++i){
        out << "<circle cx='"<<xToSvg((int)i)<<"' cy='"<<yToSvg(readings[i])<<"' r='3' fill='steelblue'/>\n";
    }
    out << "</svg>\n";
}

int main(int argc, char** argv) {
    Config cfg;
    if (!parse_args(argc, argv, cfg)) {
        print_help();
        return 1;
    }
    ensure_dirs();

    // RNG
    std::mt19937 rng;
    if (cfg.seeded) rng.seed(cfg.seed);
    else {
        std::random_device rd;
        rng.seed(rd());
    }

    const double base = (cfg.min_temp + cfg.max_temp) / 2.0;
    std::ofstream csv("data/readings.csv");
    csv << "index,timestamp_iso,temperature_c\n";

    std::vector<double> readings;
    readings.reserve(cfg.samples);

    std::cout << "[INFO] Starting monitor: samples="<<cfg.samples
              << " interval="<<cfg.interval<<"s bounds=("<<cfg.min_temp<<","<<cfg.max_temp
              << ") degC alerts=("<<cfg.alert_low<<","<<cfg.alert_high<<") degC\n";

    auto start = std::chrono::steady_clock::now();
    for (int i=0; i<cfg.samples; ++i) {
        double temp = simulate_temp(base, cfg.drift, cfg.noise_std, i, rng);
        readings.push_back(temp);

        std::string tiso = iso_now();
        csv << i << "," << tiso << "," << std::fixed << std::setprecision(2) << temp << "\n";

        std::string status = (temp < cfg.alert_low || temp > cfg.alert_high) ? "ALERT" : "OK";
        std::cout << "["<<std::setw(3)<<std::setfill('0')<<i<<"] " << tiso
                  << "  temp="<<std::setw(5)<<std::setfill(' ')<<std::fixed<<std::setprecision(2)
                  << temp << " C  status=" << status << "\n";

        if (i < cfg.samples - 1) {
            auto target = start + std::chrono::duration<double>( (i+1) * cfg.interval );
            std::this_thread::sleep_until(target);
        }
    }
    csv.close();

    save_svg(readings, cfg, "images/temperature_plot.svg");
    std::cout << "[INFO] CSV saved -> data/readings.csv\n";
    std::cout << "[INFO] Plot saved -> images/temperature_plot.svg\n";
    return 0;
}
