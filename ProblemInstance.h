#pragma once
#include <iostream>
#include <vector>
#include "Node.h"
#include "Truck.h"

using namespace std;

class ProblemInstance {
public:
    float **distances;
    vector<int> qualities;
    vector<float> values;
    vector<int> quotas;
    
    Plant * plant;
    vector<Farm *> farms;
    vector<Truck *> trucks;

public:
    explicit ProblemInstance(int totalNodes);
    ~ProblemInstance();
    Node* getNode(int id);
    bool isAFarm(int id);
    
    int getNumberOfNodes();
    int getNumberOfQualities();
    int getNumberOfTrucks();
    int getProblemSize();
    void addPlant(Plant *plant);
    void addFarm(Farm *farm);

    void addTruck(Truck *truck);
    void addQuality(int demand);
    void addValue(float value);
    void addQuota(int quota);
    void setDistance(int row, int col, float distance);

    float getDistance(int initialNode, int finalNode); //calculateDistance

    void sortFarms();

    void printAll();
};
