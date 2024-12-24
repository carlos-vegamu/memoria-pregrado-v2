#ifndef PERMUTATIONS_H
#define PERMUTATIONS_H

#include <array>

class Permutations {
public:
    // Method to return a permutation based on a given ID
    static std::array<int, 4> getPermutationById(int id);
};

#endif