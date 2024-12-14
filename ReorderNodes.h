#pragma once
#include <iostream>
#include <vector>
#include <random>
#include "Trip.h"
#include "ProblemInstance.h"
#include "Route.h"
#include "Solution.h"

using namespace std;

class ReorderNodes {
public:
    float bestDistance;
    float bestBenefit;
    int bestIndex;
    int node;
    int randomIterations;


public:
    ReorderNodes();
    ~ReorderNodes();
    
    //void removeTrip(int tripIndex, Route *route, Solution *solution);
    void deleteOptions(vector<Route *> options);
    
    Route * createNewRoute(int node, int pos, Route *route, Solution *solution);
    Route * createNewRouteNew(int node, int pos, Route *route, Solution *solution);
    Route * getBestOption(Solution *solution, Route *route, int index);
    void movement(Solution *solution, Route *route);

    Route * getAnyOption(Solution *solution, Route *route);
    void perturbation(Solution *solution, Route *route);
    void neigborhood(Solution *solution, Route * route, int route_index);


};
