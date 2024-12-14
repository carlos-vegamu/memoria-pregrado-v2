#pragma once
#include <iostream>
#include <vector>
#include <random>
#include "Trip.h"
#include "ProblemInstance.h"
#include "Route.h"
#include "Solution.h"

using namespace std;

class Construction{
public:
    float alpha;
    int totalProduction;
    vector<Trip *> neighborhood;

    int currentNode;
    Route *currentRoute;
    bool construct;

public:
    explicit Construction(float alpha, Solution *solution, ProblemInstance *problemInstance);
    ~Construction();
    
    void setNeighborhood(Solution *solution, bool repairing, ProblemInstance *problemInstance);
    void setTotalProduction();

    void deleteNeighborhood();
    vector<Trip *> getOptions(Solution *solution, ProblemInstance *problemInstance);
    Trip *roulette(Solution *solution);
    bool selectAndAddNewTrip(Solution *solution, ProblemInstance *problemInstance, Route *route);
    void addBackToPlant(Solution *solution, ProblemInstance *problemInstance, Route *route);

    int feasibleSolution(Solution *solution, ProblemInstance *problemInstance);
    void updateIds(vector<Route *> routes);

};
