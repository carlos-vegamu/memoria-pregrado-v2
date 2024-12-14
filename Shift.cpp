#include "Shift.h"
#include "algorithm"

Shift::Shift()=default;

Shift::~Shift()=default;

Route *Shift::getBestShift(Route *routep, Solution *solution, int index, int size){
    return nullptr;
    
    bool debug = false;
    
    Route route = *routep;    
    int size_ruta=route.trips.size();

    if (debug) route.printAll();
    if (debug) cout << "Index: " << index << endl;
    if (debug) cout << "Size: " << size << endl;

    if ((size_ruta - 1) < (size+index))
        return nullptr;
    
    //Buscar la mejor opcion si existe.
    //Computar costo actual.
    float currentCost = solution->problemInstance->getDistance(route.trips[index]->initialNode, route.trips[index+size]->finalNode) - route.trips[index]->distance - route.trips[index+size]->distance;  //cuidado que miro solo las distancias, no los beneficios.
    
    if (debug) cout << "Quito el costo desde: " << route.trips[index]->initialNode << " a " << route.trips[index]->finalNode << ": " << route.trips[index]->distance << endl;
    
    if (debug) cout << "Quito el costo desde: " << route.trips[index+size]->initialNode << " a " << route.trips[index+size]->finalNode << ": " << route.trips[index+size]->distance << endl;
    
    if (debug) cout << "Sumo el costo desde: " << route.trips[index]->initialNode << " a " << route.trips[index+size]->finalNode << ": " << solution->problemInstance->getDistance(route.trips[index]->initialNode, route.trips[index+size]->finalNode) << endl;
    
    float newCost, bestCost = 0;
    int bestIndex=index;
    for(int i=0; i<(size_ruta-size); i++){
        
        if (debug) cout << "Probando con posición: " << i << endl;
            
        if (i>=index && i<=index+size ) continue; //Ignoro la opción de reincorporarlo dentro del propio segmento que se esta moviendo.

        if (debug) cout << "Sumo el costo de pre-insercion desde: " << route.trips[i]->initialNode << " a " <<  route.trips[index]->finalNode<< ": " << solution->problemInstance->getDistance(route.trips[i]->initialNode, route.trips[index]->finalNode) << endl;

        if (debug) cout << "Sumo el costo de post-inserción desde: " << route.trips[index+size-1]->finalNode << " a " << route.trips[i]->finalNode << ": " << solution->problemInstance->getDistance(route.trips[index+size-1]->finalNode, route.trips[i]->finalNode) << endl; 

        if (debug) cout << "Quito el costo desde: " << route.trips[i]->initialNode << " a " << route.trips[i]->finalNode << ": " << route.trips[i]->distance << endl;
    
        newCost = 
        solution->problemInstance->getDistance(route.trips[i]->initialNode, route.trips[index]->finalNode) + 
        solution->problemInstance->getDistance(route.trips[index+size-1]->finalNode, route.trips[i]->finalNode) - 
        route.trips[i]->distance;
        if(newCost < currentCost){
            if(debug) cout << "Eureka!" << endl;
            if ((newCost - currentCost) < bestCost)
                bestCost = newCost - currentCost;
                bestIndex = i;
        }
    }
    
    if(debug) cout << "OUT!" << endl;
    
    //Crear la nueva mejor ruta, si la hay y devolver.
    auto newRoute = new Route(*routep);
    
    if (index != bestIndex) {
        if (debug) cout << " A best index was found! " << endl;
//         if (debug) getchar();

        int node;
        vector<int> seq;

        for(int i=index; i<size; i++){ //Con esto remuevo la secuencia desde la nueva ruta.
            node = newRoute->trips[i]->finalNode;
            if (node == 0)
                continue;
            seq.push_back(node); //Se agrega a este listado la secuencia de nodos que se remueve desde la ruta

            solution->removeTrip(i, newRoute);
//             if((TyposRestringidos) && (!Todos)){
//                 if((solution->problemInstance->getNode(node)->getType()==0) || (solution->problemInstance->getNode(node)->getType()==2))
//                     solution->updateCriticalType(newRoute); // Aca reviso si se quitó el último nodo tipo A o tipo C que permitan cambiar el tipo de la ruta a 0.
//             }
//             solution->unvisitFarm(node); //Esto tal vez no haga falta acá
        }
    
        //Reinsertamos la secuencia.
        int i=0;
        for (int farm:seq){
            if (debug) cout << "Tratando de insertar el nodo: " << farm << " en la ruta." << endl;
            //if (solution->isFeasible(farm, newRoute, index+i)){
                if (newRoute->trips.size() > 0){ //Si la ruta tiene al menos una visita -> tiene tantos trips como visitas + 1 
                    if (debug) cout << "Ruta con nodos" << endl;
                    solution->insertTrip(newRoute, index+i, farm, solution->problemInstance->getNode(farm)->getType(), solution->problemInstance->getNode(farm)->getCells());
                    //solution->visitFarm(farm);
                }
                else{
                    if (debug) cout << "Ruta vacia" << endl;
                
                    Trip * newTrip;
                    newTrip = solution->newTrip(solution->plant, farm, newRoute, solution->problemInstance->getNode(farm)->getType(), solution->problemInstance->getNode(farm)->getCells());
                    solution->addTrip(newTrip, newRoute);//Desde planta a granja
                    solution->updateSolution(newTrip, newRoute);
                        
                    newTrip = solution->newTrip(farm, solution->plant, newRoute, solution->problemInstance->getNode(solution->plant)->getType(), solution->problemInstance->getNode(solution->plant)->getCells());
                    solution->addTrip(newTrip, newRoute);//Desde granja a planta 
                    solution->updateSolution(newTrip, newRoute);
                }
                if (debug) cout << "done!" << endl;
            //}
            else{ //Si alguno de los nodos no se puede mover a la otra ruta, se descarta el intercambio.
                if (debug) cout << "nevermind!" << endl;
                return nullptr; //pensar en crear una ruta nueva.
            }
            i++;
        }
    }
    if (debug) newRoute->printAll();
    return newRoute;
}

void Shift::movement(Solution *solution) {    
    Route * newRoute;
    Route *route;
    int route_index;
    int size = solution->random_int_number(1, 3);
    //cout << "size: " << size << endl;
    do{
        route_index = solution->random_int_number(0, (int)(solution->routes.size()-1)); //Seleccion de ruta
        route = solution->routes[route_index];
    }while(!solution->routeVisitsAtLeastOneFarm(route) || route->trips.size() < 2);

    int index = solution->random_int_number(0, (int)(route->trips.size()-1)); //Seleccion de ruta
    
    if(solution->routeVisitsMoreThanOneFarm(route)){ //solo si la ruta tiene trips suficientes
        //route->printAll();
        newRoute = getBestShift(route, solution, index, size);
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
            
