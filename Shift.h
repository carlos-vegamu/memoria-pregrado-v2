#pragma once
#include <iostream>
#include <vector>
#include <random>
#include "Trip.h"
#include "ProblemInstance.h"
#include "Route.h"
#include "Solution.h"

using namespace std;

class Shift {
public:
    Shift();
    ~Shift();
    
//     void deleteOptions(vector<Route *> options);
    Route * getBestShift(Route *routep, Solution *solution, int index, int size);
//     Route * createNewRoute(int node, int pos, Route *route, Solution *solution);
    void movement(Solution *solution);

};
