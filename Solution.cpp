#include "Solution.h"
#include "algorithm"

Solution::Solution(ProblemInstance *problemInstance, unsigned int seed){
    
//     for(int i=0; i<problemInstance->getNumberOfQualities(); ++i)
//         this->recollected.push_back(0);
    
//     this->unsatisfiedDemand = problemInstance->qualities;    
    
    std::random_shuffle(problemInstance->trucks.begin(), problemInstance->trucks.end());
    for (Truck *truck: problemInstance->trucks){
        Truck *copy = truck;
        this->addTruck(copy);
    }

    for (Farm * farm: problemInstance->farms){
        int copy = farm->getId();
        this->addFarm(copy);
    }

    this->addRoute(-1);

    this->problemInstance = problemInstance;

    this->plant = 0;
    this->kilometerCost = 1;
    this->seed = seed;
}

Solution::~Solution() {
//    cout << "Deleting Solution" << endl;
//     this->recollected.clear();
//     this->recollected.shrink_to_fit();

//     this->unsatisfiedDemand.clear();
//     this->unsatisfiedDemand.shrink_to_fit();

    this->unusedTrucks.clear();
    this->unusedTrucks.shrink_to_fit();

    this->unvisitedFarms.clear();
    this->unvisitedFarms.shrink_to_fit();
        
    this->farmsXQuality.clear();
    this->farmsXQuality.shrink_to_fit();

    for (Route *route:this->routes) {
        delete route;
    }
    this->routes.clear();
    this->routes.shrink_to_fit();

    this->problemInstance = nullptr;

//     delete (this->plant);
//     this->plant = nullptr;

}

Solution::Solution(const Solution &s2){

//     recollected = s2.recollected;
//     unsatisfiedDemand = s2.unsatisfiedDemand;

    for (Truck *truck: s2.unusedTrucks){
        Truck *copy = truck;
        unusedTrucks.push_back(copy);
    }

    for (int farm: s2.unvisitedFarms){
        int copy = farm;
        unvisitedFarms.push_back(copy);
    }

    farmsXQuality = s2.farmsXQuality;

    for (Route *route: s2.routes){
        auto *copy = new Route(*route);
        routes.push_back(copy);
    }

    problemInstance = s2.problemInstance;

    plant = 0;
    kilometerCost = s2.kilometerCost;
    seed = s2.seed;
}

void Solution::resetSolution(const Solution &s2) {

//     vector <int> capacitites, recollections;
//     
//     this->recollected = s2.recollected;
//     this->unsatisfiedDemand = s2.unsatisfiedDemand;

    this->unusedTrucks.clear();
    this->unusedTrucks.shrink_to_fit();
    for (Truck *truck: s2.unusedTrucks) {
        Truck *copy = truck;
        this->unusedTrucks.push_back(copy);
    }

    this->unvisitedFarms.clear();
    this->unvisitedFarms.shrink_to_fit();
    for (int farm: s2.unvisitedFarms) {
        int copy = farm;
        this->unvisitedFarms.push_back(copy);
    }

    this->farmsXQuality = s2.farmsXQuality;

    for (Route *route:this->routes) {
        delete route;
    }
    this->routes.clear();
    this->routes.shrink_to_fit();

    for (Route *route: s2.routes) {
        Route *copy = new Route(*route);
        this->routes.push_back(copy);
    }
    
    this->seed = s2.seed;
}

float Solution::random_number(float min, float max){
    float f = (float)rand() / RAND_MAX;
    float randomNumber = min + f * (max - min);
//    thread_local static mt19937 mt(this->seed);
//    thread_local static uniform_real_distribution<double> dist;
//    using pick = uniform_real_distribution<double>::param_type;
//    double randomNumber = dist(mt, pick(min, max));
    return randomNumber;
}

int Solution::random_int_number(int min, int max){
    if(min == max)
        return min;
    int randomNumber = rand()%(max-min + 1) + min;
//    thread_local static mt19937 mt(this->seed);
//    thread_local static uniform_int_distribution<int> dist;
//    using pick = uniform_int_distribution<int>::param_type;
//    int randomNumber = dist(mt, pick(min, max));
    return randomNumber;
}

float Solution::getTotalBenefit() {
    float totalBenefit(0.0);
    float totalDistance(0.0);
    for (Route *r: this->routes) {
        float totalCells(0.0);
        int totalProduction(0);
        for (Trip *t: r->trips){
            totalCells += (t->cells)*(t->production);
            totalProduction += t->production;
            totalDistance += this->kilometerCost * t->distance;
        }
        int index=0;
        for(int q: this->problemInstance->quotas){
		if((totalCells/totalProduction) <= q){ //Ultima actualizacion version 4
                totalBenefit += totalProduction * this->problemInstance->values[index];
                break;
            }
            index++;
        }
    }
    return totalBenefit - totalDistance; 
}

vector<Route *> Solution::getRoutes() {
    return this->routes;
}

int Solution::getNumberOfUnavailableRoutes() {
    int count=0;
    for (Route *route: this->routes) {
        if (!route->trips.empty()) {
            count++;
        }
    }
    return count;
}

void Solution::addFarm(int farm){this->unvisitedFarms.push_back(farm);}

void Solution::addTruck(Truck *truck){this->unusedTrucks.push_back(truck);}

bool Solution::addRoute(int type) {
    if(!this->unusedTrucks.empty()) {
        int routeId((int)this->routes.size() + 1);
        
        Truck *truck = this->getNextTruck();
        //cout << "-------------------------------------------------routeId:  " << routeId << ", truck: " << truck->getId() << ", type: " << type << endl;
        auto route = new Route(routeId, truck, type);
        this->routes.push_back(route);
        this->removeTruck(truck);
        return true;
    }
    else{
        //cout << "ERROR: No quedan camiones!! " << endl;
        return false;
    }
}

void Solution::addTrip(Trip *trip, Route *route) {
    route->trips.push_back(trip);
}

// int Solution::getUnvisitedFarms(int type){
//     int count = 0;
//     for (int farm: this->unvisitedFarms) {
//         if(problemInstance->getType(farm) == type)
//             count++;
//     }
//     return count;
// }

void Solution::insertTrip(Route *route, int index, int node, int type, int cells) {
    
    if(route->trips.size() == 0){
        cout << "Es el unico nodo en la ruta " << endl;
        getchar();
    }
    
    if(index > route->trips.size())
        index = route->trips.size() -1;
    
    Trip *modifiedTrip = route->trips[index];
    route->distance -= modifiedTrip->distance;
    route->benefit -= modifiedTrip->benefit;
    
    Trip *newTrip = this->newTrip(modifiedTrip->initialNode, node, route, type, cells);

    modifiedTrip->initialNode = node;
    modifiedTrip->distance = this->problemInstance->getDistance(modifiedTrip->initialNode, modifiedTrip->finalNode);
    modifiedTrip->benefit = calculateBenefit(modifiedTrip);
    modifiedTrip->production = problemInstance->getNode(modifiedTrip->finalNode)->getProduction();
    modifiedTrip->cells = problemInstance->getNode(modifiedTrip->finalNode)->getCells();
    
    route->distance += modifiedTrip->distance + newTrip->distance;
    route->benefit += modifiedTrip->benefit + newTrip->benefit;
    route->concentratedCells += (newTrip->cells)*(newTrip->production); //Aca se considera la concentracion de celulas.
    
    route->remainingCapacity -= newTrip->production; //Aca de considera la produccion.
    
    if(TyposRestringidos){
        if(route->cType == -1)//{ //Si la ruta no tiene tipo previo
            if(Todos)
                route->cType = this->problemInstance->getNode(node)->getType(); //se asigna tipo del primer cliente
            else{
                if(this->problemInstance->getNode(node)->getType() == 0 || this->problemInstance->getNode(node)->getType() == 2) //Si se incluye alguno de tipo Critico
                    route->cType = this->problemInstance->getNode(node)->getType(); //se asigna tipo del primer cliente
            }
    }
    
    route->trips.insert(route->trips.begin() + index, newTrip);
}

float Solution::calculateBenefit(Trip *trip) { //TODO ¿Como se calcula el beneficio de un trip solito?
    return (kilometerCost * trip->distance);
}

Trip *Solution::newTrip(int node1, int node2, Route *route, int type, int cells) {
    int production;
    float distance(problemInstance->getDistance(node1, node2));
    production = problemInstance->getNode(node2)->getProduction();
    
    auto trip = new Trip(route->getId(), node1, node2, distance, production, type, cells, 0);
    trip->benefit = calculateBenefit(trip); 

    return trip;
}

bool Solution::routeVisitsAtLeastOneFarm(Route *route){ //TODO revisar si sirve
    if(route->trips.size() < 1)
        return false;
    else
        return true;
    
}

bool Solution::routeVisitsMoreThanOneFarm(Route *route){ //TODO revisar si sirve
    if(route->trips.size() > 2)
        return true;
    else
        return false;    
}


bool Solution::isFeasible(int farm, Route *route, int index){ 
    if(TyposRestringidos){
        if (route->cType != -1){ 
            if (Todos){
                if (route->cType != this->problemInstance->getNode(farm)->getType()) //No se puede mezclar tipos
                return false;
            }
            else{
                if(route->cType == 2 && this->problemInstance->getNode(farm)->getType() == 0)
                    return false;
                if(route->cType == 0 && this->problemInstance->getNode(farm)->getType() == 2)
                    return false;
            }
        }
    }
        
    if(route->remainingCapacity < this->problemInstance->getNode(farm)->getProduction()) //No cabe en ninguna posición de la ruta
        return false;
    
    return true;
}

int Solution::getCurrentNode() {
    if (this->routes.back()->trips.empty()) {
        return this->plant;
    }
    return routes.back()->trips.back()->finalNode;
}

Truck *Solution::getNextTruck() {
    return this->unusedTrucks.back();
}

void Solution::deleteRoutes(){
    for (Route *route:this->routes) {
        delete route;
    }
    this->routes.clear();
    this->routes.shrink_to_fit();
}

void Solution::clearRoutes(){
    for (Route *route:this->routes) {
        delete route;
    }
}

void Solution::removeTruck(Truck *truck) {
    auto it = find(this->unusedTrucks.begin(), this->unusedTrucks.end(), truck);
    long index = std::distance(this->unusedTrucks.begin(), it);
    this->unusedTrucks.erase(this->unusedTrucks.begin() + index);
}

void Solution::removeNode(int node) {
    auto it = find(this->unvisitedFarms.begin(), this->unvisitedFarms.end(), node);
    
    long index = std::distance(this->unvisitedFarms.begin(), it);
    this->unvisitedFarms.erase(this->unvisitedFarms.begin() + index);
    this->unvisitedFarms.shrink_to_fit();
}

void Solution::unvisitFarm(int node) {
    this->unvisitedFarms.push_back(node);
    
//     long index = std::distance(this->unvisitedFarms.begin(), it);
//     this->unvisitedFarms.erase(this->unvisitedFarms.begin() + index);
//     this->unvisitedFarms.shrink_to_fit();
}
    
void Solution::visitFarm(int farm) {
    auto it = find(this->unvisitedFarms.begin(), this->unvisitedFarms.end(), farm);
    long index = std::distance(this->unvisitedFarms.begin(), it);
    this->unvisitedFarms.erase(this->unvisitedFarms.begin() + index);
    this->unvisitedFarms.shrink_to_fit();
}

void Solution::removeTrip(int tripIndex, Route *route) {
    
    Trip *currentTrip = route->trips[tripIndex]; // 0-x
    Trip *nextTrip = route->trips[tripIndex + 1];// x-0
    route->distance -= (currentTrip->distance + nextTrip->distance);//0
    route->benefit -= (currentTrip->benefit + nextTrip->benefit);//0
    route->concentratedCells -= (currentTrip->cells)*(currentTrip->production);
    route->remainingCapacity += currentTrip->production;//0
    
    nextTrip->initialNode = currentTrip->initialNode; //x-0 -> 0-0
    nextTrip->distance = this->problemInstance->getDistance(nextTrip->initialNode, nextTrip->finalNode);//0
    nextTrip->benefit = this->calculateBenefit(nextTrip);//0
    
    route->distance += nextTrip->distance;//0
    route->benefit += nextTrip->benefit;//0 //BENEFIT IGUAL A DISTANCIA
    
    route->trips.erase(route->trips.begin() + tripIndex); // borrar 0-x
    delete currentTrip;
    
}

void Solution::updateSolution(Trip *trip, Route *currentRoute){
    currentRoute->distance += trip->distance;   
    currentRoute->benefit += trip->benefit;
    currentRoute->concentratedCells += (trip->cells)*(trip->production);
    currentRoute->type = currentRoute->computeType(problemInstance);
    
    if (trip->finalNode != this->plant) {
        int tripProduction(trip->production);
//         this->recollected[trip->type] += tripProduction;
        currentRoute->remainingCapacity -= tripProduction;
//         int subtracting = tripProduction;
//         this->unsatisfiedDemand[trip->type] -= subtracting;
        
        removeNode(trip->finalNode);
    }
    
    if(TyposRestringidos){
        if(currentRoute->cType == -1){
            if(Todos){
                currentRoute->cType = problemInstance->getNode(trip->finalNode)->getType();
            }
            else{
                if(problemInstance->getNode(trip->finalNode)->getType() == 0 || problemInstance->getNode(trip->finalNode)->getType() == 2){ //En caso de que requiera cambiar el tipo critico
                    currentRoute->cType = problemInstance->getNode(trip->finalNode)->getType();
                }
            }
        }
    }
    return;
}

void Solution::updateSolution2(Trip *trip, Route *currentRoute){
    currentRoute->distance += trip->distance;   
    currentRoute->benefit += trip->benefit;
    currentRoute->concentratedCells += (trip->cells)*(trip->production);
    currentRoute->type = currentRoute->computeType(problemInstance);
    
    if (trip->finalNode != this->plant) {
        int tripProduction(trip->production);
//         this->recollected[trip->type] += tripProduction;
        currentRoute->remainingCapacity -= tripProduction;
//         int subtracting = tripProduction;
//         this->unsatisfiedDemand[trip->type] -= subtracting;
        
    }
    
    if(TyposRestringidos){
        if(currentRoute->cType == -1){
            if(Todos){
                currentRoute->cType = problemInstance->getNode(trip->finalNode)->getType();
            }
            else{
                if(problemInstance->getNode(trip->finalNode)->getType() == 0 || problemInstance->getNode(trip->finalNode)->getType() == 2){ //En caso de que requiera cambiar el tipo critico
                    currentRoute->cType = problemInstance->getNode(trip->finalNode)->getType();
                }
            }
        }
    }
    return;
}

Route * Solution::stepUpdateSolution(Trip *trip, Route *currentRoute, ProblemInstance *problemInstance) {
    currentRoute->distance += trip->distance;   
    currentRoute->benefit += trip->benefit;
    currentRoute->concentratedCells += (trip->cells)*(trip->production);
    currentRoute->type = currentRoute->computeType(problemInstance);
    if(TyposRestringidos){
        if(currentRoute->cType == -1){ //Solo se revisa si non tiene tipo critico asignado
            if(Todos){ 
                currentRoute->cType = problemInstance->getNode(trip->finalNode)->getType();
            }
            else{
                if(problemInstance->getNode(trip->finalNode)->getType() == 0 || problemInstance->getNode(trip->finalNode)->getType() == 2){ //En caso de que requiera cambiar el tipo critico
                    currentRoute->cType = problemInstance->getNode(trip->finalNode)->getType();
                }
            }
        }
    }
    if (trip->finalNode != this->plant) {
        int tripProduction(trip->production);
//         this->recollected[trip->type] += tripProduction;
        currentRoute->remainingCapacity -= tripProduction;
//         int subtracting=tripProduction;
//         this->unsatisfiedDemand[trip->type] -= subtracting;
        removeNode(trip->finalNode);
    }
    else{
        if(this->unvisitedFarms.size() > 0){
            if(addRoute(-1))//Este setea el type, no el cType //TODO: Revisar este uno
                return this->routes.back();
            else
                return NULL;
        }
    }
    return currentRoute;
}


void Solution::updateCriticalType(Route *route){
    int ctype(-1);
    if(Todos){ // Aca basta con mirar el tipo de la primera visita
        ctype = this->problemInstance->getNode(route->trips.at(0)->finalNode)->getType(); 
    }
    else{ // Aca hay que verificar si posee al menos un nodo A ó C
        for(Trip *trip: route->trips){
            if(this->problemInstance->getNode(trip->finalNode)->getType() == 0 || this->problemInstance->getNode(trip->finalNode)->getType() == 2){ //Si posee al menos un nodo tipo A ó tipo C
                ctype = this->problemInstance->getNode(trip->finalNode)->getType();
                break;
            }

        }
    }
    
    route->cType=ctype;
    
}

void Solution::replaceInSolution(Route *newRoute){
    //this->printSolution();
    //newRoute->trips.clear(); //Aca eliminé la ruta
    newRoute->distance = 0.0;   //Aca eliminé la ruta
    newRoute->benefit = 0.0; //Aca eliminé la ruta
    newRoute->concentratedCells = 0.0; //
    for(Trip *trip: newRoute->trips){
        //trip->printAll();
        //this->addTrip(trip, route);
        newRoute->distance += trip->distance;  //Se suma una por una las distancias de los trips
        newRoute->benefit += trip->benefit; //Se suma uno por uno los beneficios de los trips  //Revisar que este beneficio no necesariamente considera el tipo de ruta
        newRoute->concentratedCells += (trip->cells)*(trip->production);
    }
    
//     cout << "RUTAS ANTES : " ;
//     for(Route *route:this->getRoutes()){
//         cout << route->getId() << " ";
//     }
//     cout << endl;
    
    Route *replace;
    int i=0;
    for(Route *route:this->getRoutes()){
        if(route->getId() == newRoute->getId()){
            replace=route;
            break;
        }
        i++;
    }
    
//     replace->printAll();
//     replace->trips.clear();
//     replace->trips.shrink_to_fit();
    delete replace;
    this->routes.erase(this->routes.begin()+i);
    this->routes.insert(this->routes.begin()+i, newRoute);
    //this->routes.push_back(newRoute);
//     cout<<"---------------------------------------------------------------"<< endl;
//     cout << "RUTAS DESPUES : " ;
//     for(Route *route:this->getRoutes()){
//         cout << route->getId() << " ";
//     }
//     cout << endl;
//     this->routes.at(i)->printAll();
//     getchar();
    return;
}

void Solution::check() {
    return;
    set <int> Farms;
    for (Farm * farm: this->problemInstance->farms){
        int copy = farm->getId();
        Farms.insert(copy);
    }
    int totalProduction(0);
    
    for (Route *r: this->routes) {
        int type = r->type;
        int cType = r->cType;
        int size = r->trips.size();
        int contador = 1;
        float distance = 0;
        int benefit = 0;
        
        if (r->trips.size() == 1){
            cout << "ERROR EN RUTA: " << endl;
            cout << "LA RUTA TIENE UN ÚNICO TRIP" << endl;
            getchar();
        }
            
        for (Trip *t: r->trips) {
            //SOLO EL PRIMER Y ULTIMO NODO DEBEN SER LA PLANTA
            if((t->finalNode == 0 && contador!= size) || (t->finalNode != 0 && contador == size) || (t->initialNode != 0 && contador == 0)){
                cout << "ERROR EN RUTA: " << endl;
                r->printAll();
                getchar();
            }
            
            if(t->distance != this->problemInstance->getDistance(t->initialNode, t->finalNode)){
                cout << "ERROR EN RUTA: " << endl;
                cout << "LA DISTANCIA DEL TRIP NO CORRESPONDE: " << endl;
                t->printAll();
            }

            if(t->finalNode == 0 && t->production != this->problemInstance->getNode(t->finalNode)->getProduction()){
                cout << "ERROR EN RUTA: " << endl;
                cout << "LA PRODUCCION DEL TRIP NO CORRESPONDE: " << endl;
                t->printAll();
            }
            
            if(t->initialNode == t->finalNode){
                cout << "ERROR EN RUTA: " << endl;
                cout << "EL TRIP NO CORRESPONDE: " << endl;
                t->printAll();
                r->printAll();
                getchar();
                getchar();
            }

            if(t->finalNode!= this->plant && !Farms.erase(t->finalNode)){
                cout << "ERROR EN RUTA: " << endl;
                cout << "LA GRANJA: " << t->finalNode << "  FUE VISITADA MAS DE UNA VEZ! " << endl;
                r->printAll();
            }

            if(t->finalNode!= this->plant && t->cells==0){
                cout << "ERROR EN RUTA: " << endl;
                cout << "EL TRIP TIENE 0 CELLS! " << endl;
                t->printAll();
                getchar();
            }
            //CHEQUEA TIPO DE LECHE
            if(TyposRestringidos){
                if (Todos){
                    if((contador != size) && (this->problemInstance->getNode(t->finalNode)->getType() != cType)){
                        cout << "ERROR DE TIPO CRITICO EN RUTA (TODOS): " << endl;
                        cout << "TIPO : " << cType << endl;
                        cout << "NODO : " << t->finalNode << " ES DE TIPO: " << this->problemInstance->getNode(t->finalNode)->getType() << endl;
                        r->printAll();
                        getchar();
                    }
                }
                else{
                    if((contador != size) && (this->problemInstance->getNode(t->finalNode)->getType() == 0 && cType == 2) || (this->problemInstance->getNode(t->finalNode)->getType() == 2 && cType == 0) ){
                        cout << "ERROR DE TIPO CRITICO EN RUTA (NO TODOS): " << endl;
                        cout << "TIPO : " << cType << endl;
                        cout << "NODO : " << t->finalNode << " ES DE TIPO: " << this->problemInstance->getNode(t->finalNode)->getType() << endl;
                        r->printAll();
                        getchar();
                    }
                }
            }
            contador++;
            benefit += t->benefit;
            distance += t->distance;
            totalProduction += t->production;
        }
        if(r->benefit != benefit){
            cout << "ERROR EN BENEFICIO TOTAL DE LA RUTA! " << endl;
            //r->printAll();
            cout << r->benefit << " vs " << benefit << endl; 
            getchar();
        }            
        if(r->distance != distance){
            cout << "ERROR EN DISTANCIA TOTAL DE LA RUTA! " << endl;
            cout << r->distance << " vs " << distance << endl; 
            getchar();
        }
        
    }
    if (totalProduction != (problemInstance->qualities[0] + problemInstance->qualities[1] + problemInstance->qualities[2])){
        cout << "No se recoge toda la leche" << endl;
        cout << "totalProduction: " << totalProduction << " problemInstance->qualities[0] + problemInstance->qualities[1] + problemInstance->qualities[2]: " << problemInstance->qualities[0] + problemInstance->qualities[1] + problemInstance->qualities[2] << endl;
    }
    if (Farms.size() > 0){
        cout << "ERROR DE GRANJAS SIN VISITAR: " << endl;
        for (int farm: Farms)
            cout << farm << endl;
        getchar();
    }
}

void Solution::printSolution2(int j, clock_t t0, clock_t tBest, int current_mov) {

    clock_t t2 = clock();
    clock_t timeToBest = ((double) (t2 - t0)) / (CLOCKS_PER_SEC/1000);
    clock_t timeToBest2 = ((double) (t2 - t0)) / (CLOCKS_PER_SEC);
    clock_t timeToBest3 = ((double) (tBest - t0)) / (CLOCKS_PER_SEC);
    
    //Convergence version
    vector<int> litersxtype(3, 0); //vector de tamaño tres inicializado en cero. 
    float totalDistance(0.0);
    int totalTrucks=0;
    for (Route *r: this->routes) {
        int liters = 0;
        for (Trip *t: r->trips){
            totalDistance += this->kilometerCost * t->distance;
            liters+= t->production;
        }
        if(liters>0){
            totalTrucks++;
            litersxtype[r->computeType(this->problemInstance)] +=liters;
        }
    }
    
    cout <<timeToBest2<< " " << timeToBest << " " << timeToBest3 << " " << j << " " << current_mov << " " << totalDistance << " " <<  totalDistance*this->kilometerCost << " ";
    
    

    for(int q = 0; q < this->problemInstance->quotas.size(); q++){
        cout << litersxtype[q] << " ";
    }
    

    cout << totalTrucks << " " << getTotalBenefit() << endl;
}

void Solution::printSolution() {
    cout << endl <<  "Cantidad mínima a recoger (litros): " << endl;
    for (int d: this->problemInstance->qualities) {
        cout << d << " ";
    }
    
    cout << endl <<  "Valor por tipo: " << endl;
    for (float v: this->problemInstance->values) {
        cout << v << " ";
    }

    cout << endl <<  "Quotas por tipo: " << endl;
    for (int q: this->problemInstance->quotas) {
        cout << q << " ";
    }
    
    cout << endl << "Camiones: " << this->problemInstance->trucks.size() << endl;
    cout << "Capacidad (litros): " << this->problemInstance->trucks[0]->getCapacity() << endl;
    
    cout << endl << "Resultados:";
    
    for(Route *r: this->routes){
        cout << endl << "Muestra Ruta Ordenada " << r->getId() << " [" << r->distance << "/" << r->benefit << "]: " << endl;
        for (Trip *t: r->trips){
                cout << t->finalNode << "/" << t->distance << "/" << t->cells << "/" << t->production << " " << endl;
        }
    }
    cout << endl;

    float totalDistance=0.0;
    float totalBenefit=0.0;
    vector<int> litersxtype(3, 0); //TODO a la mala el 3
    int routeThatVisits[this->problemInstance->getNumberOfNodes()+1];
    for (int i=0; i<this->problemInstance->getNumberOfNodes(); i++)
	    routeThatVisits[i] = -1;
    int shortestRouteId=0, largestRouteId=0;
    int shortestRouteSize=this->problemInstance->getNumberOfNodes(), largestRouteSize=0;
    
    for ( Route *r: this->routes ) {
        float totalCells(0.0);
        int totalProduction(0);
        if ( r->trips.size() > largestRouteSize ) {
            largestRouteId = r->getId();
            largestRouteSize = r->trips.size();
        }
        if ( (r->trips.size() < shortestRouteSize) && (r->trips.size() != 0)){
            shortestRouteId = r->getId();
            shortestRouteSize = r->trips.size();
        }
            
        
        for (Trip *t: r->trips){
            totalCells += (t->cells)*(t->production);
            totalProduction += t->production;
            totalDistance += this->kilometerCost * t->distance;
            routeThatVisits[t->finalNode] = r->id;
        }
        cout << "Ruta: " << r->id << ", totalCells: " << totalCells << ", totalProduction: " << totalProduction << ", totalDistance : " << totalDistance << endl; 
        
        int index=0;
        for(int q: this->problemInstance->quotas){
            if((totalCells/totalProduction) <= q){//Ultima actualizacion version 4
                cout << "q: " << q << " this->problemInstance->values[index]: " << this->problemInstance->values[index] << endl;
                totalBenefit += totalProduction * this->problemInstance->values[index];
                break;
            }
            index++;
        }
        
        cout << totalProduction << " litros de leche " << index+1 << " llegan en Camion " << r->truck->getId() << endl;
        litersxtype[index] += totalProduction;
        
    }
    int totalMilk=0;
    for (int i=0 ; i<this->problemInstance->quotas.size(); i++){
        cout << "En total llegan " << litersxtype[i] << " litros leche tipo " << i+1 << " la planta" << endl;
        totalMilk += litersxtype[i];
    }
    
    cout << "En total llegan " << totalMilk << " litros de leche. " << endl;
    
    
    for(int i=1; i< this->problemInstance->getNumberOfNodes(); i++){ //Descarto el depósito.
        if(routeThatVisits[i] == -1){
            cout << "La granja: " << i <<" no es visitada!" << endl;
        }
        cout << "La granja: " << i << " es visitada por la ruta:"  << routeThatVisits[i] << endl;
    }
    
    cout << "La ruta más larga es la ruta: " << largestRouteId << " que tiene: " << largestRouteSize-1 << endl;
    
    cout << "La ruta más corta es la ruta: " << shortestRouteId << " que tiene: " << shortestRouteSize-1 << endl;
    
    cout << endl;
    cout << "COSTO_TPTE = " << totalDistance << endl;
    cout << "INGRESO_LECHE = " << totalBenefit << endl;
    cout << "F.O. = " << getTotalBenefit() << endl;
}

void Solution::alwayscheck() {
    
    set <int> Farms;
    for (Farm * farm: this->problemInstance->farms){
        int copy = farm->getId();
        Farms.insert(copy);
    }
    int totalProduction(0);
    
    for (Route *r: this->routes) {
        int type = r->type;
        int cType = r->cType;
        int size = r->trips.size();
        int contador = 1;
        float distance = 0;
        int benefit = 0;
        
        if (r->trips.size() == 1){
            cout << "ERROR EN RUTA: " << endl;
            cout << "LA RUTA TIENE UN ÚNICO TRIP" << endl;
            getchar();
        }
            
        for (Trip *t: r->trips) {
            //SOLO EL PRIMER Y ULTIMO NODO DEBEN SER LA PLANTA
            if((t->finalNode == 0 && contador!= size) || (t->finalNode != 0 && contador == size) || (t->initialNode != 0 && contador == 0)){
                cout << "ERROR EN RUTA: " << endl;
                r->printAll();
                getchar();
            }
            
            if(t->distance != this->problemInstance->getDistance(t->initialNode, t->finalNode)){
                cout << "ERROR EN RUTA: " << endl;
                cout << "LA DISTANCIA DEL TRIP NO CORRESPONDE: " << endl;
                t->printAll();
            }

            if(t->finalNode == 0 && t->production != this->problemInstance->getNode(t->finalNode)->getProduction()){
                cout << "ERROR EN RUTA: " << endl;
                cout << "LA PRODUCCION DEL TRIP NO CORRESPONDE: " << endl;
                t->printAll();
            }
            
            if(t->initialNode == t->finalNode){
                cout << "ERROR EN RUTA: " << endl;
                cout << "EL TRIP NO CORRESPONDE: " << endl;
                t->printAll();
                r->printAll();
                getchar();
                getchar();
            }

            if(t->finalNode!= this->plant && !Farms.erase(t->finalNode)){
                cout << "ERROR EN RUTA: " << endl;
                cout << "LA GRANJA: " << t->finalNode << "  FUE VISITADA MAS DE UNA VEZ! " << endl;
                r->printAll();
            }

            if(t->finalNode!= this->plant && t->cells==0){
                cout << "ERROR EN RUTA: " << endl;
                cout << "EL TRIP TIENE 0 CELLS! " << endl;
                t->printAll();
                getchar();
            }
            //CHEQUEA TIPO DE LECHE
            if(TyposRestringidos){
                if (Todos){
                    if((contador != size) && (this->problemInstance->getNode(t->finalNode)->getType() != cType)){
                        cout << "ERROR DE TIPO CRITICO EN RUTA (TODOS): " << endl;
                        cout << "TIPO : " << cType << endl;
                        cout << "NODO : " << t->finalNode << " ES DE TIPO: " << this->problemInstance->getNode(t->finalNode)->getType() << endl;
                        r->printAll();
                        getchar();
                    }
                }
                else{
                    if((contador != size) && (this->problemInstance->getNode(t->finalNode)->getType() == 0 && cType == 2) || (this->problemInstance->getNode(t->finalNode)->getType() == 2 && cType == 0) ){
                        cout << "ERROR DE TIPO CRITICO EN RUTA (NO TODOS): " << endl;
                        cout << "TIPO : " << cType << endl;
                        cout << "NODO : " << t->finalNode << " ES DE TIPO: " << this->problemInstance->getNode(t->finalNode)->getType() << endl;
                        r->printAll();
                        getchar();
                    }
                }
            }
            contador++;
            benefit += t->benefit;
            distance += t->distance;
            totalProduction += t->production;
        }
        if(r->benefit != benefit){
            cout << "ERROR EN BENEFICIO TOTAL DE LA RUTA! " << endl;
            //r->printAll();
            cout << r->benefit << " vs " << benefit << endl; 
            getchar();
        }            
        if(r->distance != distance){
            cout << "ERROR EN DISTANCIA TOTAL DE LA RUTA! " << endl;
            cout << r->distance << " vs " << distance << endl; 
            getchar();
        }
        
    }
    if (totalProduction != (problemInstance->qualities[0] + problemInstance->qualities[1] + problemInstance->qualities[2])){
        cout << "No se recoge toda la leche" << endl;
        cout << "totalProduction: " << totalProduction << " problemInstance->qualities[0] + problemInstance->qualities[1] + problemInstance->qualities[2]: " << problemInstance->qualities[0] + problemInstance->qualities[1] + problemInstance->qualities[2] << endl;
    }
    if (Farms.size() > 0){
        cout << "ERROR DE GRANJAS SIN VISITAR: " << endl;
        for (int farm: Farms)
            cout << farm << endl;
        getchar();
    }
    cout<< "Solution checked! " << endl;
}
