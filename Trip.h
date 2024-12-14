#pragma once
#include "Node.h"
#include <iostream>
#include <vector>
#include <memory>

using namespace std;

class Trip {
public:
    int routeId;
    int initialNode;
    int finalNode;
    float distance;
    int production;
    int type;
    int cells;
    float benefit;
    

public:
    Trip(int routeId, int initialNode, int finalNode, float distance, int production, int type, int cells, float benefit);
    ~Trip();
    Trip(const Trip &trip);
    void setBenefit(double benefit);
    void printAll();
};

bool sortByDistance(const Trip *t1, const Trip *t2);
bool sortByConcentratedCells(const Trip *t1, const Trip *t2);
