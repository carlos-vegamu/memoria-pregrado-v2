#include <iostream>
#include <random>
#include <time.h>
#include "algorithm"
#include "ProblemInstance.h"
#include "Solution.h"
#include "Reader.h"
#include "Construction.h"
#include "ReorderNodes.h"
#include "ExchangeNodes.h"
#include "DosOpt.h"
#include "OROpt.h"
#include "Shift.h"
#include "Permutations.h"

bool reachTime(clock_t t0, clock_t tBest, int TMAX){
    clock_t t2 = clock();
    clock_t currentTime = ((double) (t2 - t0)) / CLOCKS_PER_SEC;
    //cout << "************************************currentTime: " << currentTime << endl;
    if (currentTime > (clock_t) TMAX){
        return true;
    }
    currentTime = ((double) (t2 - tBest)) / CLOCKS_PER_SEC;
    if (currentTime > (clock_t) (TMAX/4.0)){
        return true;
    }
    return false;
}


int main(int argc, char *argv[]) {
    if(argc < 6){
        cout << "Wrong number of parameters! "<< endl;
        return 0;
    }
    char * instance(argv[1]);
    int seed(atoi(argv[2]));
    float RCL(atof(argv[3]));
    //float PRESTART(atof(argv[4]));
    //int MaxPERT(atoi(argv[5]));
    int TMAX(atoi(argv[4]));
    int PERT(atoi(argv[5]));
    int IDSEQ(atoi(argv[6]));

    cout << "Instance: " << instance << endl;
    cout << "Seed: " << seed << ", RCL: " << RCL << ", TMAX: " << TMAX 
         << ", PERT: " << PERT << ", IDSEQ: " << IDSEQ << endl;

    
    srand(seed);

    clock_t t0, t2, tBest;

    t0 = clock();
    
    Reader r(instance);

    cout << "For instance " << instance << " seed " << seed << endl;
    
    ProblemInstance *problemInstance;
    problemInstance = r.readInputFile(); 
    Permutations *permutations;
    
    //RCL = RCL*(problemInstance->getNumberOfNodes()/100.00); //Porcentajes
    if(RCL< 0 || RCL > 1){
        //cout << "ERROR: El parámetro RCL no es valido" << endl;
        RCL = 0.5;
    }

    //MaxPERT = MaxPERT*(problemInstance->getNumberOfNodes()/100.00); //Porcentajes
    //MaxPERT =  2;
    //if(MaxPERT < 3){
    //  MaxPERT = 3;
    //}

    problemInstance->printAll();
    
    auto *reorderNodes = new ReorderNodes(); //El parametro no significa nada ahora
    auto *exchangeNodes = new ExchangeNodes();
    
    auto *dosOpt = new DosOpt();
    auto *orOpt = new OROpt();
    //auto *shift = new Shift();
        
    bool debug = false;
    int tries;
    
    auto *bestSolution = new Solution(problemInstance, seed);
    auto *currentSolution = new Solution(problemInstance, seed);
    auto *stableSolution = new Solution(problemInstance, seed);
    
    currentSolution = new Solution(problemInstance, seed);
    auto *construction = new Construction(RCL, currentSolution, problemInstance);
    tries = 0;
    while(!construction->feasibleSolution(currentSolution, problemInstance)){
        tries++;
        std::random_shuffle(problemInstance->trucks.begin(), problemInstance->trucks.end());
        delete currentSolution;
        
        currentSolution = new Solution(problemInstance, seed+1);
        construction = new Construction(RCL, currentSolution, problemInstance);
        if(tries > currentSolution->problemInstance->getNumberOfNodes()){
            tries = 0;
            RCL = RCL*2;
            if(RCL > 1.00)
                RCL = 1.00;
        }
    }
    if(debug) cout << "CONSTRUCTION!" << endl; 

    if(currentSolution->routes.size() < problemInstance->trucks.size() && currentSolution->routes.size() == 1){
    	currentSolution->addRoute(-1);
    }

        
    currentSolution->check();
    bestSolution->resetSolution(*currentSolution);
    bestSolution->printSolution2(0, -1, 0, -1);

    bool improvement, Gimprovement;
    int j = 0, nop = 4;
    std::array<int, 4> moves = permutations->getPermutationById(IDSEQ);
    int current_mov;// = 0; //Inicio con el operador ó puedo determinar orden aleatorio en cada iteración

    
    while(true){
        j++;
        
        if (reachTime(t0, tBest, TMAX)) break; //Criterio de tiempo maximo de ejecución
        
        int s = 0;
        do{
            int m1=currentSolution->random_int_number(0, nop-1);
            int m2=currentSolution->random_int_number(0, nop-1);
            
            int aux = moves[m1];
            moves[m1] = moves[m2];
            moves[m2] = aux;
            s++;
        }while(s < nop);
        
//         for(int i=0; i < nop; i++)
//             cout << moves[i] << "->";
//         cout << endl;
//         getchar();
        
        int c=0; //para recorrer los movimientos.
        
        while(c < nop){
            current_mov = moves[c];
            bool GGImprovement = false;
            if((current_mov == 3) && (currentSolution->routes.size() > 1)){
                if (debug) cout << "OROPT!" << endl;
                do{
                    Gimprovement = false;

                    if (reachTime(t0, tBest, TMAX)) break; //Criterio de tiempo maximo de ejecución
                
                    int nroutes = currentSolution->routes.size();

                    int s1 = currentSolution->random_int_number(0, nroutes-1); //random start for route1
                    int s2 = currentSolution->random_int_number(0, nroutes-1); //random start for route2
                    
                    for(int r1 = 0; r1 < nroutes; r1++) {
                        int route_index1 = (s1 + r1) % nroutes; //Indice de la ruta considerando paso e inicio aletaorio
                        for(int r2 = 0; r2 < nroutes; r2++) {
                            int route_index2 = (s2 + r2) % nroutes; //Indice de la ruta considerando paso e inicio aletaorio
                            if(route_index1 == route_index2) continue; // No se considera aplicar el movimientos a la misma ruta.
                            
                            if (debug) cout << "route_index1: " << route_index1 << endl;
                            if (debug) cout << "route_index2: " << route_index2 << endl;
                        
                            Route *route1 = currentSolution->routes[route_index1]; 
                            Route *route2 = currentSolution->routes[route_index2]; 
                        
                            do{                        
                                
                                improvement = false;

                                stableSolution->resetSolution(*currentSolution);
                                orOpt->neigborhood(currentSolution, route1, route2, route_index1, route_index2);
                                
                                if (currentSolution->getTotalBenefit() < stableSolution->getTotalBenefit()) {
                                    currentSolution->resetSolution(*stableSolution);
                                }
                                else {
                                    if (currentSolution->getTotalBenefit() > stableSolution->getTotalBenefit()) {
                                        improvement = true;
                                        Gimprovement = true;
                                        GGImprovement = true;
                                    }
                                    if (currentSolution->getTotalBenefit() > bestSolution->getTotalBenefit()) {
                                        currentSolution->printSolution2(j, t0, tBest, current_mov);
                                        tBest = clock();
                                    }
                                    if (currentSolution->getTotalBenefit() >= bestSolution->getTotalBenefit()) {
                                        bestSolution->resetSolution(*currentSolution);
                                    }
                                }
                                
                                route1 = currentSolution->routes[route_index1]; //Cambian los punteros
                                route2 = currentSolution->routes[route_index2]; //Cambian los punteros
                                
                                currentSolution->check();
                            
                            }while(improvement);
                        }
                    }
                }while(Gimprovement);
            }
            if((current_mov == 2) && (currentSolution->routes.size() > 1)){
                if (debug) cout << "EXCHANGE!" << endl; 
                
                do{
                    Gimprovement = false;

                    if (reachTime(t0, tBest, TMAX)) break; //Criterio de tiempo maximo de ejecución
                
                    int nroutes = currentSolution->routes.size();

                    int s1 = currentSolution->random_int_number(0, nroutes-1); //random start for route1
                    int s2 = currentSolution->random_int_number(0, nroutes-1); //random start for route2
                    
                    for(int r1 = 0; r1 < nroutes; r1++) {
                        int route_index1 = (s1 + r1) % nroutes; //Indice de la ruta considerando paso e inicio aletaorio
                        for(int r2 = 0; r2 < nroutes; r2++) {
                            int route_index2 = (s2 + r2) % nroutes; //Indice de la ruta considerando paso e inicio aletaorio
                            if(route_index1 == route_index2) continue; // No se considera aplicar el movimientos a la misma ruta.
                            
                            if (debug) cout << "route_index1: " << route_index1 << endl;
                            if (debug) cout << "route_index2: " << route_index2 << endl;
                        
                            Route *route1 = currentSolution->routes[route_index1]; 
                            Route *route2 = currentSolution->routes[route_index2]; 
                        
                            do{
                                improvement = false;
                                stableSolution->resetSolution(*currentSolution);
                                exchangeNodes->neigborhood(currentSolution, route1, route2, route_index1, route_index2);
                                    
                                if (currentSolution->getTotalBenefit() < stableSolution->getTotalBenefit()) {
                                    currentSolution->resetSolution(*stableSolution);
                                }
                                else {
                                    if (currentSolution->getTotalBenefit() > stableSolution->getTotalBenefit()) {
                                        improvement = true;
                                        Gimprovement = true;
                                        GGImprovement = true;
                                    }

                                    if (currentSolution->getTotalBenefit() > bestSolution->getTotalBenefit()){
                                        currentSolution->printSolution2(j, t0, tBest, current_mov);
                                        tBest = clock(); 
                                    }
                                    
                                    if (currentSolution->getTotalBenefit() >= bestSolution->getTotalBenefit())
                                        bestSolution->resetSolution(*currentSolution);
                                }
                                route1 = currentSolution->routes[route_index1]; //Cambian los punteros
                                route2 = currentSolution->routes[route_index2]; //Cambian los punteros

                                currentSolution->check();
                    
                            }while(improvement);
                        }
                    }
                }while(Gimprovement);
            }
            
            if (current_mov == 1){
                if (debug) cout << "REORDER!" << endl; 
                 do{
                    Gimprovement = false;

                    if (reachTime(t0, tBest, TMAX)) break; //Criterio de tiempo maximo de ejecución
                    int nroutes = currentSolution->routes.size();
                    int s1 = currentSolution->random_int_number(0, nroutes-1); //random start for route1

                    for(int r1 = 0; r1 < nroutes; r1++) {
                        int route_index1 = (s1 + r1) % nroutes; //Indice de la ruta considerando paso e inicio aletaorio
                        if (debug) cout << "route_index1: " << route_index1 << endl;
                        
                        Route *route1 = currentSolution->routes[route_index1]; //Cambian los punteros
                        
                        do{
                            improvement = false;
                            
                            stableSolution->resetSolution(*currentSolution);
                            reorderNodes->neigborhood(currentSolution, route1, route_index1);
                                
                            if (currentSolution->getTotalBenefit() < stableSolution->getTotalBenefit()) {
                                currentSolution->resetSolution(*stableSolution);
                            }
                            else {
                                if (currentSolution->getTotalBenefit() > stableSolution->getTotalBenefit()) {
                                    improvement = true;
                                    GGImprovement = true;
                                }
                                if (currentSolution->getTotalBenefit() > bestSolution->getTotalBenefit()){
                                    currentSolution->printSolution2(j, t0, tBest, current_mov);
                                    tBest = clock(); 
                                }
                                if (currentSolution->getTotalBenefit() >= bestSolution->getTotalBenefit())
                                    bestSolution->resetSolution(*currentSolution);
                            }
                            route1 = currentSolution->routes[route_index1]; //Cambian los punteros
                            currentSolution->check();
                        }while(improvement);
                    }
                        
                }while(Gimprovement);
            }
            
            if (current_mov == 0){
                if (debug) cout << "DOSOPT!" << endl; 
                do{
                    Gimprovement = false;

                    if (reachTime(t0, tBest, TMAX)) break; //Criterio de tiempo maximo de ejecución
                    int nroutes = currentSolution->routes.size();
                    int s1 = currentSolution->random_int_number(0, nroutes-1); //random start for route1

                    for(int r1 = 0; r1 < nroutes; r1++) {
                        int route_index1 = (s1 + r1) % nroutes; //Indice de la ruta considerando paso e inicio aletaorio
                        if (debug) cout << "route_index1: " << route_index1 << endl;
                        
                        Route *route1 = currentSolution->routes[route_index1]; //Cambian los punteros
                        
                        do{
                            improvement = false;
                            stableSolution->resetSolution(*currentSolution);
                                    
                            dosOpt->neigborhood(currentSolution, route1, route_index1);
                            if (currentSolution->getTotalBenefit() < stableSolution->getTotalBenefit()) {
                                currentSolution->resetSolution(*stableSolution);
                            }
                            else {
                                if (currentSolution->getTotalBenefit() > stableSolution->getTotalBenefit()) {
                                    improvement = true;
                                    GGImprovement = true;
                                }
                                if (currentSolution->getTotalBenefit() > bestSolution->getTotalBenefit()) {
                                    currentSolution->printSolution2(j, t0, tBest, current_mov);                                                            
                                    tBest = clock();
                                }
                                if (currentSolution->getTotalBenefit() >= bestSolution->getTotalBenefit())
                                    bestSolution->resetSolution(*currentSolution);
                            }
                            route1 = currentSolution->routes[route_index1]; //Cambian los punteros    
                            currentSolution->check();
                                
                        }while(improvement);    
                    }
                        
                }while(Gimprovement);
            }
            c++;
            if(c > nop && GGImprovement) c = 0;
        }
        
        if(1){
            if (debug) cout << "RESTART" << endl;
            currentSolution->resetSolution(*bestSolution);
            int nroutes=currentSolution->routes.size();

            Route *route1=nullptr;
            Route *route2=nullptr;
            
            int cont = 0;
            while(cont < PERT){
                int rand_mov = currentSolution->random_int_number(0, nop); 
                
                int route_index1 = currentSolution->random_int_number(0, nroutes-1);
                int route_index2;
                if (nroutes > 1){
                    do{ 
                        route_index2 = currentSolution->random_int_number(0, nroutes-1);
                    } while(route_index1 == route_index2);
                }
                    
                if (debug) cout << "route_index1: " << route_index1 << endl;
                if (nroutes > 1){ if (debug) cout << "route_index2: " << route_index2 << endl;}
                
                route1 = currentSolution->routes[route_index1]; //Cambian los punteros
                if (nroutes > 1){ 
                    route2 = currentSolution->routes[route_index2]; //Cambian los punteros
                }

                if((rand_mov == 3) && (currentSolution->routes.size() > 1)){
		            cont++;
                    if(debug) cout << "OR OPT perturbation" << endl;
                    stableSolution->resetSolution(*currentSolution);
                    int size=currentSolution->random_int_number(1, 3); //entre 1 y 3

                    int size_ruta1=route1->trips.size();
                    int size_ruta2=route2->trips.size();
                            
                    int index1, index2;

                    if ((size_ruta1 - size) < 0) index1=0;
                    else index1=currentSolution->random_int_number(0, size_ruta1-size);
                            
                    if (size_ruta2 - size < 0) index2=0;
                    else index2=currentSolution->random_int_number(0, size_ruta2-size);
                            
                    if(!orOpt->movement(currentSolution, route1, route2, size, index1, index2)){
                        currentSolution->resetSolution(*stableSolution);
			            cont--;
                    }
                            
//                     route1 = currentSolution->routes[route_index1]; //Cambian los punteros
//                     route2 = currentSolution->routes[route_index2]; //Cambian los punteros

                }
                    
                if((rand_mov == 2) && (currentSolution->routes.size() > 1)){
		    cont++;
                    if(debug) cout << "Exchange perturbation" << endl;
                    stableSolution->resetSolution(*currentSolution);
                    if (!exchangeNodes->perturbation(currentSolution, route1, route2, 1)){
                        currentSolution->resetSolution(*stableSolution);
			cont--;
		    }
                    route1 = currentSolution->routes[route_index1]; //Cambian los punteros
                    route2 = currentSolution->routes[route_index2]; //Cambian los punteros

//                     stableSolution->resetSolution(*currentSolution);
//                     if (!exchangeNodes->perturbation(currentSolution, route2, route1, 1))
//                         currentSolution->resetSolution(*stableSolution);
//                     route1 = currentSolution->routes[route_index1]; //Cambian los punteros
//                     route2 = currentSolution->routes[route_index2]; //Cambian los punteros
                }
                                            
                if(rand_mov == 1){
		    cont++;
                    if(debug) cout << "Reorder perturbation" << endl;
                    reorderNodes->perturbation(currentSolution, route1);
//                     reorderNodes->perturbation(currentSolution, route2);
                }

                if(rand_mov == 0){
		    cont++;
                    if(debug) cout << "dosOpt perturbation" << endl;
                    dosOpt->perturbation(currentSolution, route1);
//                     dosOpt->perturbation(currentSolution, route2);
                }
                        
                if(currentSolution->getTotalBenefit() > bestSolution->getTotalBenefit()){
                    currentSolution->printSolution2(j, t0, tBest, current_mov);
                    tBest = clock();
                }
                if (currentSolution->getTotalBenefit() >= bestSolution->getTotalBenefit())
                    bestSolution->resetSolution(*currentSolution);
                currentSolution->check();
                //cont++; Lo puse dentro de cada aplicación
            }
        }
    }
    if(currentSolution->getTotalBenefit() > bestSolution->getTotalBenefit())
        currentSolution->printSolution2(j, t0, tBest, -1);
    if (currentSolution->getTotalBenefit() >= bestSolution->getTotalBenefit())
        bestSolution->resetSolution(*currentSolution);
    //delete currentSolution;

    bestSolution->printSolution2(j, t0, tBest, -1);
    bestSolution->printSolution();
    bestSolution->alwayscheck();
    return 0;
}
