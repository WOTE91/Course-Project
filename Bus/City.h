#pragma once
#include <cmath>
#include "Map.h"
#include "Search.h"
#include "Route.h"
#include <unordered_map>
#include <fstream>
#include <algorithm>
struct Plan
{
    bool success = false;
    int price = 0;
    int time = 0;
    int transfer = 0;
    std::vector<int> prices;
    std::vector<int> times;
    std::vector<std::vector<int>> path;
};
struct Place
{
    int id;
    std::string name;
    int x;
    int y;
    int stationID;
};
struct Line
{
    int busID;
    int price;
    std::vector<int> station;
    std::vector<int> time;
};
class City
{
private:
    std::vector<Place> places;
    std::unordered_map<std::string, int> nameToID;
    std::vector<std::string> IDtoName;
    std::vector<Line> lines;
    std::vector<std::unordered_map<int, int>> walkTime;
    Map map;
    Search searcher;
public:
    City();
    bool readPlace(const std::string& filename);
    bool readLines(const std::string& filename);
    bool readWalk(const std::string& filename);
    int getWalkTime(int from, int to) const;
    void buildWalk();
    void buildGraph();
    int getID(const std::string& name) const;
    std::string getName(int id) const;
    std::vector<std::string> search(std::string query);
    const std::vector<Place>& all() const {return places;}
    Station node(int u) const {return map.getStation(u);}
    const auto& buses() const { return lines; }
    const auto& walks() const { return walkTime; }
    std::unordered_map<int,int> accessStops(int id) const;
    int coverage(int id) const;
    Plan solve(std::vector<int> ids, int type, bool optimize);
};

