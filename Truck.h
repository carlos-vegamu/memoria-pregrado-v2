#pragma once
#include <iostream>

using namespace std;

class Truck
{
private:
    int id;
    int capacity;

public:
    Truck(int id, int capacity);
    ~Truck();

    int getId() const;
    int getCapacity() const;

    void printAll();

    bool operator==(const Truck& truck) const{return this->getId() == truck.getId();}
    bool operator!=(const Truck& truck) const{ return !operator==(truck);}
    bool operator>(const Truck& truck) const{ return this->getCapacity() > truck.getCapacity();}
    bool operator<(const Truck& truck) const{ return !operator>(truck);}
};
