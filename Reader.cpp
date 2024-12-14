#include "Reader.h"
#include "algorithm"

Reader::Reader(string option): filePath("Instances/instancia" + string(option) + ".mcgb") {}

Reader::~Reader() { /*cout << "Deleting File Reader" << endl; */}


ProblemInstance *Reader::readInputFile() {
    bool debug=true;
    ProblemInstance *problemInstance;

    string filePath = this->filePath;
    input.open(filePath);

    if (!input.is_open()) {
        cerr << "Could not open the file: " << filePath << std::endl;
        exit(EXIT_FAILURE);
    }

//    string line;
//    getline(input, line);
    if(debug) cout << "Reading: " << filePath << endl;

    vector<string> data;

    this->findDef("Nodos:=");
    problemInstance = this->createInstance();
    if(debug) cout << "End createInstance! " << endl;
    
    this->findDef("Q:=");
    this->readTrucks(problemInstance);
    if(debug) cout << "End readTrucks! " << endl;
        
    this->findDef("D:=");
    this->readQualities(problemInstance);
    if(debug) cout << "End readQualities! " << endl;

    this->findDef("V:=");
    this->readValues(problemInstance);
    if(debug) cout << "End readValues! " << endl;

    this->findDef("U:=");
    this->readQuotas(problemInstance);
    if(debug) cout << "End readQuotas! " << endl;
    
    this->findDef(":=");
    this->readFarms(problemInstance);
    if(debug) cout << "End readFarms! " << endl;
    
    this->findDef(":=");
    this->readDistances(problemInstance);
    if(debug) cout << "End readDistances! " << endl;
    
    input.close();
    if(debug) cout << "End Reading! " << endl;
    return problemInstance;
}

void Reader::findDef(string def) {
    string word;
    while (true) {
        input >> word;
        if (word.find(def) != std::string::npos) {
            break;
        }
    }
}

ProblemInstance *Reader::createInstance() {
    string node;
    int matrix_size(1); //Considerando la planta
    input >> node;
    while (true) {
        input >> node;
        matrix_size++;
        if (node.find(';') != std::string::npos) {
            break;
        }
    }
    auto *problemInstance = new ProblemInstance(matrix_size); //genera el espacio para la matriz
    return problemInstance;
}

void Reader::readTrucks(ProblemInstance *problemInstance) {
    string id;
    int capacity;
    int cont=0;
    while (true) {
        input >> id;
        if (id.find(';') != std::string::npos) {
            break;
        }
        input >> capacity;
        cont++;
//         cout << "Capacity: " << capacity << endl;
        
        auto *truck = new Truck(stoi(id), capacity);
        problemInstance->addTruck(truck);
    }
//    if(cont<2){
//        auto *truck = new Truck(2, capacity);
//        problemInstance->addTruck(truck);
//    }
    
    std::random_shuffle(problemInstance->trucks.begin(), problemInstance->trucks.end());
//     cout << "Se contaron: " <<  problemInstance->trucks.size() << " camiones." << endl;
//     getchar();
}

void Reader::readQualities(ProblemInstance *problemInstance) {
    string dda;
    while (true) {
        input >> dda;
        if (dda.find(';') != std::string::npos) {
            break;
        }
        problemInstance->addQuality(stoi(dda));
    }
}

void Reader::readValues(ProblemInstance *problemInstance) {
    string value;
    while (true) {
        input >> value;
        if (value.find(';') != std::string::npos) {
            break;
        }
        problemInstance->addValue(stof(value));
    }
}

void Reader::readQuotas(ProblemInstance *problemInstance) {
    string quota;
    while (true) {
        input >> quota;
        if (quota.find(';') != std::string::npos) {
            break;
        }
        problemInstance->addQuota(stoi(quota));
    }
}


void Reader::readFarms(ProblemInstance *problemInstance) {
    string id;
    int production;
    int type;
    int cells;
    input >> id >> production; //planta
    auto *plant = new Plant(0, 0, 0);
    problemInstance->addPlant(plant);
    while (true) {
        input >> id;
        if (id.find(';') != std::string::npos) {
            problemInstance->sortFarms();
            break;
        }
        input >> production >> type >> cells;
//         cout << "production: " << production << ", type: " << type << "cells: " << cells << endl;
        auto *farm = new Farm(stoi(id), production, type-1, cells);
        problemInstance->addFarm(farm);
    }
//     cout << "farms.size(): " << problemInstance->farms.size() << endl;
//     getchar();    
}

void Reader::readDistances(ProblemInstance *problemInstance) {
    string id;
    string distance;
    int count1 = -1;
    while (true) {
        int count = 0;
        count1++;
        input >> id;
        //cout << "id: " << id << endl;
        if (id.find(';') != std::string::npos) {
            break;
        }
        while (count <= problemInstance->getNumberOfNodes()) {
//             cout << "problemInstance->getNumberOfNodes(): " << problemInstance->getNumberOfNodes() << endl;
            input >> distance;
//             cout << count<< ": " << distance << endl;
            if (id == "1000") {
                id = "0";
            }
            if (distance == ".") {
                distance = "0";
            }
            
            //problemInstance->setDistance(stoi(id), problemInstance->getNode(count)->getId(), stof(distance));
            problemInstance->setDistance(count1, count, stof(distance));
            count++;
        }
    }
}
