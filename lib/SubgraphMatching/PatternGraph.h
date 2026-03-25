#pragma once
/**
* @brief Class for subgraph pattern
*/
#include "DataStructure/Graph.h"
#include "SubgraphMatching/DataGraph.h"

namespace GraphLib::SubgraphMatching {
    class PatternGraph : public Graph {
    public:
        PatternGraph(){};
        PatternGraph(const Graph& g) : Graph(g) {};
        ~PatternGraph(){};

        PatternGraph &operator=(const PatternGraph &) = delete;
        PatternGraph(const PatternGraph &) = delete;

        void ProcessPattern(DataGraph &data);
        std::vector<std::vector<int>> adj_idx;
        inline const int GetAdjIdx(int u, int uc) {return adj_idx[u][uc];};
    };

    void PatternGraph::ProcessPattern(DataGraph &data) {
        Timer TransformLabeltimer;
        TransformLabeltimer.Start();

        max_degree = 0;
        for (int v = 0; v < GetNumVertices(); v++) {
            int l = data.GetTransferredLabel(GetVertexLabel(v));
            vertex_label[v] = l;
            max_degree = std::max(max_degree, (int)(adj_list[v].size()));
        }
        num_vertex_labels = data.GetNumLabels();

        TransformLabeltimer.Stop();
        std::cout << "[Perf] query_TransformLableTime: " << TransformLabeltimer.GetTime() << "ms" << std::endl;

        BuildIncidenceList();
        ComputeCoreNum();

        Timer Othertimer;
        Othertimer.Start();
        adj_idx.resize(GetNumVertices(), std::vector<int>(GetNumVertices(), -1));
        for (int u = 0; u < GetNumVertices(); u++) {
            for (int i = 0; i < adj_list[u].size(); i++) {
                adj_idx[u][adj_list[u][i]] = i;
            }
        }
        Othertimer.Stop();
        std::cout << "[Perf] query_OtherTime: " << Othertimer.GetTime() << "ms" << std::endl;
    }
}
