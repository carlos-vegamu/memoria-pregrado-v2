#include "ReorderNodes.h"
#include "algorithm"

ReorderNodes::ReorderNodes()=default;

ReorderNodes::~ReorderNodes()=default;

void ReorderNodes::deleteOptions(vector<Route *> options){
    for (int i = 1; i < options.size(); ++i){
        delete options[i]; // se borran las rutas desde la 1 en adelante porque devuelvo la cero.
    }
    options.clear(); // se borran todos los punteros
    options.shrink_to_fit();
}


Route *ReorderNodes::createNewRoute(int node, int pos, Route *route, Solution * solution) {

    auto newRoute = new Route(route->id, route->truck, route->type);
    
    newRoute->type = route->type;
    newRoute->cType = route->cType;

    newRoute->remainingCapacity = route->remainingCapacity;
    newRoute->distance = route->distance;
    newRoute->benefit = route->benefit;
    newRoute->concentratedCells = route->concentratedCells; 
    
    for(Trip *t: route->trips){
        auto trip = new Trip(route->getId(), t->initialNode, t->finalNode, t->distance, t->production, t->type, t->cells, t->benefit);
        newRoute->trips.push_back(trip);
        
    }
//     newRoute->printAll();
    
    solution->insertTrip(newRoute, pos, node, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());  
//     newRoute->printAll();
//     getchar();
    
    return newRoute;
}

//Route *ReorderNodes::createNewRoute(int node, int pos, Route *route, Solution * solution) {
Route *ReorderNodes::createNewRouteNew(int from, int to, Route *route, Solution * solution) {
    //TODO Cuidado que cambié lo que hace esta funcion. 
    //Si se necesita volver atrás hay que copiar una version antigua.
    //cout << endl << endl <<  "from: "<< from << ", to: " << to << endl;
    
    bool debug = false;
    
    if (debug) cout << endl << endl <<  "from: "<< from << ", to: " << to << endl;
    if (debug) route->printAll();
    
    if(to > route->trips.size()){
        return nullptr;
    }
    
    int node = route->trips[from]->finalNode;
    if (debug) cout << "node: " << node << endl;
    if(node==0)
        return nullptr;
    
    
    auto newRoute = new Route(route->id, route->truck, route->type);
    
    
    newRoute->type = route->type;
    newRoute->cType = route->cType;

    newRoute->remainingCapacity = route->remainingCapacity;
    newRoute->distance = route->distance;
    newRoute->benefit = route->benefit;
    newRoute->concentratedCells = route->concentratedCells; 
    
    
    for(Trip *t: route->trips){
        auto trip = new Trip(route->getId(), t->initialNode, t->finalNode, t->distance, t->production, t->type, t->cells, t->benefit);
        newRoute->trips.push_back(trip);
    }
    
    if (debug) newRoute->printAll();
    solution->removeTrip(from, newRoute);
    if (debug) newRoute->printAll();
    if (to>from)  to--;
    solution->insertTrip(newRoute, to, node, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());  
    if (debug) newRoute->printAll();
    //getchar();
    
    return newRoute;
}

Route *ReorderNodes::getBestOption(Solution *solution, Route *routep, int index){
    Route route = *routep;    
    
    if(route.trips.size()<1)
        return nullptr;

    int node = route.trips[index]->finalNode;
    solution->removeTrip(index, &route);
    
    vector <Route *> options;

    for(int i=0; i<route.trips.size(); ++i) {
        if(solution->isFeasible(node, &route, i)){
            Route *newRoute = this->createNewRoute(node, i, &route, solution); 
            options.push_back(newRoute);
        }
    }
    
    if (!options.empty()) {
        sort(options.begin(), options.end(), sortByBenefit);
        deleteOptions(options); //TODO elimina punteros y trips?
        
        return options[0];
    }
    else{
        return nullptr;
    }
}

void ReorderNodes::movement(Solution *solution, Route *route) {

    for(int index=0; index<route->trips.size(); ++index) {
        if(solution->routeVisitsMoreThanOneFarm(route)){ //solo si la ruta tiene trips
            Route *newRoute = getBestOption(solution, route, index);
            if((newRoute != nullptr)){// && ((newRoute->benefit) < (route->benefit))){ //solo si hay mejores opciones
                solution->replaceInSolution(newRoute);
            }
            else{
                cout << "ERROR: SIEMPRE DEBERíA EXISTIR UNA OPCION PORQUE ES COMPATIBLE EN TIPO Y CAPACIDAD" << endl;
                getchar();
            }
            solution->check();
        }
    }
}

Route *ReorderNodes::getAnyOption(Solution *solution, Route *routep){
    Route route = *routep;
    
    if(route.trips.size()<1)
        return nullptr;

    int index = solution->random_int_number(0, (int)route.trips.size()-2); //No seleccionar el ultimo
    int node = route.trips[index]->finalNode;
    
    solution->removeTrip(index, &route);
    int i = solution->random_int_number(0, (int)route.trips.size()-2); //No seleccionar el ultimo
    
    if(solution->isFeasible(node, &route, i)){
        Route *newRoute = this->createNewRoute(node, i, &route, solution); 
        return newRoute;
    }
    else{
        return nullptr;
    }
}

void ReorderNodes::perturbation(Solution *solution, Route *route) {

    if(solution->routeVisitsMoreThanOneFarm(route)){ //solo si la ruta tiene trips
        Route *newRoute = getAnyOption(solution, route);
        if((newRoute != nullptr)){
            solution->replaceInSolution(newRoute);
        }
    }
    solution->check();
}  


void ReorderNodes::neigborhood(Solution *solution, Route * route, int route_index){
    int size_ruta=route->trips.size();
    if (size_ruta == 0) return;
    
    int start1=solution->random_int_number(0,size_ruta-1);
    int tries1=0;
    while(tries1 < size_ruta-1){
        int index1=(start1+tries1)%size_ruta;
        int node = route->trips[index1]->finalNode;
        if (index1 < size_ruta-1){
            float remove = (route->trips[index1]->distance) + (route->trips[index1+1]->distance) - solution->problemInstance->getDistance(route->trips[index1]->initialNode, route->trips[index1+1]->finalNode); 
//             cout << "REMOVE: " << remove << endl;
//             cout << "(route->trips[index1]->distance) : " << (route->trips[index1]->distance) << endl;
//             cout << "(route->trips[index1+1]->distance) : " << (route->trips[index1+1]->distance) << endl;
//             cout << "solution->problemInstance->getDistance(route->trips[index1]->initialNode, route->trips[index1+1]->finalNode) : " << solution->problemInstance->getDistance(route->trips[index1]->initialNode, route->trips[index1+1]->finalNode) << endl;
            
            int start2=solution->random_int_number(0, size_ruta-1);
            int tries2=0;
            while(tries2 < size_ruta){
                int index2=(start2+tries2)%size_ruta;
                if (index2 < size_ruta){
                    if ((index2 != index1) && (index2 != index1 + 1)) {
                        float insercion = route->trips[index2]->distance - solution->problemInstance->getDistance(route->trips[index2]->initialNode, node) - solution->problemInstance->getDistance(node, route->trips[index2]->finalNode);
                        
//                         cout << "Index1: " << index1 <<", index2: " << index2 << endl;
//                         cout << "Node: " << node << endl;
//                         cout << "Improve: " << (remove + insercion) << endl;
//                         cout << "remove: " << remove << endl;
//                         cout << "insercion: " << insercion << endl;
//                         cout << "solution->problemInstance->getDistance(route->trips[index2]->initialNode, node): " << solution->problemInstance->getDistance(route->trips[index2]->initialNode, node) << endl;
//                         cout << "solution->problemInstance->getDistance(node, route->trips[index2]->finalNode) : " << solution->problemInstance->getDistance(node, route->trips[index2]->finalNode)  << endl;
//                         cout << "route->trips[index2]->distance: " << route->trips[index2]->distance << endl;
                        
                        if((remove + insercion) >= 0){
                            Route *newRoute = this->createNewRouteNew(index1, index2, route, solution);
 
//                             cout << "route->benefit: " << route->computeBenefit(solution->problemInstance, solution->kilometerCost) << endl;
//                             cout << "newRoute->benefit: " << newRoute->computeBenefit(solution->problemInstance, solution->kilometerCost) << endl;
//                         
//                             route->printAll();
//                             newRoute->printAll();
//                             getchar();
// 
                            if(newRoute != nullptr){
                                solution->replaceInSolution(newRoute);
                                return;
                            }
                            delete newRoute;
                        }
                        
                    }
                }
                tries2++;
            }
        }
        tries1++;
    }
    return;
}
