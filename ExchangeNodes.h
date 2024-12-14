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

class ExchangeNodes {
    Shift *shift = new Shift();
    
public:
    ExchangeNodes();
    ~ExchangeNodes();

    Route *createNewRoute(int node, int pos, Route *route, Solution * solution);
    //bool movement(Solution *solution, Route *route1, Route *route2, int size);
    bool movement(Solution *solution, Route * route1, Route *route2, int size, int index1, int index2);
    void neigborhood(Solution *solution, Route * route1, Route *route2, int route_index1, int route_index2);
    //bool neigborhood(Solution *solution, Route* route1, Route* route2, int size);
    bool perturbation(Solution *solution, Route* route1, Route* route2, int size);
};
