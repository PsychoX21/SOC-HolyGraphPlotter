#include <iostream>
#include <vector>

void causeOutOfBounds() {
    std::cout << "\n--- Triggering Out-of-Bounds Access ---" << std::endl;
    int arr[5] = {1, 2, 3, 4, 5};
    // Accessing index 5 (which is out of bounds for size 5)
    std::cout << "Element at index 5: " << arr[5] << std::endl; 
}

void causeMemoryLeak() {
    std::cout << "\n--- Triggering Memory Leak ---" << std::endl;
    int* leakedArray = new int[100];
    leakedArray[0] = 42;
    // We exit the function without calling delete[] leakedArray
    std::cout << "Allocated 100 ints, now losing pointer to it (leaking memory)." << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "=== Sanitizer Demo ===" << std::endl;
    std::cout << "Usage: run with 'bounds' or 'leak' argument" << std::endl;

    if (argc < 2) {
        std::cout << "No arguments provided. Running both demos..." << std::endl;
        causeOutOfBounds();
        causeMemoryLeak();
        return 0;
    }

    std::string mode = argv[1];
    if (mode == "bounds") {
        causeOutOfBounds();
    } else if (mode == "leak") {
        causeMemoryLeak();
    } else {
        std::cerr << "Unknown mode: " << mode << std::endl;
    }

    return 0;
}
