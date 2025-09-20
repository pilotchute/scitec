#include <fstream>
#include <iostream>
#include <ranges>
#include <set>
#include <sstream>
#include <utility>
#include <vector>
#include <cmath>
#include <iomanip>
#include <print>


class TelemetryPoint
{
public:
    std::vector<double> data;

    TelemetryPoint(std::vector<double> data)
    {
        this->data = std::move(data);
    }

    TelemetryPoint()
    {
        //empty constructor
    }

    bool operator<(const TelemetryPoint& other) const
    {
        return this->data[0] < other.data[0];
    }

    void print()
    {
        std::cout << std::setprecision(32) << this->data[0] << " " << this->data[1] << " " << this->
            data[2] << " " << this->data[3] << std::endl;
    }
};

class TelemetrySet
{
public:
    std::set<TelemetryPoint> points; // chosing to use sets here because of the faster lookup later

    TelemetrySet(std::set<TelemetryPoint> points)
    {
        this->points = std::move(points);
    }

    TelemetrySet()
    {
        //empty constructor
    }

    void print()
    {
        for (TelemetryPoint point : points)
        {
            point.print();
        }
    }

    //*/ // Implement linear interpolation here
    TelemetryPoint get(const double& time)
    {
        TelemetryPoint returnpoint;
        returnpoint.data = {time, 0, 0, 0}; // we only need data[0] populated for sort
        auto [begin,end] = this->points.equal_range(returnpoint);
        *begin--; // set has no duplicates, so we move begin backwards
        TelemetryPoint point1 = *begin;
        TelemetryPoint point2 = *end;

        double split1 = (point2.data[0] - returnpoint.data[0]) / (point2.data[0] - point1.data[0]);
        double split2 = (returnpoint.data[0] - point1.data[0]) / (point2.data[0] - point1.data[0]);
        returnpoint.data = {
            time,
            split1 * point1.data[1] + split2 * point2.data[1],
            split1 * point1.data[2] + split2 * point2.data[2],
            split1 * point1.data[3] + split2 * point2.data[3],
        };
        returnpoint.print();
        return returnpoint;
    }
};

//*/ // grant us the serenity to implement a csv parser in cpp.
TelemetrySet ProcessFileContents(const std::string& filename)
{
    std::ifstream scitecdata(filename);
    std::string line;
    std::vector<std::vector<std::string>> contents;
    while (getline(scitecdata, line))
    {
        std::stringstream ss(line);
        std::vector<std::string> values;
        while (ss.good())
        {
            std::string value;
            getline(ss, value, ',');
            values.push_back(value);
        }
        contents.push_back(values);
    }
    TelemetrySet LLA;
    for (const std::vector<std::string>& values : contents)
    {
        TelemetryPoint point;
        point.data = {
            std::stod(values[0]),
            std::stod(values[1]),
            std::stod(values[2]),
            std::stod(values[3]),
        };
        LLA.points.insert(point);
    }
    return LLA;
}

//*/ // the csv file is parsed into handly little objects, and we have mostly stayed calm.

//*/ // N varies by latitude, so we need a function for it to use later
static double a = 6378137;
static double a2 = a * a;
static double b = 6356752.31424518;
static double b2 = b * b;
static double e2 = (a2 - b2) / a2;

static double N(double lat)
{
    double N = a / std::sqrt(1 - e2 * std::pow(std::sin(lat), 2));
    return N;
}


//*/ // we convert point by point to
TelemetrySet LLAtoECEF(const TelemetrySet& LLA)
{
    TelemetrySet ECEF;
    for (TelemetryPoint llapoint : LLA.points)
    {
        TelemetryPoint ecefpoint;
        double tau = 4 * std::acos(0); // sneaky trig
        double dtor = tau / 360; // tau is twice as good as pi
        double phi = llapoint.data[1] * dtor;
        double lam = llapoint.data[2] * dtor;
        double h = llapoint.data[3];

        ecefpoint.data = {
            llapoint.data[0], //time
            (N(phi) + h) * std::cos(phi) * std::cos(lam), //X
            (N(phi) + h) * std::cos(phi) * std::sin(lam), //y
            ((b2 / a2) * N(phi) + h) * std::sin(phi), //z
        };
        ECEF.points.insert(ecefpoint);
    }

    return ECEF;
}

TelemetrySet ECEFtoECEF_VEL(const TelemetrySet& ECEF)
{
    TelemetrySet ECEF_VEL;
    bool first = true;
    TelemetryPoint previous;
    for (TelemetryPoint ecefpos : ECEF.points)
    {
        TelemetryPoint ecefvel;
        if (first)
        {
            first = false;
            ecefvel.data = {ecefpos.data[0], 0, 0, 0};
            // challenge instuctrusions ask for these to be zero
        }
        else
        {
            double dt = ecefpos.data[0] - previous.data[0]; //dt in seconds
            ecefvel.data = {
                ecefpos.data[0],
                (ecefpos.data[1] - previous.data[1]) / dt,
                (ecefpos.data[2] - previous.data[2]) / dt,
                (ecefpos.data[3] - previous.data[3]) / dt,
            };
        }
        ECEF_VEL.points.insert(ecefvel);
        previous = ecefpos;
    }
    return ECEF_VEL;
}

TelemetrySet ECEFtoECEF_VEL_IMP(const TelemetrySet& ECEF)
{
    TelemetrySet ECEF_VEL_IMP;
    bool first = true;
    TelemetryPoint previous;
    for (TelemetryPoint ecefpos : ECEF.points)
    {
        TelemetryPoint ecefvel;
        if (first)
        {
            first = false;
        }
        else
        {
            // velocity is the average between two points, put the velocity data at times between the points.
            double dt = ecefpos.data[0] - previous.data[0]; //dt in seconds
            ecefvel.data = {
                (ecefpos.data[0] + previous.data[0]) / 2,
                (ecefpos.data[1] - previous.data[1]) / dt,
                (ecefpos.data[2] - previous.data[2]) / dt,
                (ecefpos.data[3] - previous.data[3]) / dt,
            };
            ECEF_VEL_IMP.points.insert(ecefvel);
        }
        previous = ecefpos;
    }
    return ECEF_VEL_IMP;
}

int main()
{
    TelemetrySet LLA = ProcessFileContents("SciTec_code_problem_data.csv");
    TelemetrySet ECEF = LLAtoECEF(LLA);
    TelemetrySet ECEF_VEL = ECEFtoECEF_VEL(ECEF);
    TelemetrySet ECEF_VEL_IMP = ECEFtoECEF_VEL_IMP(ECEF);

    std::printf("\nAssigned version, see readme.txt\n");
    ECEF_VEL.get(1532334000);
    ECEF_VEL.get(1532335268);
    std::printf("\nImproved version, see readme.txt\n");
    ECEF_VEL_IMP.get(1532334000);
    ECEF_VEL_IMP.get(1532335268);
    return 0;
}
