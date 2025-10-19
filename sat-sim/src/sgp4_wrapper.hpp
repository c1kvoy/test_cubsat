#pragma once
#include <vector>
#include <string>

struct GeoPoint {
    double lat_deg;
    double lon_deg;
    double alt_km;
};

struct Frame {
    double t_rel_s;
    GeoPoint geo;
};

// Propagate from TLE lines using a simple circular-motion fallback.
// This is a clear integration point for a future SGP4 library.
// Parameters:
//  - line1, line2: TLE lines (line2 may contain mean motion)
//  - duration_s, step_s: propagation window
// Returns vector of Frame (lat, lon, alt). Currently uses crude circular approx when SGP4 not present.
std::vector<Frame> propagate_from_tle(const std::string &line1, const std::string &line2,
                                      double duration_s, double step_s);
