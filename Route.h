#pragma once
#include "Truck.h"
#include "Trip.h"
#include "ProblemInstance.h"
#include <vector>
#include <iostream>

using namespace std;

class Route {
public:
    int id;
    Truck *truck;
    vector<Trip *> trips;
    int remainingCapacity;
    int type;
    int cType; //Tipo critico para mezcla
    int concentratedCells;
    float distance;
    float benefit;
    bool toSearch;

public:
    Route(int id, Truck *truck, int type);
    ~Route();
    Route(const Route &route);

    int getId();
    int getTypeIndex();
    int getType();
    int getCriticalType();
    int computeType(ProblemInstance *problemInstance);
    float computeBenefit(ProblemInstance *problemInstance, float kilometerCost);
    
    void resetRouteType();
    void resetRoute(const Route &r2);
    bool fitsInRoute(int production);
    void printAll();

};

bool sortByBenefit(const Route *r1, const Route *r2);
