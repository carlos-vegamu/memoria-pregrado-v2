#include "ExchangeNodes.h"
#include "algorithm"

ExchangeNodes::ExchangeNodes()=default;

ExchangeNodes::~ExchangeNodes()=default;

Route *ExchangeNodes::createNewRoute(int node, int pos, Route *route, Solution * solution) {
    bool debug = false;
    if (debug) cout << "Incluyendo el nodo: " << node << " en la posición: " << pos << " de la ruta: " << endl;
    
    auto newRoute = new Route(route->id, route->truck, route->type);
    
    newRoute->type = route->type;
    newRoute->cType = route->cType;

    newRoute->remainingCapacity = route->remainingCapacity;
    newRoute->distance = route->distance;
    newRoute->benefit = route->benefit;
    newRoute->concentratedCells = route->concentratedCells; 
    
    if(route->trips.size() > 0) {
        for(Trip *t: route->trips){
            auto trip = new Trip(route->getId(), t->initialNode, t->finalNode, t->distance, t->production, t->type, t->cells, t->benefit);
            newRoute->trips.push_back(trip);
        }
        
        solution->insertTrip(newRoute, pos, node, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
        
    }
    else{
        Trip * newTrip;
        newTrip = solution->newTrip(solution->plant, node, newRoute, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
        solution->addTrip(newTrip, newRoute);//Desde planta a granja
        solution->updateSolution(newTrip, newRoute);
                        
        newTrip = solution->newTrip(node, solution->plant, newRoute, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
        solution->addTrip(newTrip, newRoute);//Desde granja a planta 
        solution->updateSolution(newTrip, newRoute);
        
    }
    if (debug) newRoute->printAll();
    if (debug) getchar();
    
    return newRoute;
}

bool ExchangeNodes::movement(Solution *solution, Route * route1, Route *route2, int size, int index1, int index2) {
    bool debug = false;
    
    vector<int> seq1;
    int node;
    int index;
    
    int tries=0;
        
    for (int index=0; index<size; index++){ //Con esto remuevo las secuencias desde cada ruta, pero necesito preservar el orden de inserción.
        if (route1->trips.size() > index1) {
            node = route1->trips[index1]->finalNode;
            if (node == 0) continue;
            seq1.push_back(node); //Se agrega a este listado la secuencia de nodos que se remueve desde route1
            solution->removeTrip(index1, route1);
            if((TyposRestringidos) && (!Todos)){
                if((solution->problemInstance->getNode(node)->getType()==0) || (solution->problemInstance->getNode(node)->getType()==2))
                    solution->updateCriticalType(route1); // Aca reviso si se quitó el último nodo tipo A o tipo C que permitan cambiar el tipo de la ruta a 0.
            }
            solution->unvisitFarm(node); //Esto tal vez no haga falta acá
            if(route1->trips.size() ==1) //Ruta sin visitas
            solution->removeTrip(0, route1);
        }
        
//         if (route2->trips.size()>index2){
//             node = route2->trips[index2]->finalNode;
//             if (node == 0) continue;
//             seq2.push_back(node); //Se agrega a este listado la secuencia de nodos que se remueve desde route2
//             solution->removeTrip(index2, route2);
//             if((TyposRestringidos) && (!Todos)){
//                 if((solution->problemInstance->getNode(node)->getType()==0) || (solution->problemInstance->getNode(node)->getType()==2))
//                     solution->updateCriticalType(route2); // Aca reviso si se quitó el último nodo tipo A o tipo C que permitan cambiar el tipo de la ruta a 0.
//             }
//             solution->unvisitFarm(node); //Esto tal vez no haga falta acá
//             if(route2->trips.size() ==1) //Ruta sin visitas
//             solution->removeTrip(0, route2);
//         }
    }
    
    if (debug) cout << "Nodos removidos ruta 1: ";
    if (debug) for (int farm:seq1) cout << farm << " ";
    if (debug) cout << endl;
    if (debug) route1->printAll();

//     if (debug) cout << "Nodos removidos ruta 2: ";
//     if (debug) for (int farm:seq2) cout << farm << " ";
//     if (debug) cout << endl;
//     
//     if (debug) route2->printAll();
//     //if(debug) getchar();
               
    //Primero tratamos de insertar la secuencia1 en la ruta2 
    if (route2->trips.size() > 0) index = solution->random_int_number(0, (int)(route2->trips.size()-1)); //elegir la posición de inserción en la ruta 2
    else index=0; //primera posición
    int i=0;
    for (int farm:seq1){
        if (debug) cout << "Tratando de insertar el nodo: " << farm << " en la ruta 2." << endl;
        if (solution->isFeasible(farm, route2, index+i)){
            if (route2->trips.size() > 0){ //Si la ruta tiene al menos una visita -> tiene tantos trips como visitas + 1 
                if (debug) cout << "Ruta con nodos" << endl;
                solution->insertTrip(route2, index+i, farm, solution->problemInstance->getNode(farm)->getType(), solution->problemInstance->getNode(farm)->getCells());
                solution->visitFarm(farm);
            }
            else{
                if (debug) cout << "Ruta vacia" << endl;
                    
                Trip * newTrip;
                newTrip = solution->newTrip(solution->plant, farm, route2, solution->problemInstance->getNode(farm)->getType(), solution->problemInstance->getNode(farm)->getCells());
                solution->addTrip(newTrip, route2);//Desde planta a granja
                solution->updateSolution(newTrip, route2);
                        
                newTrip = solution->newTrip(farm, solution->plant, route2, solution->problemInstance->getNode(solution->plant)->getType(), solution->problemInstance->getNode(solution->plant)->getCells());
                solution->addTrip(newTrip, route2);//Desde granja a planta 
                solution->updateSolution(newTrip, route2);
            }
            if (debug) cout << "done!" << endl;
        }
        else{ //Si alguno de los nodos no se puede mover a la otra ruta, se descarta el intercambio.
            if (debug) cout << "nevermind!" << endl;
            return false; //pensar en crear una ruta nueva.
        }
        i++;
    }
    
    Route * newRoute2;
    newRoute2 = this->shift->getBestShift(route2, solution, index, size);
    if((newRoute2 != nullptr)){
        solution->replaceInSolution(newRoute2);
    }
    
//     //Luego tratamos de insertar la secuencia2 en la ruta1 
//     if (route1->trips.size() > 0) index = solution->random_int_number(0, (int)(route1->trips.size()-1)); //elegir la posición de inserción en la ruta 1
//     else index=0; //primera posición
//     
//     i=0;
//     for (int farm:seq2){
//         if (debug) cout << "Tratando de insertar el nodo: " << farm << " en la ruta 2." << endl;
//         if (solution->isFeasible(farm, route1, index+i)){
//             if (route1->trips.size() > 0){ //Si la ruta tiene al menos una visita -> tiene tantos trips como visitas + 1 
//                 if (debug) cout << "Ruta con nodos" << endl;
//                 solution->insertTrip(route1, index+i, farm, solution->problemInstance->getNode(farm)->getType(), solution->problemInstance->getNode(farm)->getCells());
//                 
//                 solution->visitFarm(farm);
//             }
//             else{
//                 if (debug) cout << "Ruta vacia" << endl;
//                     
//                 Trip * newTrip;
//                 newTrip = solution->newTrip(solution->plant, farm, route1, solution->problemInstance->getNode(farm)->getType(), solution->problemInstance->getNode(farm)->getCells());
//                 solution->addTrip(newTrip, route1);//Desde planta a granja
//                 solution->updateSolution(newTrip, route1);
//                         
//                 newTrip = solution->newTrip(farm, solution->plant, route1, solution->problemInstance->getNode(solution->plant)->getType(), solution->problemInstance->getNode(solution->plant)->getCells());
//                 solution->addTrip(newTrip, route1);//Desde granja a planta 
//                 solution->updateSolution(newTrip, route1);
//                 
//             }
//             if (debug) cout << "done!" << endl;
//         }
//         else{ //Si alguno de los nodos no se puede mover a la otra ruta, se descarta el intercambio.
//             if (debug) cout << "nevermind!" << endl;
//             return false; //pensar en crear una ruta nueva.
//         }
//         i++;
//     }
//     
//     Route * newRoute1;
//     newRoute1 = this->shift->getBestShift(route1, solution, index, size);
//     if((newRoute1 != nullptr)){
//         solution->replaceInSolution(newRoute1);
//     }
//     
//     if (debug) cout << "--------------------------------->TODO REARMADO" << endl << endl;
//     if (debug) getchar();
//     if (debug) getchar();
//     
    solution->check();
    return true;
}

void ExchangeNodes::neigborhood(Solution *solution, Route * route1, Route *route2, int route_index1, int route_index2) {
    
    int size_ruta1=route1->trips.size();
    int size_ruta2=route2->trips.size();

    if (!(size_ruta1 == 0)){
                                
        for (int size=1; size<=1; size++){
            size_ruta1=route1->trips.size();
            if (size_ruta1 < size) break;
                    
            int start1=solution->random_int_number(0,size_ruta1-1);
            int tries1=0;
            while(tries1 < size_ruta1){
                int index1=(start1+tries1)%size_ruta1;
                //if (index1 + size < size_ruta1) break;
                int index2;
                auto *stableSolution = new Solution(solution->problemInstance, 0);
                stableSolution->resetSolution(*solution);

                if ((size_ruta1 - size) < 0) index1=0;
                else index1=solution->random_int_number(0, (size_ruta1-size));

                index2=0;
                    
                if (!this->movement(solution, route1, route2, size, index1, index2)){ 
                    solution->resetSolution(*stableSolution);
                }
                else {
                    if ((solution->getTotalBenefit() - stableSolution->getTotalBenefit()) > 0.0){ //mejora
                        delete stableSolution;
                        return; 
                    }
                    solution->resetSolution(*stableSolution);
                }
                    
                route1 = solution->routes[route_index1]; //Cambian los punteros
                route2 = solution->routes[route_index2]; //Cambian los punteros

                solution->check();
                delete stableSolution;  
                tries1++;
            }
        }    
    }
    
}

/*bool ExchangeNodes::neigborhood(Solution *solution, Route* route1, Route* route2, int size) {
    bool debug=false;
    
    if (debug) cout << "-------------Ruta1 recibida: " << endl;
    if (debug) route1->printAll();
    
    if (debug) cout << "-------------Ruta2 recibida: " << endl;
    if (debug) route2->printAll();
    
    if (debug) cout << "size: " << size << endl;
    
    int size_ruta1=route1->trips.size();
    if (size_ruta1 < 1) return false;
    
    int size_ruta2 = route2->trips.size();
    
    float older_route1_benefit = route1->computeBenefit(solution->problemInstance, solution->kilometerCost); //beneficio considerando leche y distancia.
    if (debug) cout << "older_route1_benefit: " << older_route1_benefit << endl;
    
    float older_route2_benefit = route2->computeBenefit(solution->problemInstance, solution->kilometerCost);
    //beneficio considerando leche y distancia.
    if (debug) cout << "older_route2_benefit: " << older_route2_benefit << endl;
    
//     Route *bestRoute = new Route(*route2);
//     float bestBenefit = 1000;
//     int bestNode=-1;
//     int bestIndex=-1;
    
    int start1=solution->random_int_number(0,size_ruta1-1);
    int tries1=0;
    while(tries1 < size_ruta1-1){
        int index1=(start1+tries1)%size_ruta1;
        if (index1 < size_ruta1-1){
            int node = route1->trips[index1]->finalNode;
            if(node == 0) {
                cout << "ERROR: " << endl;
                getchar();
            }
            if (debug) cout << "Quitando el nodo : " << node << " de la ruta 1." << endl; 
            
            solution->removeTrip(index1, route1);//esto puede cambiar la ganancia de una ruta.
            solution->unvisitFarm(node);
            if(TyposRestringidos){
                if (!Todos){
                    if(solution->problemInstance->getNode(node)->getType()==0 || solution->problemInstance->getNode(node)->getType()==2)
                    solution->updateCriticalType(route1); // Aca reviso si se quitó el último nodo tipo A o tipo C que permitan cambiar el tipo de la ruta a 0.
                }
            }
        
            if(route1->trips.size() == 1){ //Ruta sin visitas
                solution->removeTrip(0, route1);
            }
                
            if (debug) cout << "-------------Ruta1 posterior a la remoción del nodo: " << node << endl;
            if (debug) route1->printAll();
            
            int start2;
            if (size_ruta2 == 0) start2 = 0;
            else start2=solution->random_int_number(0, size_ruta2-1);

            int tries2=0;
            while(tries2 < size_ruta2 || (size_ruta2==0 && tries2==0)){
                int index2;
                if(size_ruta2 == 0) index2 = 0;
                else index2=(start2+tries2)%size_ruta2;

                if(solution->isFeasible(node, route2, index2)){
                    if (debug) cout << "Es factible incluir el nodo: " << node << " en la route2." << endl;
                    Route *newRoute = this->createNewRoute(node, index2, route2, solution); 
                    if (newRoute != nullptr){
                        if (debug) cout << "-------------Ruta2 posterior a la inclusión del nodo: " << node << endl;
                        if (debug) newRoute->printAll();
                        float thisBenefit = (route1->computeBenefit(solution->problemInstance, solution->kilometerCost) + newRoute->computeBenefit(solution->problemInstance, solution->kilometerCost)) - (older_route1_benefit + older_route2_benefit);
                        if(thisBenefit > 0){ //deteccion  de mejora
                            solution->replaceInSolution(newRoute);
                            solution->check();
                            return true;
                        }
                        delete newRoute;
                    }
                }
                tries2++;
            }
        
            //Reinserción del nodo en la ruta1
            if(route1->trips.size() > 0){
                solution->insertTrip(route1, index1, node, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
            }
            else{

                Trip * newTrip;
                newTrip = solution->newTrip(solution->plant, node, route1, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
                solution->addTrip(newTrip, route1);//Desde planta a granja
                solution->updateSolution2(newTrip, route1);
                            
                newTrip = solution->newTrip(node, solution->plant, route1, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
                solution->addTrip(newTrip, route1);//Desde granja a planta 
                solution->updateSolution2(newTrip, route1);
            }
            
            if (debug) cout << "Ruta1 con el nodo: " << node << " reinsertado. " << endl; 
            if (debug) route1->printAll();

            solution->check();
        }
        tries1++;
        
    }
    return false;
}
*/

/*

bool ExchangeNodes::movement(Solution *solution, Route* route1, Route* route2, int size) {
    bool debug=false;
    
    if (debug) cout << "-------------Ruta1 recibida: " << endl;
    if (debug) route1->printAll();
    
    if (debug) cout << "-------------Ruta2 recibida: " << endl;
    if (debug) route2->printAll();
    
    if (debug) cout << "size: " << size << endl;
    
    int route_size1=route1->trips.size();
    if (route_size1 < 1) return false;
    
    int route_size2 = route2->trips.size();
    
    float older_route1_benefit = route1->computeBenefit(solution->problemInstance, solution->kilometerCost);
    if (debug) cout << "older_route1_benefit: " << older_route1_benefit << endl;
    
    float older_route2_benefit = route2->computeBenefit(solution->problemInstance, solution->kilometerCost);
    if (debug) cout << "older_route2_benefit: " << older_route2_benefit << endl;
    
    Route *bestRoute = new Route(*route2);
    float bestBenefit = 1000;
    int bestNode=-1;
    int bestIndex=-1;
    
    for (int index=0; index<route_size1-1; index++){
        int node = route1->trips[index]->finalNode;
        
        if(node == 0) {
            cout << "ERROR: " << endl;
            getchar();
        }
        if (debug) cout << "Quitando el nodo : " << node << " de la ruta 1." << endl; 
        
        solution->removeTrip(index, route1);//esto puede cambiar la ganancia de una ruta.
        solution->unvisitFarm(node);
        if(TyposRestringidos){
            if (!Todos){
                if(solution->problemInstance->getNode(node)->getType()==0 || solution->problemInstance->getNode(node)->getType()==2)
                solution->updateCriticalType(route1); // Aca reviso si se quitó el último nodo tipo A o tipo C que permitan cambiar el tipo de la ruta a 0.
            }
        }
        
        if(route1->trips.size() == 1){ //Ruta sin visitas
            solution->removeTrip(0, route1);
        }
                
        if (debug) cout << "-------------Ruta1 posterior a la remoción del nodo: " << node << endl;
        if (debug) route1->printAll();
        
        if(solution->isFeasible(node, route2, 0)){
            if (debug) cout << "Es factible incluir el nodo: " << node << " en la route2." << endl;
            Route *newRoute = this->createNewRoute(node, 0, route2, solution); 
            if (newRoute != nullptr){
                if (debug) cout << "-------------Ruta2 posterior a la inclusión del nodo: " << node << endl;
                if (debug) newRoute->printAll();
                
                Route *newRoute2 = this->shift->getBestShift(newRoute, solution, 0, 1);//posicion 0, size nodos.
                
                if((newRoute2 != nullptr)){
                    if (debug) cout << "-------------Ruta2 posterior al shift del nodo: " << node << endl;
                    if (debug) newRoute2->printAll();

                    float thisBenefit = older_route1_benefit - route1->computeBenefit(solution->problemInstance, solution->kilometerCost) + older_route2_benefit - newRoute2->computeBenefit(solution->problemInstance, solution->kilometerCost);
                    if(thisBenefit < bestBenefit){
                        bestRoute->resetRoute(*newRoute2);
                        bestNode = node;
                        bestIndex = index;
                        bestBenefit = thisBenefit;
                        
                        if(debug) cout << "bestBenefit: " << bestBenefit << endl;
                        if(debug) cout << "bestNode: " << bestNode << endl;
                        if(debug) cout << "bestIndex: " << bestIndex << endl;
                    }
                    delete newRoute2;
                }
                delete newRoute;
            }
        }
        else{return false;}
        
        //Reinserción del nodo en la ruta1
        if(route1->trips.size() > 0){
            solution->insertTrip(route1, index, node, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
        }
        else{

            Trip * newTrip;
            newTrip = solution->newTrip(solution->plant, node, route1, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
            solution->addTrip(newTrip, route1);//Desde planta a granja
            solution->updateSolution2(newTrip, route1);
                        
            newTrip = solution->newTrip(node, solution->plant, route1, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
            solution->addTrip(newTrip, route1);//Desde granja a planta 
            solution->updateSolution2(newTrip, route1);
        }
        

        
        if (debug) cout << "Ruta1 con el nodo: " << node << " reinsertado. " << endl; 
        if (debug) route1->printAll();
        solution->check();
    }
    
    if(bestNode != -1){
        solution->replaceInSolution(bestRoute);
        solution->removeTrip(bestIndex, route1);//esto puede cambiar la ganancia de una ruta.
        
        if(TyposRestringidos){
            if (!Todos){
                if(solution->problemInstance->getNode(bestNode)->getType()==0 || solution->problemInstance->getNode(bestNode)->getType()==2)
                solution->updateCriticalType(route1); // Aca reviso si se quitó el último nodo tipo A o tipo C que permitan cambiar el tipo de la ruta a 0.
            }
        }
    
        if(route1->trips.size() == 1){ //Ruta sin visitas
            solution->removeTrip(0, route1);
        }
        solution->check();
        return true;
        
    }
    else{
        return false;
    }
}


*/

bool ExchangeNodes::perturbation(Solution *solution, Route* route1, Route* route2, int size) {
    //return false;
    bool debug = false;
    int route_size1=route1->trips.size();
    int route_size2=route2->trips.size();
  
    if (route_size1 == 0)
        return false;
    int index1 = solution->random_int_number(0, route_size1-1);
    int node = route1->trips[index1]->finalNode;
    
    if(node == 0)
        return false;
    
    int index2;
    if (route_size2==0) index2 = 0;
    else index2 = solution->random_int_number(0, route_size2-1);
    
    if(solution->isFeasible(node, route2, index2)){
        solution->removeTrip(index1, route1);
        if(TyposRestringidos){
            if (!Todos){
                if(solution->problemInstance->getNode(node)->getType()==0 || solution->problemInstance->getNode(node)->getType()==2)
                    solution->updateCriticalType(route1); // Aca reviso si se quitó el último nodo tipo A o tipo C que permitan cambiar el tipo de la ruta a 0.
            }
                
        }
        solution->unvisitFarm(node);
        if(route1->trips.size() == 1){ //Ruta sin visitas
            solution->removeTrip(0, route1);
        }

        if(route_size2>0){
            solution->insertTrip(route2, 0, node, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
                //shift;
        }
        else{
            Trip * newTrip;
            newTrip = solution->newTrip(solution->plant, node, route2, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
            solution->addTrip(newTrip, route2);//Desde planta a granja
            solution->updateSolution(newTrip, route2);
                        
            newTrip = solution->newTrip(node, solution->plant, route2, solution->problemInstance->getNode(node)->getType(), solution->problemInstance->getNode(node)->getCells());
            solution->addTrip(newTrip, route2);//Desde granja a planta 
            solution->updateSolution(newTrip, route2);
        }
        return true;    
    }
    else
        return false;
        
}
/*
void ExchangeNodes::neigborhood(Solution *solution, Route * route1, Route *route2, int route_index1, int route_index2) {
    auto *stableSolution = new Solution(solution->problemInstance, 0);
    
    int size_ruta1=route1->trips.size();
    int size_ruta2=route2->trips.size();

    if (!(size_ruta1 == 0) && !(size_ruta2 == 0)){
                                
//         for (int size=2; size<=3; size++){
            size_ruta1=route1->trips.size();
            if (size_ruta1 == 0) break;
                    
            int start1=solution->random_int_number(0,size_ruta1-1);
            int tries1=0;
            while(tries1 < size_ruta1){
                int index1=(start1+tries1)%size_ruta1;
                size_ruta2=route2->trips.size();
                int start2;
//                 if (size_ruta2 == 0) start2 = 0;
//                 else start2=solution->random_int_number(0, size_ruta2-1);
//                 int tries2=0;
//                 while(tries2 < size_ruta2 || (size_ruta2==0 && tries2==0)){
//                     int index2=(start2+tries2)%size_ruta2;
//                     stableSolution->resetSolution(*solution);
// 
//                     if ((size_ruta1 - size) < 0) index1=0;
//                     else index1=solution->random_int_number(0, (size_ruta1-size));
// 
//                     if ((size_ruta2 - size) < 0) index2=0;
//                     else index2=solution->random_int_number(0, (size_ruta2-size));
// 
                    if (!this->movement(solution, route1, route2, size, index1, index2)) { 
                        solution->resetSolution(*stableSolution);
                    }
                    else {
                        if ((solution->getTotalBenefit() - stableSolution->getTotalBenefit()) > 0.0){ //mejora
                            delete stableSolution;
                            return; 
                        }
                        solution->resetSolution(*stableSolution);
                    }
                    
                    route1 = solution->routes[route_index1]; //Cambian los punteros
                    route2 = solution->routes[route_index2]; //Cambian los punteros

                    solution->check();
//                     tries2++;
//                 }
                tries1++;
            }
    }
    delete stableSolution;  
}
*/
