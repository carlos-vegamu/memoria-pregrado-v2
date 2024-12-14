#pragma once
#include <iostream>
#include <vector>
#include <random>
#include "Trip.h"
#include "ProblemInstance.h"
#include "Route.h"
#include "Solution.h"
#include "Shift.h"

using namespace std;

class OROpt {
    Shift *shift = new Shift();

public:
    OROpt();
    ~OROpt();
    
    void deleteOptions(vector<Route *> options);
    Route * getBestOption(Route *route, Solution *solution);
    Route * createNewRoute(int node, int pos, Route *route, Solution *solution);
    bool movement(Solution *solution, Route*, Route*, int, int, int);
    void neigborhood(Solution *solution, Route * route1, Route *route2, int route_index1, int route_index2);

};
