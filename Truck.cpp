#include "Truck.h"

Truck::Truck(int id, int capacity): id(id), capacity(capacity) {}

Truck::~Truck() = default;

int Truck::getId() const{
    return this->id; 
}

int Truck::getCapacity() const{
    return this->capacity; 
}

void Truck::printAll(){
    cout << "Truck: " << this->getId() 
    << " TC: " << this->getCapacity() << endl;
}
