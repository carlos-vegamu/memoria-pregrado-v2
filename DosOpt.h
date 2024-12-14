#pragma once
#include <iostream>
#include <vector>
#include <random>
#include "Trip.h"
#include "ProblemInstance.h"
#include "Route.h"
#include "Solution.h"

using namespace std;

class DosOpt {
public:
    DosOpt();
    ~DosOpt();
    
    void deleteOptions(vector<Route *> options);        
    Route * createNewRoute(int node, int pos, Route *route, Solution *solution);
    Route * getBestOption(Solution *solution, Route *route);
    void movement(Solution *solution, Route *route);
    void neigborhood(Solution *solution, Route * route, int route_index);

    float evaluate_change(Solution *solution, Route *route, int index1, int index2);


    Route * getAnyOption(Solution *solution, Route *route);
    void perturbation(Solution *solution, Route *route);
    
};
