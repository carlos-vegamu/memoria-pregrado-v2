#include "ProblemInstance.h"
#include <algorithm>

ProblemInstance::ProblemInstance(int totalNodes){
    this->distances = new float *[totalNodes];
    for (int i = 0; i < totalNodes; ++i){
        this->distances[i] = new float[totalNodes];
    }
}

ProblemInstance::~ProblemInstance(){
    //cout << "Deleting Problem Instance" << endl;

    for (int i = 0; i < this->getNumberOfNodes(); ++i){
        delete[] this->distances[i];
    }
    delete[] distances;

    for (Truck *truck: this->trucks){
        delete truck;
    }
    this->trucks.clear();
    this->trucks.shrink_to_fit();

    for (Farm *farm: this->farms){
        delete farm;
    }
    this->farms.clear();
    this->farms.shrink_to_fit();

    this->qualities.clear();
    this->qualities.shrink_to_fit();
    
    this->values.clear();
    this->values.shrink_to_fit();
    
    this->quotas.clear();
    this->quotas.shrink_to_fit();
    
}

int ProblemInstance::getNumberOfNodes(){
    return (int)(this->farms.size()) ; 
}

Node* ProblemInstance::getNode(int id){
    if(this->plant->getId() == id)
        return this->plant;
    
    for (Farm *farm: this->farms){
        if (farm->getId() == id)
            return (Node*)farm;
    }
}

int ProblemInstance::getNumberOfQualities(){
    return (int)this->qualities.size(); 
}

int ProblemInstance::getNumberOfTrucks(){
    return this->trucks.size();
}

int ProblemInstance::getProblemSize(){
    return (this->getNumberOfNodes() * this->getNumberOfTrucks());
}

void ProblemInstance::addPlant(Plant *plant){
    this->plant = plant; 
}

void ProblemInstance::addFarm(Farm *farm){
    this->farms.push_back(farm); 
}

void ProblemInstance::addTruck(Truck *truck){
    this->trucks.push_back(truck); 
}

void ProblemInstance::addQuality(int demand){
    this->qualities.push_back(demand); 
}

void ProblemInstance::addValue(float value){
    this->values.push_back(value); 
}

void ProblemInstance::addQuota(int quota){
    this->quotas.push_back(quota); 
}

void ProblemInstance::setDistance(int row, int col, float distance) {
    //cout << row << ", " << col << ": " << distance << endl;
    this->distances[row][col] = distance; 
}

float ProblemInstance::getDistance(int initialNode, int finalNode) {
    return this->distances[initialNode][finalNode];
}

void ProblemInstance::sortFarms() {
    sort(farms.begin(), farms.end(), sortByType);
}

void ProblemInstance::printAll(){
    cout << endl;
    cout << "**Problem Instance**" << endl;
    for(double v: this->values){
        cout << "Value: " << v << endl;
    }
    for(int q: this->quotas){
        cout << "Quota: " << q << endl;
    }

    this->plant->printAll();
    
    for(Farm *f: this->farms){
        f->printAll();
    }

    for(Truck *t: this->trucks){
        t->printAll();
    }

    cout << "Matrix[0][0]: " << this->distances[0][0] << endl; //matriz con diagonal de ceros
}

