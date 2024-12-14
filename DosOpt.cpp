#include "DosOpt.h"
#include "algorithm"

DosOpt::DosOpt()=default;

DosOpt::~DosOpt()=default;

void DosOpt::deleteOptions(vector<Route *> options){
    for (int i = 1; i < options.size(); ++i){
        delete options[i]; // se borran las rutas desde la 1 en adelante porque devuelvo la cero.
    }
    options.clear(); // se borran todos los punteros
    options.shrink_to_fit();
}


Route *DosOpt::createNewRoute(int desde, int hasta, Route *route, Solution * solution) {
    bool debug = false;
    
    if (desde > hasta){
        int aux = desde;
        desde = hasta;
        hasta = aux;
    }
    
    if (debug) cout << "desde: "<< desde << ", hasta: " << hasta << endl;
//     route->printAll();
    auto newRoute = new Route(route->id, route->truck, route->type);

    newRoute->type = route->type; //mantengo tipo
    newRoute->cType = route->cType; //mantengo tipo critico
    
    newRoute->remainingCapacity = route->remainingCapacity; //mantengo capacidad
    newRoute->distance = 0.0; //re-calculo distancia
    newRoute->benefit = 0.0; //mantengo beneficio, NO cambia respecto a las distancias actualmente.
    newRoute->concentratedCells = route->concentratedCells; //mantengo concentración de células.
        
    int i=0;
    int j=1;

    for(Trip *t: route->trips){ //Recorremos los trips que deben cambiar
        
        if(i == desde){
            //Este es el inicial.
            auto trip = new Trip(route->getId(), t->initialNode, route->trips[hasta]->initialNode, solution->problemInstance->getDistance(t->initialNode, route->trips[hasta]->initialNode), solution->problemInstance->getNode(route->trips[hasta]->initialNode)->getProduction(), solution->problemInstance->getNode(route->trips[hasta]->initialNode)->getType(), solution->problemInstance->getNode(route->trips[hasta]->initialNode)->getCells(), 0);
            
            trip->benefit=solution->calculateBenefit(trip);
            newRoute->benefit += trip->benefit;
            newRoute->distance += trip->distance;
            
            if (debug) t->printAll();
            if (debug) trip->printAll();
            if (debug) getchar();
                
            newRoute->trips.push_back(trip);
            
        }
        else if(desde < i && i < hasta){
            
            //Estos son los que se invierten
            auto trip = new Trip(route->getId(), route->trips[hasta-j]->finalNode, route->trips[hasta-j]->initialNode, solution->problemInstance->getDistance(route->trips[hasta-j]->finalNode, route->trips[hasta-j]->initialNode), solution->problemInstance->getNode(route->trips[hasta-j]->initialNode)->getProduction(), solution->problemInstance->getNode(route->trips[hasta-j]->initialNode)->getType(), solution->problemInstance->getNode(route->trips[hasta-j]->initialNode)->getCells(), 0);
            
            trip->benefit=solution->calculateBenefit(trip);
            newRoute->benefit += trip->benefit;
            newRoute->distance += trip->distance;
                        
            if (debug) t->printAll();
            if (debug) trip->printAll();
            if (debug) getchar();
            
            newRoute->trips.push_back(trip);
            j++;
        }
        else if(i == hasta){
            //Este es el final.
            auto trip = new Trip(route->getId(), route->trips[desde]->finalNode, t->finalNode, solution->problemInstance->getDistance(route->trips[desde]->finalNode, t->finalNode), solution->problemInstance->getNode(t->finalNode)->getProduction(), solution->problemInstance->getNode(t->finalNode)->getType(), solution->problemInstance->getNode(t->finalNode)->getCells(), 0);
            
            trip->benefit=solution->calculateBenefit(trip);
            newRoute->benefit += trip->benefit; 
            newRoute->distance += trip->distance;
            
            
            if (debug) t->printAll();
            if (debug) trip->printAll();
            if (debug) getchar();
                
            newRoute->trips.push_back(trip);
        }
        else{
            //Estos se quedan iguales.
            auto trip = new Trip(route->getId(), t->initialNode, t->finalNode, t->distance, t->production, route->getType(), t->cells, t->benefit);
            
            newRoute->benefit += trip->benefit;
            newRoute->distance += trip->distance;            
            
            if (debug) t->printAll();
            if (debug) trip->printAll();
            if (debug) getchar();
            newRoute->trips.push_back(trip); 
        }
        i++;
    }
    
    if (debug) newRoute->printAll();
    if (debug) getchar();
    
    return newRoute;
}

int absolute(int a, int b){
    if (a>b)
        return a-b;
    else
        return b-a;
    
}

Route *DosOpt::getBestOption(Solution *solution, Route *routep){
    bool debug = false;
    Route route = *routep;
    
    if (route.trips.size()<1)
        return nullptr;

    vector <Route *> options;

    if (debug) route.printAll();
//     if (debug) getchar();
    
    for(int index=0; index<route.trips.size(); ++index) {
        for(int i=(index+1); i<route.trips.size(); ++i) {
            if(absolute(i, index) > 1) {
                //if (solution->isFeasible(node, &route, i)){ //No se debe revisar esta opción porque en este caso no se sacan nodos de rutas.
                    if(debug) cout << "Se puede cambiar " << index << " por " <<  i << endl;
                    if (debug) route.printAll();
                    Route *newRoute = this->createNewRoute(index, i, &route, solution); 
                    options.push_back(newRoute);
            }
        }
    }
    
    if (!options.empty()) {
        sort(options.begin(), options.end(), sortByBenefit);
        deleteOptions(options); //TODO elimina punteros y trips?
        
//         cout << endl << endl << endl;
//         cout << "BEST OPTION: " << endl;
//         options[0]->printAll();
        
        return options[0];
    }
    else{
//         cout << "NO options!" << endl;
//         getchar();
        return nullptr;
    }
}


void DosOpt::movement(Solution *solution, Route * route) { 
    
    if(solution->routeVisitsMoreThanOneFarm(route)){ //solo si la ruta tiene trips suficientes
//         route->printAll();
        Route *newRoute = getBestOption(solution, route);
        if((newRoute != nullptr)){// && ((newRoute->benefit) < (route->benefit))){ //solo si hay mejores opciones
            solution->replaceInSolution(newRoute);
            //delete newRoute;
        }
        else{
            //Aca sí puede pasar que se trata de buscar opciones en ruta cortitas. Cuando se trata de hacer 2-opt desde el nodo del medio no hay opciones.
            //cout << "ERROR: SIEMPRE DEBERíA EXISTIR UNA OPCION PORQUE ES COMPATIBLE EN TIPO Y CAPACIDAD" << endl;
            //getchar();
        }
    }
    solution->check();
}            


Route *DosOpt::getAnyOption(Solution *solution, Route *routep){
    bool debug = false;
    Route route = *routep;
    
    if (route.trips.size()<1)
        return nullptr;

    int index;
    int node;

    vector <Route *> options;
    index = solution->random_int_number(0, (int)route.trips.size()-2); //No seleccionar el ultimo
    node = route.trips[index]->finalNode;
                
    if (debug) cout << "index: " << index << ", node: " << node << endl;
    if (debug) route.printAll();

    int i = solution->random_int_number(0, (int)route.trips.size()-2); //No seleccionar el ultimo
    if(absolute(i, index) > 1) {
        if(debug) cout << "Se puede cambiar " << index << " por " <<  i << endl;
        if (debug) route.printAll();
        Route *newRoute = this->createNewRoute(index, i, &route, solution); 
        
        return newRoute;
    }
    else{
        return nullptr;
    }
}


void DosOpt::perturbation(Solution *solution, Route *route) {    
    
    if(solution->routeVisitsMoreThanOneFarm(route)){ //solo si la ruta tiene trips suficientes
        Route *newRoute = getAnyOption(solution, route);
        if((newRoute != nullptr)){
            solution->replaceInSolution(newRoute);
        }
        else{
        }
    }
    solution->check();
}  


float DosOpt::evaluate_change(Solution *solution, Route *route, int index1, int index2){
    bool debug = false;
    
    float improve=0.0;
    
    
    if(index1>index2){
        int aux = index1;
        index1 = index2;
        index2 = aux;
    }
    
    if (debug) route->printAll();
    if (debug) cout << "Index1: " << index1 << endl;
    if (debug) cout << "Index2: " << index2 << endl;
    
    if (debug) cout << "Distance from: " << route->trips[index1]->initialNode << " to: " << route->trips[index2]->initialNode << ": " << solution->problemInstance->getDistance(route->trips[index1]->initialNode, route->trips[index2]->initialNode) << endl;
    
    if (debug) cout << "Distance from: " << route->trips[index1]->finalNode << " to: " << route->trips[index2]->finalNode << ": " << solution->problemInstance->getDistance(route->trips[index1]->finalNode, route->trips[index2]->finalNode) << endl;
    
    if (debug) cout << "route->trips[index1]->distance: " << route->trips[index1]->distance << endl;
    
    if (debug) cout << "route->trips[index2]->distance: " << route->trips[index2]->distance << endl;
    
    improve = route->trips[index1]->distance + route->trips[index2]->distance - solution->problemInstance->getDistance(route->trips[index1]->initialNode, route->trips[index2]->initialNode) - solution->problemInstance->getDistance(route->trips[index1]->finalNode, route->trips[index2]->finalNode);
    
    int index=(index1+1);
    while(index < index2){
        improve = improve + route->trips[index]->distance - solution->problemInstance->getDistance(route->trips[index]->finalNode, route->trips[index]->initialNode);
        index++;
    }
    if (debug) cout << "Improve: " << improve << endl;
    return improve;
    
}


void DosOpt::neigborhood(Solution *solution, Route * route, int route_index){
    bool debug = false;
    int size_ruta=route->trips.size();
    if (size_ruta == 0) return;
                    
    int start1=solution->random_int_number(0,size_ruta-1);
    int tries1=0;
    while(tries1 < size_ruta){
        int index1=(start1+tries1)%size_ruta;
        if (index1 < size_ruta){
            int start2=solution->random_int_number(0, size_ruta-1);
            int tries2=0;
            while(tries2 < size_ruta){
                int index2=(start2+tries2)%size_ruta;
                if (index2 < size_ruta){
                    if(absolute(index1, index2) > 1) {
                        
                        if(this->evaluate_change(solution, route, index1, index2) >= 0){
                        
                            Route *newRoute = this->createNewRoute(index1, index2, route, solution);
                            
                            if (debug)  cout << "route->computeBenefit(solution->problemInstance, solution->kilometerCost): " << route->computeBenefit(solution->problemInstance, solution->kilometerCost) << endl;
                            
                            if (debug) cout << "newRoute->computeBenefit(solution->problemInstance, solution->kilometerCost): " << newRoute->computeBenefit(solution->problemInstance, solution->kilometerCost) << endl;
                            
                            if (debug) route->printAll();
                            if (debug) newRoute->printAll();   
                                
                            if (debug) getchar();
                            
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
