#include <iostream>
#include <mutex>
#include <thread>
#include <chrono>
#include <random>
#include <sstream>   

static std::string itos(int v) { std::ostringstream os; os << v; return os.str(); }

struct Fork {
    int id;
    std::mutex m;
    explicit Fork(int i) : id(i) {}
};

class Philosopher {
public:
    Philosopher(int id, Fork& left, Fork& right, int eatRounds)
        : id_(id), left_(left), right_(right), rounds_(eatRounds),
        rng_(std::random_device{}()), distThink_(100, 300), distEat_(80, 200) {
    }

    void operator()() {
        for (int r = 1; r <= rounds_; ++r) {
            think();
            eatOnce(r);
        }
        log("done.");
    }

private:
    int id_;
    Fork& left_;
    Fork& right_;
    int rounds_;
    std::mt19937 rng_;
    std::uniform_int_distribution<int> distThink_, distEat_;

    void think() {
        log("thinking...");
        std::this_thread::sleep_for(std::chrono::milliseconds(distThink_(rng_)));
    }

    void eatOnce(int round) {
        // Asymmetric ordering avoids deadlock:
        Fork* first = (id_ == 0) ? &left_ : &right_;
        Fork* second = (id_ == 0) ? &right_ : &left_;

        first->m.lock();
        log(std::string("picked up Fork-") + itos(first->id));

        second->m.lock();
        log(std::string("picked up Fork-") + itos(second->id) +
            "  | EATING (round " + itos(round) + ")");

        std::this_thread::sleep_for(std::chrono::milliseconds(distEat_(rng_)));

        second->m.unlock();
        log(std::string("put down Fork-") + itos(second->id));

        first->m.unlock();
        log(std::string("put down Fork-") + itos(first->id));
    }

    void log(const std::string& msg) {
        static std::mutex coutMutex;
        std::lock_guard<std::mutex> lk(coutMutex);
        std::cout << "Phil-" << id_ << ": " << msg << std::endl;
    }
};

int main() {
    Fork f0(0), f1(1);
    Philosopher p0(0, f0, f1, 5);
    Philosopher p1(1, f1, f0, 5);

    std::thread t0(std::ref(p0));
    std::thread t1(std::ref(p1));
    t0.join();
    t1.join();

    std::cout << "Simulation finished without deadlock.\n";
    return 0;
}
