#include "Node.h"

void Node::setId(int id) {
    this->id = id; 
}

int Node::getId() const {
    return this->id; 
}

void Node::setProduction(int production) {
    this->production = production; 
}

int Node::getProduction() const {
    return this->production; 
}

void Node::setType(int type) {
    this->type = type; 
}

int Node::getType() const {
    return this->type; 
}

void Node::setCells(int cells) {
    this->cells = cells; 
}

int Node::getCells() const {
    return this->cells; 
}

int Node::getTypeIndex() const {
    return (this->type-1);  //Sirve al usar arreglos para los diferentes tipos de leche 0->tipo 1, 1->tipo 2, 2->tipo3.
}

Plant::Plant(int id, int production, int type){
    this->setId(id);
    this->setProduction(production);
    this->setType(type);
}

Plant::~Plant() = default;

Farm::Farm(int id, int production, int type, int cells){
    this->setId(id);
    this->setProduction(production);
    this->setType(type);
    this->setCells(cells);
}

Farm::~Farm() = default;

void Plant::printAll() {
    cout << "Plant:  " << this->getId() <<
    "\tT: " << this->getType() <<
    "\tP: " << this->getProduction() << endl;
    return;
}

void Farm::printAll() {
    cout << "Farm:  " << this->getId() <<
    "\tP: " << this->getProduction() <<
    "\tT: " << this->getType() <<
    "\tC: " << this->getCells() << endl;
    return;
}

bool sortByType(const Farm *n1, const Farm *n2){
    return n1->getType() < n2->getType(); 
}

