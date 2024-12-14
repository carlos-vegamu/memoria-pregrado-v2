#pragma once
#include <iostream>
#include <vector>

using namespace std;

class Node {
private:
    int id;
    int production;
    int type;
    int cells;
public:
    void setId(int id);
    int getId() const;    
    void setProduction(int production);
    int getProduction() const;
    void setType(int type); 
    int getType() const;
    void setCells(int cells); 
    int getCells() const;
    
    int getTypeIndex() const;
    
    Node *getNode(int id);
    
    bool operator==(const Node& node) const{
        return this->getId() == node.getId();
    }
    bool operator!=(const Node& node) const{
        return !operator==(node);
    }
};

class Plant: public Node {
private:
public:
    Plant(int id, int production, int type);
    ~Plant();
    
    void printAll();
};


class Farm: public Node {
private:
public:
    Farm(int id, int production, int type, int cells);
    ~Farm();
    
    void printAll();
};

bool sortByType(const Farm *n1, const Farm *n2);
