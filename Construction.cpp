#include "Construction.h"
#include "algorithm"

Construction::Construction(float alpha, Solution *solution, ProblemInstance *problemInstance):alpha(alpha), totalProduction(0), currentNode(solution->plant), currentRoute(solution->routes.back()), construct(true){};

Construction::~Construction(){
    cout<< "Deleting construction" << endl;

    for (Trip *t:this->neighborhood) {
        delete t;
    }
    this->neighborhood.clear();
    this->neighborhood.shrink_to_fit(); 

    this->currentNode = -1;
    this->currentRoute = nullptr;
}

void Construction::deleteNeighborhood(){
    for (Trip *trip:this->neighborhood) {
        delete trip;
    }
    this->neighborhood.clear();
    this->neighborhood.shrink_to_fit(); 
}


vector<Trip *> Construction::getOptions(Solution *solution, ProblemInstance *problemInstance) {
    vector<Trip *> options;
    int option;
    for(int i=0; i<solution->unvisitedFarms.size(); i++){
        option = solution->unvisitedFarms[i]; //Revisa todo el conjunto de granjas aún no visitadas
            if(solution->isFeasible(option, this->currentRoute, 0)){
                options.push_back(solution->newTrip(this->currentNode, option, this->currentRoute, problemInstance->getNode(option)->getType(), problemInstance->getNode(option)->getCells())); 
            }
    }
    
    //sort(options.begin(), options.end(), sortByDistance); //Los más cercanos primero
    sort(options.begin(), options.end(), sortByConcentratedCells); //Los de menor concentracion primero
//     if (options.size() > this->alpha) 
//         options.resize(this->alpha);
    
    return options;
}

void Construction::setNeighborhood(Solution *solution, bool repairing, ProblemInstance *problemInstance) {
    vector<Trip *> options;
    this->currentNode = solution->getCurrentNode();
    options = getOptions(solution, problemInstance);
    this->neighborhood = options;
}

void Construction::setTotalProduction(){
    this->totalProduction = 0;
}

Trip *Construction::roulette(Solution *solution) {
    int max = this->alpha*this->neighborhood.size();
    if(max<1)
        max=1;
    int r=solution->random_int_number(0,max-1); //ELI
    int i=0;//ELI
    for (Trip *trip: this->neighborhood) {
        if (r==i){
            auto *selectedTrip = new Trip(*trip);
            deleteNeighborhood();
            return selectedTrip;
        }
        i++;
    }
}

// void Construction::updateIds(vector<Route *> routes){ // TODO para que se usan?
//     for (Route *r: routes){
//         int routeId(r->id);
//         for (Trip *t: r->trips){
//             t->routeId = routeId;
//         }
//     }
// }

int Construction::feasibleSolution(Solution *solution, ProblemInstance *problemInstance) {
    /// Fase 1: agregar nodo favoreciendo producion dentro de los mas cercanos.
    std::random_shuffle(problemInstance->trucks.begin(), problemInstance->trucks.end());
    bool closed = false;
    do{
        //cout << "Repeating this? " << endl;
        setNeighborhood(solution, false, problemInstance);
        Trip *selectedTrip;
        if (this->neighborhood.empty()) {
            //cout << "And this? " <<  endl;
            selectedTrip = solution->newTrip(this->currentNode, solution->plant, this->currentRoute, problemInstance->getNode(this->currentNode)->getType(), 0);
            solution->addTrip(selectedTrip, this->currentRoute);
            this->currentRoute->type = this->currentRoute->computeType(problemInstance);
            this->currentRoute = solution->stepUpdateSolution(selectedTrip, this->currentRoute, problemInstance);
            if(solution->unvisitedFarms.size() == 0){
                //cout << "Aca cerramos una ruta y no quedan mas granjas" << endl;
                //this->currentRoute->printAll();
                break;
            }
        }
        else{
            selectedTrip = roulette(solution);
            solution->addTrip(selectedTrip, this->currentRoute);
            this->currentRoute = solution->stepUpdateSolution(selectedTrip, this->currentRoute, problemInstance);
        }
        if(this->currentRoute == NULL){
            return 0;
        }
    }while(solution->unvisitedFarms.size() >= 0);
    
    return 1;
}
