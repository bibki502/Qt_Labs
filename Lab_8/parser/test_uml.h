#include <string>

class Engine {
private:
    int power;
public:
    void start();
    void stop();
};

class Vehicle {
protected:
    int speed;
    Engine engine;
public:
    void move();
    int getSpeed() const;
};

class Car : public Vehicle {
private:
    std::string model;
    int doors = 4;
public:
    void honk();
    void openDoor(int index) {
        speed = 0;
    }
};