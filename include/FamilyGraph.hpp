#pragma once

#include <boost/graph/adjacency_list.hpp>
#include <expected>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "Person.hpp"

class FamilyGraph {
public:
    using Graph = boost::adjacency_list<
        boost::vecS,
        boost::vecS,
        boost::bidirectionalS,
        std::string
    >;
    using Vertex = boost::graph_traits<Graph>::vertex_descriptor;

    FamilyGraph() = default;
    explicit FamilyGraph(const GedcomData& data);

    void build(const GedcomData& data);

    std::expected<double, std::string> calculateCOI(const std::string& person_id);

    std::expected<std::vector<std::string>, std::string> findShortestKinshipPath(
        const std::string& from_id,
        const std::string& to_id) const;

    std::vector<std::string> getParents(const std::string& person_id) const;

    std::vector<std::string> getChildren(const std::string& person_id) const;

    size_t personCount() const noexcept { return boost::num_vertices(graph_); }
    size_t relationCount() const noexcept { return boost::num_edges(graph_); }

private:
    Graph graph_;
    std::unordered_map<std::string, Vertex> id_to_vertex_;
    std::unordered_map<std::string, double> coi_cache_;

    using AncestorPathsMap = std::unordered_map<Vertex, std::vector<std::vector<Vertex>>>;
    void collectAncestorPaths(Vertex current, std::vector<Vertex>& current_path, AncestorPathsMap& result) const;

    static bool arePathsDisjoint(const std::vector<Vertex>& path1, const std::vector<Vertex>& path2);

    std::expected<double, std::string> calculateCOIInternal(
        Vertex v,
        std::vector<Vertex>& recursion_stack);
};