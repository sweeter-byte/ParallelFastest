#include <iostream>
#include <set>
#include <cstring>
#include "Base/Metrics.h"
#include "DataStructure/Graph.h"
#include "SpecialSubgraphs/SmallCycle.h"
#include "SubgraphMatching/DataGraph.h"
#include "SubgraphMatching/PatternGraph.h"
#include "SubgraphMatching/CandidateSpace.h"
#include "SubgraphMatching/CandidateFilter.h"
#include "SubgraphCounting/Option.h"
#include "SubgraphCounting/CardinalityEstimation.h"

using namespace std;
using namespace GraphLib;

std::set<std::string> scientific_type_results = {"#CandTree"};
std::set<std::string> double_type_results = {
     "Est", "CSBuildTime", "TreeCountTime", "TreeSampleTime", "GraphSampleTime", "QueryTime"
};
std::set<std::string> longlong_type_results = {};
std::vector<std::string> print_order = {
    "#CSVertex", "#CSEdge", "#CandTree", "#TreeTrials", "#TreeSuccess", "Est",
    "CSBuildTime", "TreeCountTime", "TreeSampleTime", "GraphSampleTime", "QueryTime"
};

std::vector<dict> results;
std::string query_path;
std::deque<std::string> query_names;

void read_ans(const std::string& dataset) {
    std::string ans_file_name = query_path;
    cout << "Reading from: " << ans_file_name << endl;
    ifstream ans_in(ans_file_name);
    if (!ans_in) {
        cout << "Error: Unable to open file " << ans_file_name << endl;
        return;
    }
    string name;
    while (ans_in >> name) {
        name = "../dataset/" + dataset + "/query_graph/" + name;
        query_names.push_back(name);
    }
}

void read_filter_option(const string &filter, CardinalityEstimation::CardEstOption& option) {
    if (filter == "X") option.structure_filter = SubgraphMatching::NO_STRUCTURE_FILTER;
    else if (filter == "3") option.structure_filter = SubgraphMatching::TRIANGLE_SAFETY;
    else if (filter == "4") option.structure_filter = SubgraphMatching::FOURCYCLE_SAFETY;
}

int32_t main(int argc, char *argv[]) {
    string dataset = "wordnet";
    GraphLib::num_threads = 4;       

    CardinalityEstimation::CardEstOption opt;
    int compat_group_size = 4 * GraphLib::num_threads;
    int compat_incident_edges_size = 50000;
    bool has_compat_group_size = false;
    bool has_compat_incident_edges_size = false;
    bool do_query = true;
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] == '-') {
            if (argv[i][1] != '-') {  
                switch (argv[i][1]) {
                    case 'd': dataset = argv[++i]; break;
                    case 'q': query_path = argv[++i]; break;
                    case 'K': opt.ub_initial = atoi(argv[++i]); break;
                    case 'x': do_query = false; break;
                }
            } 
            else {  
                const char* arg = argv[i] + 2;
                if (strcmp(arg, "threads") == 0) {
                    GraphLib::num_threads = atoi(argv[++i]);
                } else if (strcmp(arg, "group_size") == 0) {
                    compat_group_size = atoi(argv[++i]);
                    has_compat_group_size = true;
                } else if (strcmp(arg, "incident_edges_size") == 0) {
                    compat_incident_edges_size = atoi(argv[++i]);
                    has_compat_incident_edges_size = true;
                } else if (strcmp(arg, "STRUCTURE") == 0) {  
                    read_filter_option(string(argv[++i]), opt);
                } else {
                    cerr << "invalid args: " << argv[i] << endl;
                    exit(1);
                }
            }
        }
    }

    if (query_path.empty()) {
        query_path = "../dataset/"+dataset+"/"+dataset+"_ans.txt";
    }

    
    
    string data_path = "../dataset/"+dataset+"/"+dataset+".graph";
    read_ans(dataset);
    DataGraph D; 
    
    std::cout << "Begin Indexing ..." << std::endl;
    D.LoadLabeledGraph(data_path);
    D.Preprocess();
    if (!has_compat_incident_edges_size) compat_incident_edges_size = D.GetNumVertices() * 0.01; //(0.01 - 0.02)
    if (!has_compat_group_size) compat_group_size = 4 * GraphLib::num_threads;

    cout << "[Config] threads=" << GraphLib::num_threads 
         << " group_size=" << compat_group_size
         << " incident_edges_size=" << compat_incident_edges_size << endl;
    if (opt.structure_filter >= SubgraphMatching::FOURCYCLE_SAFETY) D.data_EnumerateLocalFourCycles(); //数据图使用并行化处理
    if (opt.structure_filter >= SubgraphMatching::TRIANGLE_SAFETY) D.EnumerateLocalTriangles();
    opt.MAX_QUERY_VERTEX = 12;
    opt.MAX_QUERY_EDGE = 4;
    std::cout << "End Indexing ..." << std::endl;
    if (!do_query) return 0;
    for (size_t i = 0; i < query_names.size(); i++) {
        auto P = std::make_unique<PatternGraph>(); 
        string query_name = query_names[i];
        
        P->LoadLabeledGraph(query_name);
        P->ProcessPattern(D);
        P->EnumerateLocalTriangles();
        P->query_EnumerateLocalFourCycles();
        opt.MAX_QUERY_VERTEX = std::max(opt.MAX_QUERY_VERTEX, P->GetNumVertices());
        opt.MAX_QUERY_EDGE = std::max(opt.MAX_QUERY_EDGE, P->GetNumEdges());
        
        cout << "Start Processing " << query_name << endl;
        try {
            CardinalityEstimation::FaSTestCardinalityEstimation local_estimator(&D, opt);
            double est = local_estimator.EstimateEmbeddings(P.get());
    
            dict query_result = local_estimator.GetResult();
            query_result["Est"] = est;
        
            for (auto &key : print_order) {
                if (query_result.find(key) == query_result.end()) continue;
                    any value = query_result[key];
                if (double_type_results.count(key)) {
                    printf("  [Result] %-20s: %.04lf\n", key.c_str(), any_cast<double>(value));
                } else if (scientific_type_results.count(key)) {
                    printf("  [Result] %-20s: %.04g\n", key.c_str(), any_cast<double>(value));
                } else if (longlong_type_results.count(key)) {
                    printf("  [Result] %-20s: %lld\n", key.c_str(), any_cast<long long>(value));
                } else {
                    printf("  [Result] %-20s: %d\n", key.c_str(), any_cast<int>(value));
                }
            }
            results.push_back(query_result);
            cout << query_name << " Finished!\n";
        } catch (const CardinalityEstimation::CandidateSpaceBuildError& e) {
            cerr << "Error processing " << query_name << ": " << e.what() << endl;
            return 2;
        } catch (...) {
            cerr << "Error processing " << query_name << ". Skipping." << endl;
            continue;
        }
    }
    
    cout << fixed << setprecision(2) << "Total Time: " << Total(results, "QueryTime") << "ms\n";

    return 0;
}
