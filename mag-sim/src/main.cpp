#include <iostream>
#include <nlohmann/json.hpp>
#include <httplib.h>
#include <cmath>
using json=nlohmann::json;

const double M_dipole=7.94e22;
double deg2rad(double d){return d*M_PI/180.0;}

json compute(const json& req){
    json frames=req["frames"];
    for(auto &f:frames){
        double lat=f["geo"]["lat_deg"], alt=f["geo"]["alt_km"];
        double r=6371.0+alt, phi=deg2rad(lat);
        double Br=-2.0*M_dipole/pow(r*1e3,3)*cos(phi);
        double Btheta=-M_dipole/pow(r*1e3,3)*sin(phi);
        double Bx=Br*cos(phi)-Btheta*sin(phi), By=0.0, Bz=Br*sin(phi)+Btheta*cos(phi);
        double x_nT=Bx*1e9, y_nT=By*1e9, z_nT=Bz*1e9;
        double f_nT=sqrt(x_nT*x_nT+y_nT*y_nT+z_nT*z_nT);
        f["mag"]={{"x_nT",x_nT},{"y_nT",y_nT},{"z_nT",z_nT},{"f_nT",f_nT}};
    }
    json out=req; out["frames"]=frames; out["meta"]["mag_model"]="dipole_simple";
    return out;
}

int main(){
    httplib::Server svr;
    svr.Post("/compute",[](const httplib::Request& r, httplib::Response& res){
        try{
            json req=json::parse(r.body);
            json out=compute(req);
            res.set_content(out.dump(2),"application/json");
        }catch(std::exception &e){
            res.status=400; res.set_content(std::string("{\"error\":\"")+e.what()+"\"}","application/json");
        }
    });
    std::cout<<"mag-sim listening on 8082\n";
    svr.listen("0.0.0.0",8082);
}