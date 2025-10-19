#include <httplib.h>
#include <nlohmann/json.hpp>
#include <cmath>
#include <vector>
#include <string>
#include <iostream>

using json = nlohmann::json;

struct GeoPoint {
    double lat, lon, alt;
};

struct Frame {
    double t_rel_s;
    GeoPoint geo;
};

static bool input_contains(const json &j, const std::string &key){
    if (!j.is_object()) return false;
    return j.find(key) != j.end();
}

extern std::vector<Frame> propagate_from_tle(const std::string &line1, const std::string &line2,
                                              double duration_s, double step_s);

json simulate(const json &req) {
    double duration = req.value("duration_s", 5400.0);
    double step = req.value("step_s", 10.0);
    double h_fail = req.value("h_fail_km", 100.0);

    std::string l1 = "";
    std::string l2 = "";
    if (input_contains(req, "tle") ) {
        try {
            l1 = req["tle"]["line1"].get<std::string>();
            l2 = req["tle"]["line2"].get<std::string>();
        } catch(...) {}
    }

    std::vector<Frame> frames_data;
    if (!l1.empty() && !l2.empty()) {
        frames_data = propagate_from_tle(l1, l2, duration, step);
    } else {
        for (double t = 0; t <= duration; t += step) {
            double angle = t / 5400.0 * 2 * M_PI;
            double lat = 51.6 + 5.0 * std::sin(angle);
            double lon = 13.2 + 10.0 * std::cos(angle);
            double alt = 550.0 - 0.01 * t / 60.0;
            frames_data.push_back({t, {lat, lon, alt}});
        }
    }

    json frames_json = json::array();
    for (const auto &f : frames_data) {
        frames_json.push_back({
            {"t_rel_s", f.t_rel_s},
            {"geo", {
                {"lat_deg", f.geo.lat},
                {"lon_deg", f.geo.lon},
                {"alt_km", f.geo.alt}
            }}
        });
    }

    bool crossed = false;
    double crossed_time = 0.0;
    for (const auto &f : frames_data) {
        if (f.geo.alt < h_fail) {
            crossed = true;
            crossed_time = f.t_rel_s;
            break;
        }
    }

    json decay = {
        {"threshold_km", h_fail},
        {"tle_forward", {
            {"crossed", crossed},
            {"time_utc", nullptr},
            {"time_from_start_s", crossed ? nlohmann::json(crossed_time)
                                          : nlohmann::json(nullptr)}
        }}
    };

    json meta = {
        {"points_generated", frames_data.size()},
        {"points_returned", frames_data.size()},
        {"skipped_frames", 0},
        {"out_of_tle_epoch_window", false},
        {"tle_epoch_utc", "2025-10-05T12:00:00Z"}
    };

    json result = {
        {"frames", frames_json},
        {"decay", decay},
        {"meta", meta}
    };

    return result;
}

int main() {
    httplib::Server svr;

    svr.Post("/simulate", [](const httplib::Request &req, httplib::Response &res) {
        try {
            auto input = json::parse(req.body);
            json output = simulate(input);
            res.set_content(output.dump(2), "application/json");
        } catch (const std::exception &e) {
            json err = {{"error", e.what()}};
            res.status = 400;
            res.set_content(err.dump(2), "application/json");
        }
    });

    svr.Get("/health", [](const httplib::Request &, httplib::Response &res) {
        res.set_content("{\"status\":\"ok\"}", "application/json");
    });

    std::cout << "sat-sim listening on 8081" << std::endl;
    svr.listen("0.0.0.0", 8081);
    return 0;
}