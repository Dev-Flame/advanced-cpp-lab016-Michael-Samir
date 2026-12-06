#include "project/graph.h"

#include <algorithm>
#include <limits>
#include <queue>
#include <stack>
#include <stdexcept>
#include <unordered_set>

Graph::Graph() = default;

bool Graph::empty() const noexcept {
    return adjacency_.empty();
}

std::size_t Graph::vertexCount() const noexcept {
    return adjacency_.size();
}

std::size_t Graph::edgeCount() const noexcept {
    std::size_t count = 0;
    for (const auto& [vertex, neighbors] : adjacency_) {
        count += neighbors.size();
    }
    return count;
}

bool Graph::addVertex(const Vertex& vertex) {
    return adjacency_.emplace(vertex, std::unordered_map<Vertex, int>{}).second;
}

bool Graph::addEdge(const Vertex& from, const Vertex& to, int weight) {
    if (containsEdge(from, to)) {
        return false;
    }
    // Dijkstra's algorithm requires nonnegative weights.
    if (weight < 0) {
        throw std::invalid_argument("Edge weights must be nonnegative");
    }
    addVertex(from);
    addVertex(to);
    adjacency_.at(from).emplace(to, weight);
    return true;
}

bool Graph::removeVertex(const Vertex& vertex) {
    if (adjacency_.erase(vertex) == 0) {
        return false;
    }
    for (auto& entry : adjacency_) {
        entry.second.erase(vertex);
    }
    return true;
}

bool Graph::removeEdge(const Vertex& from, const Vertex& to) {
    const auto it = adjacency_.find(from);
    return it != adjacency_.end() && it->second.erase(to) != 0;
}

bool Graph::containsVertex(const Vertex& vertex) const {
    return adjacency_.find(vertex) != adjacency_.end();
}

bool Graph::containsEdge(const Vertex& from, const Vertex& to) const {
    const auto it = adjacency_.find(from);
    return it != adjacency_.end() && it->second.find(to) != it->second.end();
}

std::vector<Graph::Vertex> Graph::neighbors(const Vertex& vertex) const {
    std::vector<Vertex> result;
    const auto it = adjacency_.find(vertex);
    if (it != adjacency_.end()) {
        for (const auto& edge : it->second) {
            result.push_back(edge.first);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

int Graph::weight(const Vertex& from, const Vertex& to) const {
    const auto source = adjacency_.find(from);
    if (source == adjacency_.end()) {
        return 0;
    }
    const auto edge = source->second.find(to);
    return edge == source->second.end() ? 0 : edge->second;
}

std::size_t Graph::inDegree(const Vertex& vertex) const {
    std::size_t count = 0;
    for (const auto& entry : adjacency_) {
        count += entry.second.count(vertex);
    }
    return count;
}

std::size_t Graph::outDegree(const Vertex& vertex) const {
    const auto it = adjacency_.find(vertex);
    return it == adjacency_.end() ? 0 : it->second.size();
}

std::vector<Graph::Vertex> Graph::vertices() const {
    std::vector<Vertex> result;
    for (const auto& [vertex, _] : adjacency_) {
        result.push_back(vertex);
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::pair<Graph::Vertex, Graph::Vertex>> Graph::edges() const {
    std::vector<std::pair<Vertex, Vertex>> result;
    for (const auto& [from, neighbors] : adjacency_) {
        for (const auto& [to, _] : neighbors) {
            result.emplace_back(from, to);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<Graph::Vertex> Graph::bfs(const Vertex& start) const {
    if (!containsVertex(start)) {
        return {};
    }
    std::vector<Vertex> result;
    std::queue<Vertex> pending;
    std::unordered_set<Vertex> visited{start};
    pending.push(start);
    while (!pending.empty()) {
        const Vertex current = pending.front();
        pending.pop();
        result.push_back(current);
        for (const auto& next : neighbors(current)) {
            if (visited.insert(next).second) {
                pending.push(next);
            }
        }
    }
    return result;
}

std::vector<Graph::Vertex> Graph::dfs(const Vertex& start) const {
    std::unordered_map<Vertex, bool> visited;
    return dfsVisit(start, visited);
}

bool Graph::hasPath(const Vertex& from, const Vertex& to) const {
    const auto reachable = bfs(from);
    return std::find(reachable.begin(), reachable.end(), to) != reachable.end();
}

std::vector<Graph::Vertex> Graph::shortestPath(const Vertex& from, const Vertex& to) const {
    if (!containsVertex(from) || !containsVertex(to)) {
        return {};
    }
    using Candidate = std::pair<long long, Vertex>;
    std::priority_queue<Candidate, std::vector<Candidate>, std::greater<Candidate>> pending;
    std::unordered_map<Vertex, long long> distance;
    std::unordered_map<Vertex, Vertex> previous;
    for (const auto& entry : adjacency_) {
        distance[entry.first] = std::numeric_limits<long long>::max();
    }
    distance[from] = 0;
    pending.push({0, from});
    while (!pending.empty()) {
        const auto [cost, current] = pending.top();
        pending.pop();
        if (cost != distance.at(current)) {
            continue;
        }
        if (current == to) {
            break;
        }
        for (const auto& [next, edgeWeight] : adjacency_.at(current)) {
            const long long candidate = cost + edgeWeight;
            if (candidate < distance.at(next)) {
                distance[next] = candidate;
                previous[next] = current;
                pending.push({candidate, next});
            }
        }
    }
    if (distance.at(to) == std::numeric_limits<long long>::max()) {
        return {};
    }
    std::vector<Vertex> path;
    Vertex current = to;
    while (true) {
        path.push_back(current);
        if (current == from) {
            break;
        }
        current = previous.at(current);
    }
    std::reverse(path.begin(), path.end());
    return path;
}

std::vector<std::vector<Graph::Vertex>> Graph::stronglyConnectedComponents() const {
    // Kosaraju: explore reversed edges in decreasing DFS finishing order.
    const auto order = topologicalOrder();
    const Graph reversed = transpose();
    std::unordered_map<Vertex, bool> visited;
    std::vector<std::vector<Vertex>> components;
    for (const auto& vertex : order) {
        if (!visited[vertex]) {
            auto component = reversed.dfsVisit(vertex, visited);
            std::sort(component.begin(), component.end());
            components.push_back(std::move(component));
        }
    }
    std::sort(components.begin(), components.end());
    return components;
}

bool Graph::isStronglyConnected() const {
    return !empty() && stronglyConnectedComponents().size() == 1;
}

std::vector<Graph::Vertex> Graph::dfsVisit(const Vertex& vertex, std::unordered_map<Vertex, bool>& visited) const {
    if (!containsVertex(vertex) || visited[vertex]) {
        return {};
    }
    std::vector<Vertex> result;
    std::stack<Vertex> pending;
    pending.push(vertex);
    while (!pending.empty()) {
        const Vertex current = pending.top();
        pending.pop();
        if (visited[current]) {
            continue;
        }
        visited[current] = true;
        result.push_back(current);
        const auto adjacent = neighbors(current);
        for (auto it = adjacent.rbegin(); it != adjacent.rend(); ++it) {
            if (!visited[*it]) {
                pending.push(*it);
            }
        }
    }
    return result;
}

std::vector<Graph::Vertex> Graph::topologicalOrder() const {
    // For cyclic graphs this is reverse finishing order, not a DAG ordering.
    std::vector<Vertex> order;
    std::unordered_set<Vertex> visited;
    std::stack<std::pair<Vertex, bool>> pending;
    for (const auto& entry : adjacency_) {
        if (visited.count(entry.first)) {
            continue;
        }
        pending.push({entry.first, false});
        while (!pending.empty()) {
            const auto [current, finished] = pending.top();
            pending.pop();
            if (finished) {
                order.push_back(current);
                continue;
            }
            if (!visited.insert(current).second) {
                continue;
            }
            pending.push({current, true});
            for (const auto& edge : adjacency_.at(current)) {
                if (!visited.count(edge.first)) {
                    pending.push({edge.first, false});
                }
            }
        }
    }
    std::reverse(order.begin(), order.end());
    return order;
}

Graph Graph::transpose() const {
    Graph reversed;
    for (const auto& entry : adjacency_) {
        reversed.addVertex(entry.first);
    }
    for (const auto& [from, adjacent] : adjacency_) {
        for (const auto& [to, edgeWeight] : adjacent) {
            reversed.addEdge(to, from, edgeWeight);
        }
    }
    return reversed;
}
