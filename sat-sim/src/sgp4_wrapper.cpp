#include "sgp4_wrapper.hpp"
#include <SGP4.h>
#include <Tle.h>
#include <cmath>
#include <sstream>

static double deg(double r){ return r * 180.0 / M_PI; }

std::vector<Frame> propagate_from_tle(const std::string &line1, const std::string &line2,
                                      double duration_s, double step_s){
    
    try {
        // Parse TLE lines into Tle object (library expects title, line1, line2)
        // We don't have title from input, use empty string
        libsgp4::Tle tle("", line1, line2);
        
        // Initialize SGP4 model with parsed TLE
        libsgp4::SGP4 sgp4(tle);
        
        int steps = std::max(1, int(duration_s / step_s) + 1);
        std::vector<Frame> frames;
        frames.reserve(steps);

        for(int i = 0; i < steps; i++){
            double t_min = (i * step_s) / 60.0; // SGP4 uses minutes since epoch
            
            try {
                // Propagate to time t_min
                libsgp4::Eci eci = sgp4.FindPosition(t_min);
                
                // Get position in km
                double x = eci.Position().x;
                double y = eci.Position().y;
                double z = eci.Position().z;
                
                double r = std::sqrt(x*x + y*y + z*z);
                
                // Convert ECI to geodetic coordinates
                // Simple approximation: compute lat from z, lon from x/y with GMST correction
                double lat = std::asin(z / r);
                
                // Approximate GMST (Greenwich Mean Sidereal Time)
                double t_days = t_min / 1440.0; // convert minutes to days
                double gmst_deg = fmod(280.46061837 + 360.98564736629 * t_days, 360.0);
                
                double lon_deg = deg(std::atan2(y, x)) - gmst_deg;
                while(lon_deg < -180) lon_deg += 360;
                while(lon_deg > 180) lon_deg -= 360;
                
                double alt = r - 6371.0; // approximate Earth radius
                
                frames.push_back({i * step_s, {deg(lat), lon_deg, alt}});
            } catch (...) {
                // skip failed propagations
                continue;
            }
        }
        
        return frames;
        
    } catch (...) {
        // If parsing fails, return empty
        return {};
    }
}
