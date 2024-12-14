#pragma once
#include <iostream>
#include <fstream>
#include <random>
#include <numeric>
#include <vector>
#include <set>
#include "Truck.h"
#include "Node.h"
#include "ProblemInstance.h"
#include "Route.h"

#define TyposRestringidos 0
#define Todos 0 //Todos=1 significa que se prohibe cualquier mezcla, si Todos=0 significa que se prohibe solo la mezcla entre A y C
using namespace std;

class Solution {
public:
    vector<int> recollected; //x type nodo
    vector<int> unsatisfiedDemand;

    vector<Truck *> unusedTrucks;
    vector<int> unvisitedFarms;
    vector<int> farmsXQuality;

    vector<Route *> routes;

    ProblemInstance *problemInstance;

    int plant = 0;
    float kilometerCost;
    unsigned int seed;


public:
    explicit Solution(ProblemInstance *problemInstance, unsigned int seed);
    ~Solution();
    Solution(const Solution &s2);

    float random_number(float min, float max);
    int random_int_number(int min, int max);

    void changeDemands(float PD);

    Route * stepUpdateSolution(Trip *trip, Route *route, ProblemInstance *problemInstance);
    void updateSolution(Trip *trip, Route *route);
    void updateSolution2(Trip *trip, Route *route);
    void resetSolution(const Solution &s2);
    void updateDemands(int currentTypeIndex, int currentNode, Route *currentRoute, int production, bool repairing);

    void addTruck(Truck *truck);
    void addFarm(int farm);

    bool addRoute(int type);
    void addTrip(Trip *trip, Route *route);
    void addBackToPlant(int i, int currentNode, Route *currentRoute, bool pos, bool repairing, int type);

    void insertTrip(Route *route, int index, int node, int type, int cells);
    Trip * newTrip(int node1, int node2, Route *route, int type, int cells);
    Route * newRoute(int since, int cp, int to, Route *route, int index, int totalProduction);
    void replaceInSolution(Route *newRoute);
    
    void updateCriticalType(Route *route);
    
    bool isFeasible(int farm, Route *route, int index);
    
    vector<Route *> getUnfilledRoutes();
    vector<Route *> getRoutes();
    int getNumberOfUnavailableRoutes();

    int getUnvisitedFarms(int type);

    int getCurrentNode();
    Truck *getNextTruck();
    float getTotalBenefit();
    char getType(int i);

    void removeTruck(Truck *truck);
    void removeNode(int node);
    void removeTrip(int tripIndex, Route *route);
    void deleteRoutes();
    void clearRoutes();

    void unvisitFarm(int farm);
    void visitFarm(int farm);
    bool routeVisitsAtLeastOneFarm(Route *route);
    bool routeVisitsMoreThanOneFarm(Route *route);
    
    float calculateBenefit(Trip *trip);

    void printSolution();
    void printSolution2(int j, clock_t t0, clock_t tBest, int current_mov);
    void check();
    void alwayscheck();

};
