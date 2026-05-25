#include <iostream>
#include <vector>
#include <cmath>
#include <string>
#include <map>

struct Island {
    std::string name;
    float coords[2];
    float area;
    float coastline;
    unsigned int population;
    unsigned int small_islands;
};

float distance(const Island& a, const Island& b) {
    float dx = a.coords[0] - b.coords[0];
    float dy = a.coords[1] - b.coords[1];
    return std::sqrt(dx*dx + dy*dy);
}

// Union-Find
struct UF {
    std::vector<int> parent;
    UF(int n) : parent(n) { for(int i=0;i<n;i++) parent[i]=i; }
    int find(int x) { return parent[x]==x ? x : parent[x]=find(parent[x]); }
    void unite(int a, int b) { parent[find(a)] = find(b); }
};

std::vector<std::vector<int>> findArchipelagos(const std::vector<Island>& islands, float D) {
    int n = islands.size();
    UF uf(n);
    for (int i = 0; i < n; i++)
        for (int j = i+1; j < n; j++)
            if (distance(islands[i], islands[j]) <= D)
                uf.unite(i, j);

    std::map<int, std::vector<int>> groups;
    for (int i = 0; i < n; i++)
        groups[uf.find(i)].push_back(i);

    std::vector<std::vector<int>> result;
    for (auto& [key, vec] : groups)
        result.push_back(vec);
    return result;
}


#include <algorithm>

std::vector<Island> topMByCoastline(std::vector<Island> islands, int m) {
    std::partial_sort(islands.begin(), islands.begin() + m, islands.end(),
        [](const Island& a, const Island& b) {
            return a.coastline > b.coastline; 
        });
    islands.resize(m);
    return islands;
}