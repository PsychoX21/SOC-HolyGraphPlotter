#include <iostream>
#include <memory>
#include <string>
#include <vector>

// 1. Operator Overloading & Function Overloading
class Vector2 {
public:
    float x, y;

    Vector2(float x = 0.0f, float y = 0.0f) : x(x), y(y) {}

    // Operator Overloading (+)
    Vector2 operator+(const Vector2& other) const {
        return Vector2(x + other.x, y + other.y);
    }

    // Operator Overloading (*) for scalar multiplication
    Vector2 operator*(float scalar) const {
        return Vector2(x * scalar, y * scalar);
    }

    // Operator Overloading (<<) for easy printing
    friend std::ostream& operator<<(std::ostream& os, const Vector2& vec) {
        os << "(" << vec.x << ", " << vec.y << ")";
        return os;
    }
};

// Function Overloading
void printValue(int val) {
    std::cout << "Integer value: " << val << std::endl;
}

void printValue(double val) {
    std::cout << "Double value: " << val << std::endl;
}

void printValue(const std::string& val) {
    std::cout << "String value: " << val << std::endl;
}

// 2. RAII (Resource Acquisition Is Initialization)
class ResourceTracker {
private:
    std::string name;
public:
    ResourceTracker(const std::string& resName) : name(resName) {
        std::cout << "[RAII] Resource '" << name << "' ACQUIRED." << std::endl;
    }
    ~ResourceTracker() {
        std::cout << "[RAII] Resource '" << name << "' RELEASED (Destructor called automatically)." << std::endl;
    }
    void doWork() const {
        std::cout << "[RAII] Doing work with '" << name << "'." << std::endl;
    }
};

// 3. Templates Preview
template <typename T>
class Box {
private:
    T contents;
public:
    Box(T val) : contents(val) {}
    T getContents() const { return contents; }
    void setContents(T val) { contents = val; }
};

template <typename T>
void swapValues(T& a, T& b) {
    T temp = a;
    a = b;
    b = temp;
}

// 4. References & Pass-by-reference demo
void modifyValue(int& ref) { // Lvalue reference
    ref += 10;
}

void processValue(int&& rref) { // Rvalue reference
    std::cout << "Processing temporary rvalue: " << rref << std::endl;
}

int main() {
    std::cout << "WEEK 0: C++ REFRESHER\n" << std::endl;

    // 1. References
    std::cout << "1. References" << std::endl;
    int original = 5;
    modifyValue(original);
    std::cout << "Modified original (via reference): " << original << std::endl;
    processValue(100); // 100 is an rvalue temp
    std::cout << std::endl;

    // 2. RAII (Resource Acquisition Is Initialization)
    std::cout << "2. RAII" << std::endl;
    {
        ResourceTracker tracker("DatabaseConnection");
        tracker.doWork();
    } // tracker goes out of scope here; memory/connection is automatically freed
    std::cout << std::endl;

    // 3. Smart Pointers
    std::cout << "3. Smart Pointers" << std::endl;
    // unique_ptr: Exclusive ownership
    {
        std::unique_ptr<ResourceTracker> uPtr = std::make_unique<ResourceTracker>("ExclusiveResource");
        uPtr->doWork();
    } // Auto-freed
    
    // shared_ptr: Shared ownership
    std::shared_ptr<ResourceTracker> sPtr1 = std::make_shared<ResourceTracker>("SharedResource");
    {
        std::shared_ptr<ResourceTracker> sPtr2 = sPtr1; // Reference count = 2
        std::cout << "Shared pointer ref count: " << sPtr1.use_count() << std::endl;
    } // sPtr2 goes out of scope; count = 1. Not freed yet.
    std::cout << "Shared pointer ref count after scope: " << sPtr1.use_count() << std::endl;
    
    // weak_ptr: Prevent circular references, doesn't increase ref count
    std::weak_ptr<ResourceTracker> wPtr = sPtr1;
    if (auto tempSPtr = wPtr.lock()) {
        std::cout << "Weak ptr resolved successfully. Ref count: " << tempSPtr.use_count() << std::endl;
    }
    sPtr1.reset(); // Destroying final owner. Resource is released here.
    if (wPtr.expired()) {
        std::cout << "Weak ptr expired as expected." << std::endl;
    }
    std::cout << std::endl;

    // 4. Operator & Function Overloading
    std::cout << "4. Overloading" << std::endl;
    Vector2 v1(2.0f, 3.0f);
    Vector2 v2(1.5f, 4.5f);
    Vector2 sum = v1 + v2;
    Vector2 scaled = v1 * 2.0f;
    std::cout << "v1: " << v1 << ", v2: " << v2 << std::endl;
    std::cout << "v1 + v2 = " << sum << std::endl;
    std::cout << "v1 * 2 = " << scaled << std::endl;

    printValue(10);
    printValue(3.14159);
    printValue(std::string("Hello Overloading"));
    std::cout << std::endl;

    // 5. Templates Preview
    std::cout << "5. Templates" << std::endl;
    Box<int> intBox(123);
    Box<std::string> strBox("Template Power");
    std::cout << "intBox: " << intBox.getContents() << std::endl;
    std::cout << "strBox: " << strBox.getContents() << std::endl;

    int a = 1, b = 2;
    std::cout << "Before swap: a = " << a << ", b = " << b << std::endl;
    swapValues(a, b);
    std::cout << "After swap: a = " << a << ", b = " << b << std::endl;

    return 0;
}
