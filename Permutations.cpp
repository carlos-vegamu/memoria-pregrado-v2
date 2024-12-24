#include "Permutations.h"
#include <stdexcept>

std::array<int, 4> Permutations::getPermutationById(int id) {
    // Predefined list of all 24 permutations
    static const std::array<std::array<int, 4>, 24> permutations = {{
        {0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, 
        {0, 3, 1, 2}, {0, 3, 2, 1}, {1, 0, 2, 3}, {1, 0, 3, 2}, 
        {1, 2, 0, 3}, {1, 2, 3, 0}, {1, 3, 0, 2}, {1, 3, 2, 0}, 
        {2, 0, 1, 3}, {2, 0, 3, 1}, {2, 1, 0, 3}, {2, 1, 3, 0}, 
        {2, 3, 0, 1}, {2, 3, 1, 0}, {3, 0, 1, 2}, {3, 0, 2, 1}, 
        {3, 1, 0, 2}, {3, 1, 2, 0}, {3, 2, 0, 1}, {3, 2, 1, 0}
    }};

    // Validate ID
    if (id < 0 || id >= static_cast<int>(permutations.size())) {
        throw std::out_of_range("Invalid ID: Must be between 0 and 23.");
    }

    // Return the permutation corresponding to the given ID
    return permutations[id];
}
