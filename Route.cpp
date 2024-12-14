#include "Route.h"

Route::Route(int id, Truck *truck, int type){
    this->id = id;
    this->truck = truck;
    this->type = type;
    
    this->remainingCapacity = truck->getCapacity();
    this->concentratedCells = 0;
    this->distance = 0;
    this->benefit = 0;
    this->cType = -1; //Las rutas inicialmente son de tipo -1
    
    
    //this->toSearch=false;
}

Route::~Route() {
    this->truck = nullptr;

    for (Trip *trip: this->trips) {
        delete trip;
    }
    this->trips.clear();
    this->trips.shrink_to_fit();
}

Route::Route(const Route &r2){
    id = r2.id;
    truck = r2.truck;
    remainingCapacity = r2.remainingCapacity;
    type = r2.type;
    cType = r2.cType;
    distance = r2.distance;
    benefit = r2.benefit;
    concentratedCells = r2.concentratedCells;
    toSearch = r2.toSearch;

    for(Trip* trip: r2.trips){
        auto *copy = new Trip(*trip);
        trips.push_back(copy);
    }
}


void Route::resetRoute(const Route &r2){

    this->id = r2.id;
    this->truck = r2.truck;
    this->remainingCapacity = r2.remainingCapacity;
    this->type = r2.type;
    this->cType = r2.cType;
    this->distance = r2.distance;
    this->benefit = r2.benefit;
    this->concentratedCells = r2.concentratedCells;
    this->toSearch = r2.toSearch;

    this->trips.clear();
    this->trips.shrink_to_fit();

    for (Trip *trip: r2.trips) {
        Trip *copy = new Trip(*trip);
        this->trips.push_back(copy);
    }
}



int Route::getId(){ return this->id; }
int Route::getCriticalType(){ return this->cType; }
int Route::getType(){ return this->type; }

bool Route::fitsInRoute(int production){ return this->remainingCapacity >= production; }

bool sortByBenefit(const Route *r1, const Route *r2){ return r1->benefit < r2->benefit; }

void Route::printAll() { // Imprime la información de las rutas, no considera la información de los puntos de recolección que pueden estar en más de una ruta.
    double aux(0);
    for(Trip *trip: this->trips){
        aux += trip->benefit;
    }
    cout << "Route: " << this->getId() << "\ttruck: " << this->truck->getId() << " ("<< this->truck->getCapacity() << ")\tmilk type: " << this->type +1 << "\ttotal benefit: " << aux << "/" << this->benefit << endl;
    cout << "Num. of trips: " << this->trips.size() << "\tremaining Capacity: " << this->remainingCapacity << "\tdistance: " << this->distance << "\t concentrated Cells: " << this->concentratedCells << endl;
    int i=0;
    for(Trip *trip: this->trips){
        trip->printAll();
        i++;
    }
}


int Route::computeType(ProblemInstance *problemInstance){ // Desde 0 a tipos -1
    int type;
    float totalCells(0.0);
    int totalProduction(0);
    for (Trip *t: this->trips){
        totalCells += (t->cells)*(t->production);
        totalProduction += t->production;
    }
        
    int index=0;
    for(int q: problemInstance->quotas){
        if((totalCells/totalProduction) <= q){ //Ultima actualizacion version 4
            type=index;
            break;
        }
        index++;
    }
    return type;
}

float Route::computeBenefit(ProblemInstance *problemInstance, float kilometerCost){
    float totalCells(0.0);
    int totalProduction(0);
    float totalDistance(0.0);
    float totalBenefit(0.0);
    
    if(this->trips.size()>0){
        for (Trip *t: this->trips){
            totalCells += (t->cells)*(t->production);
            totalProduction += t->production;
            totalDistance += kilometerCost * t->distance;
        }
        totalBenefit-=totalDistance;
    
        int index=0;
        for(int q: problemInstance->quotas){
            if((totalCells/totalProduction) <= q){//Ultima actualizacion version 4
                //cout << "q: " << q << " this->problemInstance->values[index]: " << problemInstance->values[index] << endl;
                totalBenefit += totalProduction * problemInstance->values[index];
                break;
            }
            index++;
        }
    }
    return totalBenefit;
}


