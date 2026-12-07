#include "FamilyGraph.hpp"

#include <algorithm>
#include <boost/graph/breadth_first_search.hpp>
#include <boost/graph/visitors.hpp>
#include <cmath>
#include <unordered_set>

FamilyGraph::FamilyGraph(const GedcomData& data) { build(data);}

void FamilyGraph::build(const GedcomData& data) {
    graph_.clear();
    id_to_vertex_.clear();
    coi_cache_.clear();

    for (const auto& [id, person] : data.people) {
        Vertex v = boost::add_vertex(id, graph_);
        id_to_vertex_[id] = v;
    }

    for (const auto& [fam_id, fam] : data.families) {
        for (const auto& child_id : fam.children_ids) {
            auto child_it = id_to_vertex_.find(child_id);
            if (child_it == id_to_vertex_.end()) continue;

            if (fam.partner1_id) {
                if (auto p1_it = id_to_vertex_.find(*fam.partner1_id); p1_it != id_to_vertex_.end()) {
                    boost::add_edge(child_it->second, p1_it->second, graph_);
                }
            }
            if (fam.partner2_id) {
                if (auto p2_it = id_to_vertex_.find(*fam.partner2_id); p2_it != id_to_vertex_.end()) {
                    boost::add_edge(child_it->second, p2_it->second, graph_);
                }
            }
        }
    }
}

std::vector<std::string> FamilyGraph::getParents(const std::string& person_id) const{
    std::vector<std::string> parents;
    auto it = id_to_vertex_.find(person_id);
    if (it == id_to_vertex_.end()) return parents;

    for (auto [ei, ei_end] = boost::out_edges(it->second, graph_); ei != ei_end; ++ei) {
        Vertex parent_v = boost::target(*ei, graph_);
        parents.push_back(graph_[parent_v]);
    }
    return parents;
}

std::vector<std::string> FamilyGraph::getChildren(const std::string& person_id) const{
    std::vector<std::string> children;
    auto it = id_to_vertex_.find(person_id);
    if (it == id_to_vertex_.end()) return children;

    for (auto [ei, ei_end] = boost::in_edges(it->second, graph_); ei != ei_end; ++ei) {
        Vertex child_v = boost::source(*ei, graph_);
        children.push_back(graph_[child_v]);
    }
    return children;
}

std::expected<double, std::string> FamilyGraph::calculateCOI(const std::string& person_id) {
    auto it = id_to_vertex_.find(person_id);
    if (it == id_to_vertex_.end()) {
        return std::unexpected("Nie znaleziono osoby o ID: " + person_id);
    }

    std::vector<Vertex> recursion_stack;
    return calculateCOIInternal(it->second, recursion_stack);
}

std::expected<double, std::string> FamilyGraph::calculateCOIInternal(
    Vertex v,
    std::vector<Vertex>& recursion_stack
) {
    const std::string& person_id = graph_[v];

    if (auto cache_it = coi_cache_.find(person_id); cache_it != coi_cache_.end()) {
        return cache_it->second;
    }

    if (std::ranges::find(recursion_stack, v) != recursion_stack.end()) {
        return std::unexpected("Wykryto cykl genealogiczny dla osoby: " + person_id);
    }

    std::vector<Vertex> parents;
    for (auto [ei, ei_end] = boost::out_edges(v, graph_); ei != ei_end; ++ei) {
        parents.push_back(boost::target(*ei, graph_));
    }

    if (parents.size() < 2) {
        coi_cache_[person_id] = 0.0;
        return 0.0;
    }

    recursion_stack.push_back(v);

    AncestorPathsMap paths_parent1;
    std::vector<Vertex> path1 = {parents[0]};
    collectAncestorPaths(parents[0], path1, paths_parent1);

    AncestorPathsMap paths_parent2;
    std::vector<Vertex> path2 = {parents[1]};
    collectAncestorPaths(parents[1], path2, paths_parent2);

    double total_coi = 0.0;

    for (const auto& [ancestor, p1_list] : paths_parent1) {
        auto p2_it = paths_parent2.find(ancestor);
        if (p2_it == paths_parent2.end()) continue;

        auto ancestor_coi_res = calculateCOIInternal(ancestor, recursion_stack);
        if (!ancestor_coi_res) {
            recursion_stack.pop_back();
            return std::unexpected(ancestor_coi_res.error());
        }
        double f_ancestor = *ancestor_coi_res;

        for (const auto& route1 : p1_list) {
            for (const auto& route2 : p2_it->second) {
                if (arePathsDisjoint(route1, route2)) {
                    size_t n1 = route1.size() - 1;
                    size_t n2 = route2.size() - 1;
                    total_coi += std::pow(0.5, static_cast<double>(n1 + n2 + 1)) * (1.0 + f_ancestor);
                }
            }
        }
    }

    recursion_stack.pop_back();
    coi_cache_[person_id] = total_coi;
    return total_coi;
}

void FamilyGraph::collectAncestorPaths(
    Vertex current,
    std::vector<Vertex>& current_path,
    AncestorPathsMap& result
) const {
    result[current].push_back(current_path);

    for (auto [ei, ei_end] = boost::out_edges(current, graph_); ei != ei_end; ++ei) {
        Vertex parent = boost::target(*ei, graph_);

        if (std::ranges::find(current_path, parent) == current_path.end()) {
            current_path.push_back(parent);
            collectAncestorPaths(parent, current_path, result);
            current_path.pop_back();
        }
    }
}

bool FamilyGraph::arePathsDisjoint(const std::vector<Vertex>& path1, const std::vector<Vertex>& path2) {
    if (path1.size() <= 1 || path2.size() <= 1) {
        return true;
    }

    std::unordered_set<Vertex> intermediate_nodes(path1.begin(), path1.end() - 1);
    for (size_t i = 0; i < path2.size() - 1; ++i) {
        if (intermediate_nodes.contains(path2[i])) {
            return false;
        }
    }
    return true;
}

std::expected<std::vector<std::string>, std::string> FamilyGraph::findShortestKinshipPath(
    const std::string& from_id,
    const std::string& to_id) const {
    auto start_it = id_to_vertex_.find(from_id);
    auto goal_it = id_to_vertex_.find(to_id);

    if (start_it == id_to_vertex_.end() || goal_it == id_to_vertex_.end()) {
        return std::unexpected("Jedna lub obie osoby nie istnieją w grafie.");
    }

    Vertex start = start_it->second;
    Vertex goal = goal_it->second;

    if (start == goal) {
        return std::vector<std::string>{from_id};
    }

    using UndirectedGraph = boost::adjacency_list<boost::vecS, boost::vecS, boost::undirectedS>;
    UndirectedGraph ugraph(boost::num_vertices(graph_));

    for (auto [ei, ei_end] = boost::edges(graph_); ei != ei_end; ++ei) {
        boost::add_edge(boost::source(*ei, graph_), boost::target(*ei, graph_), ugraph);
    }

    std::vector<Vertex> predecessors(boost::num_vertices(ugraph));
    for (size_t i = 0; i < predecessors.size(); ++i) {
        predecessors[i] = i;
    }

    boost::breadth_first_search(
        ugraph,
        start,
        boost::visitor(boost::make_bfs_visitor(
            boost::record_predecessors(predecessors.data(), boost::on_tree_edge{})
        ))
    );

    if (predecessors[goal] == goal) {
        return std::unexpected("Brak powiązania genealogicznego między tymi osobami.");
    }

    std::vector<std::string> path;
    for (Vertex curr = goal; curr != start; curr = predecessors[curr]) {
        path.push_back(graph_[curr]);
    }
    path.push_back(graph_[start]);
    std::ranges::reverse(path);

    return path;
}