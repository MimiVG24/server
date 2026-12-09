#include <cstdio>
#include <string>
#include <iostream>
#include <filesystem>
#include <queue>
#include <thread>
#include <optional>
#include <mutex>

namespace fs = std::filesystem;

std::string runScript(const std::string& path) {
    FILE* pipe = _popen(path.c_str(), "r"); // creates a pipe between this and a child process that runs the 
    // script in the end file of path and opens it for read at which read end it put the string (std::cout) returned from the 
    // child process
    if(!pipe) return "error: could not run process";

    std::string result;
    char buf[256]; // one line
    while(fgets(buf, sizeof(buf), pipe)) {
        result += buf;
    }
    // pushes the string the child process returned to result (fgets gets from the read end of the pipe)
    _pclose(pipe); // closing the pipe after the child porcess terminates
    return result;
}

enum class RequestType {
    NONE,
    GET,
    POST
};

class Server {
    private:
    fs::path root;
    public:
    Server(const std::string& root) : root(root) {}
    std::string handleRequest(const std::string& siteName, RequestType request) {
        std::string requestFileName("default");
        std::string errorMes = "error: ivalid request for " + siteName + '\n';

        if (request == RequestType::GET) requestFileName = "GET.exe";
        else if (request == RequestType::POST) requestFileName = "POST.exe";
        fs::path website = root / siteName;
        fs::path fullPath = website / requestFileName;

        if(!fs::exists(fullPath)) return errorMes;

        std::string path = fullPath.string();
        return runScript(path);
    }
};

template <typename T>
class threadSafeQueue {
    private: 
    std::queue<T> queue;
    std::mutex mtx;
    public:
    void push(const T& elem) {
        std::lock_guard lock(mtx);
        queue.push(elem); 
    }
    std::optional<T> pop() {
        std::lock_guard lock(mtx);
        if(queue.empty()) return std::nullopt;
        else {
            T elem = queue.front();
            queue.pop();
            return elem;
        }
    }
};

int main() {

    std::string root = "websites";
    Server server(root);
    std::mutex coutMutex;

    struct Request {std::string website; RequestType request;};
    std::vector<Request> requests = {
        {"ilovenumberfive.com", RequestType::GET}, 
        {"ilovenumberfive.com", RequestType::NONE},
        {"ilovenumberfive.com", RequestType::POST},
        {"ilovenumberseven.com", RequestType::GET},
        {"ilovenumberseven.com", RequestType::POST},
        {"ilovenumberfive.com", RequestType::GET},
        {"ilovenumberseven.com", RequestType::POST},
        {"ilovenumberfive.com", RequestType::GET},
        {"ilovenumberseven.com", RequestType::GET},
        {"ilovenumberfive.com", RequestType::POST},
        {"ilovenumberseven.com", RequestType::GET},
        {"ilovenumberseven.com", RequestType::POST},
        {"ilovenumberfive.com", RequestType::GET},
        {"ilovenumberfive.com", RequestType::POST}
    };

    threadSafeQueue<Request> jobs;
    for(auto& r : requests) jobs.push(r); // simulates a client sending many requests

    std::vector<std::thread> pool; // 4 threads distributing and executing the requests from the client
    for(size_t i = 0; i < 4; ++i) {
        pool.emplace_back([&] {
            while(auto r = jobs.pop()) {
                std::string result = server.handleRequest(r->website, r->request);
                std::lock_guard l(coutMutex);
                std::cout << result << std::endl;
            }
        }); // emplace_back doesnt wait for each thread to go through the while loop so the requests get 
            // distributed accross all 4 threads
    }

    for(auto& t : pool) t.join();
    // waiting for the threads so main doesnt finish before them

    return 0;
}
