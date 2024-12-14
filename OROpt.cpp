#include "OROpt.h"
#include "algorithm"

OROpt::OROpt()=default;

OROpt::~OROpt()=default;

bool OROpt::movement(Solution *solution, Route * route1, Route *route2, int size, int index1, int index2) {
    bool debug = false;
    
    vector<int> seq1, seq2;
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
        
        if (route2->trips.size()>index2){
            node = route2->trips[index2]->finalNode;
            if (node == 0) continue;
            seq2.push_back(node); //Se agrega a este listado la secuencia de nodos que se remueve desde route2
            solution->removeTrip(index2, route2);
            if((TyposRestringidos) && (!Todos)){
                if((solution->problemInstance->getNode(node)->getType()==0) || (solution->problemInstance->getNode(node)->getType()==2))
                    solution->updateCriticalType(route2); // Aca reviso si se quitó el último nodo tipo A o tipo C que permitan cambiar el tipo de la ruta a 0.
            }
            solution->unvisitFarm(node); //Esto tal vez no haga falta acá
            if(route2->trips.size() ==1) //Ruta sin visitas
            solution->removeTrip(0, route2);
        }
    }
    
    if (debug) cout << "Nodos removidos ruta 1: ";
    if (debug) for (int farm:seq1) cout << farm << " ";
    if (debug) cout << endl;
    if (debug) route1->printAll();

    if (debug) cout << "Nodos removidos ruta 2: ";
    if (debug) for (int farm:seq2) cout << farm << " ";
    if (debug) cout << endl;
    
    if (debug) route2->printAll();
    //if(debug) getchar();
               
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
    
    //Luego tratamos de insertar la secuencia2 en la ruta1 
    if (route1->trips.size() > 0) index = solution->random_int_number(0, (int)(route1->trips.size()-1)); //elegir la posición de inserción en la ruta 1
    else index=0; //primera posición
    
    i=0;
    for (int farm:seq2){
        if (debug) cout << "Tratando de insertar el nodo: " << farm << " en la ruta 2." << endl;
        if (solution->isFeasible(farm, route1, index+i)){
            if (route1->trips.size() > 0){ //Si la ruta tiene al menos una visita -> tiene tantos trips como visitas + 1 
                if (debug) cout << "Ruta con nodos" << endl;
                solution->insertTrip(route1, index+i, farm, solution->problemInstance->getNode(farm)->getType(), solution->problemInstance->getNode(farm)->getCells());
                
                solution->visitFarm(farm);
            }
            else{
                if (debug) cout << "Ruta vacia" << endl;
                    
                Trip * newTrip;
                newTrip = solution->newTrip(solution->plant, farm, route1, solution->problemInstance->getNode(farm)->getType(), solution->problemInstance->getNode(farm)->getCells());
                solution->addTrip(newTrip, route1);//Desde planta a granja
                solution->updateSolution(newTrip, route1);
                        
                newTrip = solution->newTrip(farm, solution->plant, route1, solution->problemInstance->getNode(solution->plant)->getType(), solution->problemInstance->getNode(solution->plant)->getCells());
                solution->addTrip(newTrip, route1);//Desde granja a planta 
                solution->updateSolution(newTrip, route1);
                
            }
            if (debug) cout << "done!" << endl;
        }
        else{ //Si alguno de los nodos no se puede mover a la otra ruta, se descarta el intercambio.
            if (debug) cout << "nevermind!" << endl;
            return false; //pensar en crear una ruta nueva.
        }
        i++;
    }
    
    Route * newRoute1;
    newRoute1 = this->shift->getBestShift(route1, solution, index, size);
    if((newRoute1 != nullptr)){
        solution->replaceInSolution(newRoute1);
    }
    
    if (debug) cout << "--------------------------------->TODO REARMADO" << endl << endl;
    if (debug) getchar();
    if (debug) getchar();
    
    solution->check();
    return true;
}

void OROpt::neigborhood(Solution *solution, Route * route1, Route *route2, int route_index1, int route_index2) {
    auto *stableSolution = new Solution(solution->problemInstance, 0);
    
    int size_ruta1=route1->trips.size();
    int size_ruta2=route2->trips.size();

    if (!(size_ruta1 == 0)){
                                
        for (int size=2; size<=3; size++){
            size_ruta1=route1->trips.size();
            if (size > size_ruta1 - 1) break;
                    
            int start1=solution->random_int_number(0,size_ruta1-1);
            int tries1=0;
            while(tries1 < size_ruta1){
                int index1=(start1+tries1)%size_ruta1;
                //if (index1 + size < size_ruta1) break;
                size_ruta2=route2->trips.size();
                int start2;
                if (size_ruta2 == 0) start2 = 0;
                else start2=solution->random_int_number(0, size_ruta2-1);
                int tries2=0;
                while(tries2 < size_ruta2 || (size_ruta2==0 && tries2==0)){
                    int index2;
                    if (size > size_ruta2 - 1) break;
                    //if (index2 + size < size_ruta2) break;
                    
                    else index2=(start2+tries2)%size_ruta2;
                    stableSolution->resetSolution(*solution);

                    if ((size_ruta1 - size) < 0) index1=0;
                    else index1=solution->random_int_number(0, (size_ruta1-size));

                    if ((size_ruta2 - size) < 0) index2=0;
                    else index2=solution->random_int_number(0, (size_ruta2-size));
                    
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
                    tries2++;
                }
                tries1++;
            }
        }    
    }
    delete stableSolution;  
}
