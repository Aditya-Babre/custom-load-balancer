#include "httplib.h"
#include <curl/curl.h>
#include <iostream>
#include <vector>
#include <mutex>
#include <thread>
#include <chrono>
#include <unordered_map>
using namespace std;

struct Microservice {
    string url;
    string type;   
    bool healthy;
    int activeConnections;

    Microservice(const string& u, const string& t, bool h = true, int c = 0)
        : url(u), type(t), healthy(h), activeConnections(c) {}
};

vector<Microservice> services = {
    Microservice("http://localhost:5001", "sensor"),
    Microservice("http://localhost:5002", "sensor"),
    Microservice("http://localhost:5003", "sensor"),
    Microservice("http://localhost:5005", "analytics"),
};

mutex lbMutex;

unordered_map<string, int> typeIndex;

// CURL Helpers
size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

bool performRequest(const string& url, const string& body, string& response) {
    CURL* curl = curl_easy_init();
    if (!curl) return false;

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    return (res == CURLE_OK);
}

bool performGetRequest(const string& url, string& response) {
    CURL* curl = curl_easy_init();
    if (!curl) return false;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    return (res == CURLE_OK);
}

// Health Check 
void healthCheck() {
    while (true) {
        for (auto& service : services) {
            string response;
            bool ok = performGetRequest(service.url + "/health", response);

            lock_guard<mutex> lock(lbMutex);
            service.healthy = ok;
            cout << " Health check " << service.url 
                      << " (" << service.type << ") -> " 
                      << (ok ? "Healthy " : "Unhealthy ") << endl;
        }
        this_thread::sleep_for(chrono::seconds(7));
    }
}


Microservice* getNextServiceByType(const string& type) {
    lock_guard<mutex> lock(lbMutex);
    int n = services.size();
    if (n == 0) return nullptr;

    int& idx = typeIndex[type];  
    int attempts = 0;

    while (attempts < n) {
        Microservice& svc = services[idx];
        idx = (idx + 1) % n;

        if (svc.healthy && svc.type == type) {
            return &svc;
        }
        attempts++;
    }
    return nullptr;
}

int main() {
    httplib::Server svr;

    svr.Post("/sensor", [](const httplib::Request& req, httplib::Response& res) {
        Microservice* svc = getNextServiceByType("sensor");
        if (!svc) {
            res.status = 503;
            res.set_content("No healthy sensor service available", "text/plain");
            return;
        }

        cout << "➡ Forwarding sensor request to: " << svc->url << endl;
        string response;
        if (performRequest(svc->url + "/data", req.body, response)) {
            res.status = 200;
            res.set_content(response, "application/json");
        } else {
            res.status = 502;
            res.set_content("Failed to reach sensor backend", "text/plain");
        }
    });

    svr.Post("/analytics", [](const httplib::Request& req, httplib::Response& res) {
        Microservice* svc = getNextServiceByType("analytics");
        if (!svc) {
            res.status = 503;
            res.set_content("No healthy analytics service available", "text/plain");
            return;
        }

        cout << "➡ Forwarding analytics request to: " << svc->url << endl;
        string response;
        if (performRequest(svc->url + "/data", req.body, response)) {
            res.status = 200;
            res.set_content(response, "application/json");
        } else {
            res.status = 502;
            res.set_content("Failed to reach analytics backend", "text/plain");
        }
    });

    // LB Health
    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("Load Balancer OK", "text/plain");
    });

    thread checker(healthCheck);
    checker.detach();

    cout << "Load Balancer running at http://localhost:port\n";
    svr.listen(local_ip, port);

    return 0;
}
