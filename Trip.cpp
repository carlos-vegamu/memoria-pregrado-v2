#include "Trip.h"

Trip::Trip(int id, int initialNode, int finalNode, float distance, int production, int type, int cells, float benefit): routeId(id), initialNode(initialNode), finalNode(finalNode), distance(distance), production(production), type(type), cells(cells), benefit(benefit) {}

Trip::~Trip(){
    this->initialNode = -1;
    this->finalNode = -1;
};

Trip::Trip(const Trip &trip) {
    routeId = trip.routeId;
    initialNode = trip.initialNode;
    finalNode = trip.finalNode;
    distance = trip.distance;
    production = trip.production;
    type = trip.type;
    cells = trip.cells;
    benefit = trip.benefit;
}

void Trip::setBenefit(double benefit){ this->benefit = benefit;}

void Trip::printAll() {
    cout << "Trip: " << this->routeId << " " << this->initialNode << " - " << this->finalNode <<
    " D: " << this->distance << 
    " P: " << this->production << 
    " T: " << this->type << 
    " C: " << this->cells << 
    " B: " << this->benefit << endl;
}

bool sortByDistance(const Trip *t1, const Trip *t2){ return t1->distance < t2->distance; }
bool sortByConcentratedCells(const Trip *t1, const Trip *t2){ return (t1->cells*t1->production) < (t2->cells*t2->production); }
